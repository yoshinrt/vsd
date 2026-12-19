/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdImage.cpp - Image file operation
	
*****************************************************************************/

#include "StdAfx.h"

#include "CVsdImage.h"
#include "CScript.h"
#include "util.h"
#include "error_code.h"

/*** マクロ *****************************************************************/

#define SPRINTF_BUF		128

static int ToInt(double d){return (int)(d + 0.5);}

#define ClipX(x1, x2)	(x1 = x1 < m_iClipX1 ? m_iClipX1 : x1, x2 = x2 > m_iClipX2 ? m_iClipX2 : x2)
#define ClipY(y1, y2)	(y1 = y1 < m_iClipY1 ? m_iClipY1 : y1, y2 = y2 > m_iClipY2 ? m_iClipY2 : y2)
#define Clip(x1, y1, x2, y2) (ClipX(x1, x2), ClipY(y1, y2))

/*** コンストラクタ・デストラクタ *******************************************/

CVsdImage::CVsdImage(){
	DebugMsgD("new CVsdImage %X\n", this);
}

CVsdImage::CVsdImage(qjsb::Value file_img, qjsb::Value flag){
	DebugMsgD("new CVsdImage %X\n", this);
	
	if(file_img.isObject()){
		auto* pOrg = qjsb::from_js<CVsdImage*>(file_img.ctx(), file_img.get());
		if (pOrg == nullptr) JsTypeError("argument 1 must be Image object");
		Clone(pOrg);
	}else{
		Load(Utf8ToWide(qjsb::from_js<std::string>(file_img.ctx(), file_img.get())).c_str(), qjsb::from_js<UINT>(flag.ctx(), flag.get()));
	}
}

CVsdImage::~CVsdImage(){
	Dispose();
}

void CVsdImage::Dispose(){
	DebugMsgD("delete CVsdImage %X\n", this);
	
	m_iStatus.store(IMG_STATUS_DESTROYED, std::memory_order_release);
	m_uAsyncGen.fetch_add(1, std::memory_order_acq_rel);

	std::shared_ptr<std::atomic<bool>> cancelToken;
	{
		std::lock_guard<std::mutex> lock(m_Mutex);
		cancelToken = m_AsyncCancel;
		if(cancelToken) cancelToken->store(true, std::memory_order_release);
	}

	// ASync ロード完了まで待つ
	{
		std::unique_lock<std::mutex> lock(m_Mutex);
		m_CondVar.wait(lock, [this]{ return !m_bLoading; });
	}

	m_ImgBuf.clear();
	m_DirtyTiles.clear();
}

//////////////////////////////////////////////////////////////////////////////
// イメージバッファ確保

void CVsdImage::Initialize(int x, int y){
	m_iWidth		= x;
	m_iHeight		= y;
	m_iDirtyCols	= (x + DIRTY_TILE_SIZE - 1) / DIRTY_TILE_SIZE;
	m_iDirtyRows	= (y + DIRTY_TILE_SIZE - 1) / DIRTY_TILE_SIZE;
	
	m_ImgBuf.resize(m_iWidth * m_iHeight, color_transparent);
	m_DirtyTiles.resize(m_iDirtyCols * m_iDirtyRows, 0);
	m_PolyFillData.resize(m_iHeight);
}

void CVsdImage::Clear() {
	std::fill(m_ImgBuf.begin(), m_ImgBuf.end(), color_transparent);
	std::fill(m_DirtyTiles.begin(), m_DirtyTiles.end(), 0);
	
	InitPolyFillData();
}

void CVsdImage::MarkDirty(int x1, int y1, int x2, int y2, int padding){
	if(m_DirtyTiles.empty()) return;
	
	if(x1 > x2) std::swap(x1, x2);
	if(y1 > y2) std::swap(y1, y2);
	
	int ix1 = x1 - padding;
	int iy1 = y1 - padding;
	int ix2 = x2 + padding;
	int iy2 = y2 + padding;
	
	if(ix2 < 0 || iy2 < 0 || ix1 >= m_iWidth || iy1 >= m_iHeight) return;
	
	if(ix1 < 0) ix1 = 0;
	if(iy1 < 0) iy1 = 0;
	if(ix2 >= m_iWidth)  ix2 = m_iWidth  - 1;
	if(iy2 >= m_iHeight) iy2 = m_iHeight - 1;
	
	const int tx1 = ix1 / DIRTY_TILE_SIZE;
	const int ty1 = iy1 / DIRTY_TILE_SIZE;
	const int tx2 = ix2 / DIRTY_TILE_SIZE;
	const int ty2 = iy2 / DIRTY_TILE_SIZE;
	
	for(int ty = ty1; ty <= ty2; ++ty){
		uint8_t* pRow = &m_DirtyTiles[ty * m_iDirtyCols];
		for(int tx = tx1; tx <= tx2; ++tx) pRow[tx] = 1;
	}
}

//////////////////////////////////////////////////////////////////////////////
// コピー

void CVsdImage::Clone(const CVsdImage *pOrg){
	m_iWidth		= pOrg->m_iWidth;
	m_iHeight		= pOrg->m_iHeight;
	m_iDirtyCols	= pOrg->m_iDirtyCols;
	m_iDirtyRows	= pOrg->m_iDirtyRows;
	
	m_ImgBuf		= pOrg->m_ImgBuf;
	m_DirtyTiles	= pOrg->m_DirtyTiles;
	m_PolyFillData	= pOrg->m_PolyFillData;
}

void CVsdImage::Swap(CVsdImage *pOrg){
	std::swap(m_iWidth,			pOrg->m_iWidth);
	std::swap(m_iHeight,		pOrg->m_iHeight);
	std::swap(m_iDirtyCols,		pOrg->m_iDirtyCols);
	std::swap(m_iDirtyRows,		pOrg->m_iDirtyRows);
	
	std::swap(m_ImgBuf,			pOrg->m_ImgBuf);
	std::swap(m_DirtyTiles,		pOrg->m_DirtyTiles);
	std::swap(m_PolyFillData,	pOrg->m_PolyFillData);
}

/*** イメージのロード *******************************************************/

UINT CVsdImage::Load(LPCWSTR wszFileName, UINT uFlag){
	
	//-------------------------------------------------------------
	// 画像の読み込み
	//-------------------------------------------------------------
	UINT	result = ERR_OK;
	Gdiplus::Bitmap*	pBitmap = nullptr;
	
	std::vector<uint8_t>	vecBuffer;
	IStream*				pIStream = nullptr;
	
	if(
		wcsncmp(wszFileName, L"http://",  7) == 0 ||
		wcsncmp(wszFileName, L"https://", 8) == 0
	){
		if(uFlag & IMG_INET_ASYNC){
			// 非同期読み込みなのでスレッド起動
			std::wstring wstrUrl(wszFileName);
			uint64_t gen = 0;
			auto cancelToken = std::make_shared<std::atomic<bool>>(false);
			{
				std::lock_guard<std::mutex> lock(m_Mutex);
				if(m_AsyncCancel) m_AsyncCancel->store(true, std::memory_order_release);
				m_AsyncCancel = cancelToken;
				gen = m_uAsyncGen.fetch_add(1, std::memory_order_acq_rel) + 1;
				m_bLoading = true;
				m_iStatus.store(IMG_STATUS_LOAD_INCOMPLETE, std::memory_order_release);
			}

			std::thread LoadThread([this, url = std::move(wstrUrl), gen, cancelToken]() mutable {
				UINT loadResult = ERR_OK;
				if(
					!cancelToken->load(std::memory_order_acquire) &&
					m_iStatus.load(std::memory_order_acquire) != IMG_STATUS_DESTROYED
				){
					loadResult = Load(url.c_str(), 0);
				}
				{
					std::lock_guard<std::mutex> lock(m_Mutex);
					if(gen == m_uAsyncGen.load(std::memory_order_acquire)){
						if(m_iStatus.load(std::memory_order_acquire) != IMG_STATUS_DESTROYED){
							if(cancelToken->load(std::memory_order_acquire) || loadResult != ERR_OK){
								m_iStatus.store(IMG_STATUS_LOAD_FAILED, std::memory_order_release);
							}else{
								m_iStatus.store(IMG_STATUS_LOAD_COMPLETE, std::memory_order_release);
							}
						}
					}
					m_bLoading = false;
				}
				m_CondVar.notify_all();
			});

			LoadThread.detach();
			return result;
		}
		
		// URL で開く
		HINTERNET	hSession	= nullptr;
		HINTERNET	hConnect	= nullptr;
		HINTERNET	hRequest	= nullptr;
		
		DWORD		dwReadSize;
		BOOL		bResult;
		
		#ifdef DEBUG
			UINT uStartTime = GetTickCount();
		#endif
		
		do{
			// URL の分解
			URL_COMPONENTS	urlComp{};
			WCHAR			wszHost[256]{};
			WCHAR			wszPath[2048]{};
			
			urlComp.dwStructSize		= sizeof(urlComp);
			urlComp.lpszHostName		= wszHost;
			urlComp.dwHostNameLength	= _countof(wszHost);
			urlComp.lpszUrlPath			= wszPath;
			urlComp.dwUrlPathLength		= _countof(wszPath);
			
			if(!WinHttpCrackUrl(wszFileName, 0, 0, &urlComp)){
				result		= ERR_WININET;
				m_iStatus	= IMG_STATUS_LOAD_FAILED;
				break;
			}
			
			const DWORD dwFlags = (urlComp.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
			
			if(
				!(
					(
						/* WINHTTP初期化 */
						hSession = WinHttpOpen(
							L"vsd_filter/1.0 (+https://github.com/yoshinrt/vsd)",
							WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
							WINHTTP_NO_PROXY_NAME,
							WINHTTP_NO_PROXY_BYPASS,
							0
						)
					) && (
						hConnect = WinHttpConnect(hSession, wszHost, urlComp.nPort, 0)
					) && (
						hRequest = WinHttpOpenRequest(
							hConnect, L"GET", wszPath,
							nullptr, WINHTTP_NO_REFERER,
							WINHTTP_DEFAULT_ACCEPT_TYPES, dwFlags
						)
					) && (
						WinHttpSendRequest(
							hRequest,
							WINHTTP_NO_ADDITIONAL_HEADERS, 0,
							WINHTTP_NO_REQUEST_DATA, 0, 0, 0
						)
					) && (
						WinHttpReceiveResponse(hRequest, nullptr)
					)
				)
			){
				result		= ERR_WININET;
				m_iStatus	= IMG_STATUS_LOAD_FAILED;
				break;
			}
			
			// Content-Length が取得できれば事前に領域を予約
			DWORD dwContentLength = 0;
			DWORD dwLenSize = sizeof(dwContentLength);
			if(
				WinHttpQueryHeaders(
					hRequest,
					WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
					WINHTTP_HEADER_NAME_BY_INDEX,
					&dwContentLength, &dwLenSize, WINHTTP_NO_HEADER_INDEX
				) &&
				dwContentLength > 0 &&
				dwContentLength <= 32 * 1024 * 1024
			){
				vecBuffer.reserve(dwContentLength);
			}
			
			/* オープンしたURLからデータを読み込む */
			do{
				DWORD dwAvail = 0;
				bResult = WinHttpQueryDataAvailable(hRequest, &dwAvail);
				if(!bResult || dwAvail == 0) break;
				
				const size_t offset = vecBuffer.size();
				vecBuffer.resize(offset + dwAvail);
				bResult = WinHttpReadData(hRequest, vecBuffer.data() + offset, dwAvail, &dwReadSize);
				vecBuffer.resize(offset + dwReadSize);
				
				/* 全て読み込んだらループを抜ける */
			}while(
				!(bResult && (dwReadSize == 0)) &&
				m_iStatus != IMG_STATUS_DESTROYED
			);
			
			if(
				m_iStatus != IMG_STATUS_DESTROYED &&
				!vecBuffer.empty() &&
				(pIStream = SHCreateMemStream(vecBuffer.data(), static_cast<UINT>(vecBuffer.size()))) != nullptr
			) pBitmap = Gdiplus::Bitmap::FromStream(pIStream);
			
		}while(0);
		
		/* 後処理 */
		if(hRequest)	WinHttpCloseHandle(hRequest);
		if(hConnect)	WinHttpCloseHandle(hConnect);
		if(hSession)	WinHttpCloseHandle(hSession);
		
		#ifdef DEBUG
			DebugMsgD("Async image: get in %dms\n", GetTickCount() - uStartTime);
		#endif
	}else{
		//--- 画像ファイルを開く
		//  【対応画像形式】  BMP, JPEG, PNG, GIF, TIFF, WMF, EMF
		pBitmap = Gdiplus::Bitmap::FromFile(wszFileName);
	}
	
	if(pBitmap && pBitmap->GetLastStatus() == Gdiplus::Ok){
		//---- 画像サイズ分の領域確保
		const UINT width  = pBitmap->GetWidth();
		const UINT height = pBitmap->GetHeight();
		Initialize(width, height);
		
		//---- 画像イメージの読み込み（LockBits で先頭ポインタを取得）
		Gdiplus::Rect rect(0, 0, static_cast<INT>(width), static_cast<INT>(height));
		Gdiplus::BitmapData bmpData{};
		if (pBitmap->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bmpData) == Gdiplus::Ok) {
			const auto* scan0 = static_cast<const uint8_t*>(bmpData.Scan0);
			const int stride  = bmpData.Stride;
		
			#ifdef AGRESSIVE_OPENMP
				#pragma omp parallel for
			#endif
			for (int y = 0; y < static_cast<int>(height); ++y) {
				const auto* row = reinterpret_cast<const uint32_t*>(
					scan0 + static_cast<ptrdiff_t>(y) * stride
				);
				const int dstRowOffset = y * m_iWidth;
		
				for (int x = 0; x < static_cast<int>(width); ++x) {
					// PixelFormat32bppARGB（リトルエンディアン メモリ順: B, G, R, A）
					const uint32_t argb = row[x];
					const int b = static_cast<int>(argb & 0xFF);
					const int g = static_cast<int>((argb >> 8) & 0xFF);
					const int r = static_cast<int>((argb >> 16) & 0xFF);
					const int a = static_cast<int>((argb >> 24) & 0xFF);
		
					CPixel yc;
					yc.Set(255 - a, r, g, b);
					m_ImgBuf[dstRowOffset + x] = yc;
		
					if (a) MarkDirty(x, y);
				}
			}
		
			pBitmap->UnlockBits(&bmpData);
		} else {
			result    = ERR_CANT_OPEN_FILE;
			m_iStatus = IMG_STATUS_LOAD_FAILED;
		}
	}else{
		result		= ERR_CANT_OPEN_FILE;
		m_iStatus	= IMG_STATUS_LOAD_FAILED;
	}
	
	delete pBitmap;
	if(pIStream)	pIStream->Release();
	
	if(result == ERR_OK) m_iStatus	= IMG_STATUS_LOAD_COMPLETE;
	return result;
}

/*** リサンプリング *********************************************************/

template<typename Tx, typename Ty>
CPixel CVsdImage::Resampling(Tx x, Ty y){
	
	CPixel ycA;
	CPixel ycB;
	CPixel ycC;
	CPixel ycD;
	
	// 範囲外なら透明を返す
	if(x <= -1 || m_iWidth <= x || y <= -1 || m_iHeight <= y){
		return color_transparent;
	}
	
	// (int)-0.5 が 0 になってしまうので
	int x0 = (int)(x + 1) - 1; int x1 = x0 + 1;
	int y0 = (int)(y + 1) - 1; int y1 = y0 + 1;
	
	ycA = GetPixel(x0, y0);
	ycB = GetPixel(x1, y0);
	ycC = GetPixel(x0, y1);
	ycD = GetPixel(x1, y1);
	
	Tx alfa = x - x0; Tx alfa_ = 1 - alfa;
	Ty beta = y - y0; Ty beta_ = 1 - beta;
	
	return CPixel(
		// cr
		(int)(
			ycA.cr   * alfa_ * beta_ +
			ycB.cr   * alfa  * beta_ +
			ycC.cr   * alfa_ * beta  +
			ycD.cr   * alfa  * beta
		),
		// a
		(int)(
			ycA.alfa * alfa_ * beta_ +
			ycB.alfa * alfa  * beta_ +
			ycC.alfa * alfa_ * beta  +
			ycD.alfa * alfa  * beta
		),
		// cb
		(int)(
			ycA.cb   * alfa_ * beta_ +
			ycB.cb   * alfa  * beta_ +
			ycC.cb   * alfa_ * beta  +
			ycD.cb   * alfa  * beta
		),
		// y
		(int)(
			ycA.y    * alfa_ * beta_ +
			ycB.y    * alfa  * beta_ +
			ycC.y    * alfa_ * beta  +
			ycD.y    * alfa  * beta
		)
	);
}

/*** 縮小リサイズ ***********************************************************/

// x 方向縮小
CPixel CVsdImage::ResamplingX(double x0, double x1, int y){
	// 1pix まるまる部分の計算
	int ir, ia, ib, iy;
	ir = ia = ib = iy = 0;
	
	for(int i = (int)ceil(x0); i < (int)floor(x1); ++i){
		CPixel yc = GetPixel(i, y);
		ir += yc.cr;
		ia += yc.alfa;
		ib += yc.cb;
		iy += yc.y;
	}
	
	double alfa;
	double dr = ir;
	double da = ia;
	double db = ib;
	double dy = iy;
	
	// 先頭の半端部分
	alfa = ceil(x0) - x0;
	if(alfa > 0){
		CPixel yc = GetPixel((int)x0, y);
		dr += yc.cr   * alfa;
		da += yc.alfa * alfa;
		db += yc.cb   * alfa;
		dy += yc.y    * alfa;
	}
	
	// 最後の半端部分
	alfa = x1 - floor(x1);
	if(alfa > 0){
		CPixel yc = GetPixel((int)x1, y);
		dr += yc.cr   * alfa;
		da += yc.alfa * alfa;
		db += yc.cb   * alfa;
		dy += yc.y    * alfa;
	}
	
	double sum = x1 - x0;
	return CPixel(
		(int)(dr / sum),
		(int)(da / sum),
		(int)(db / sum),
		(int)(dy / sum)
	);
}

// y 方向縮小
CPixel CVsdImage::ResamplingY(int x, double y0, double y1){
	// 1pix まるまる部分の計算
	int ir, ia, ib, iy;
	ir = ia = ib = iy = 0;
	
	for(int i = (int)ceil(y0); i < (int)floor(y1); ++i){
		CPixel yc = GetPixel(x, i);
		ir += yc.cr;
		ia += yc.alfa;
		ib += yc.cb;
		iy += yc.y;
	}
	
	double alfa;
	double dr = ir;
	double da = ia;
	double db = ib;
	double dy = iy;
	
	// 先頭の半端部分
	alfa = ceil(y0) - y0;
	if(alfa > 0){
		CPixel yc = GetPixel(x, (int)y0);
		dr += yc.cr   * alfa;
		da += yc.alfa * alfa;
		db += yc.cb   * alfa;
		dy += yc.y    * alfa;
	}
	
	// 最後の半端部分
	alfa = y1 - floor(y1);
	if(alfa > 0){
		CPixel yc = GetPixel(x, (int)y1);
		dr += yc.cr   * alfa;
		da += yc.alfa * alfa;
		db += yc.cb   * alfa;
		dy += yc.y    * alfa;
	}
	
	double sum = y1 - y0;
	return CPixel(
		(int)(dr / sum),
		(int)(da / sum),
		(int)(db / sum),
		(int)(dy / sum)
	);
}

/*** リサイズ ***************************************************************/

UINT CVsdImage::Resize(int iWidth, int iHeight){
	
	// x, y 両方拡大の場合のみ，一気に拡大
	if(iWidth > m_iWidth && iHeight > m_iHeight){
		CVsdImage OldImg;
		Swap(&OldImg);
		Initialize(iWidth, iHeight);
		
		#ifdef AGRESSIVE_OPENMP
			#pragma omp parallel for
		#endif
		for(int y = 0; y < iHeight; ++y) for(int x = 0; x < iWidth; ++x){
			CPixel	ycbcr;
			
			m_ImgBuf[x + iWidth * y] = ycbcr = OldImg.Resampling(
				OldImg.m_iWidth  * x / (double)iWidth,
				OldImg.m_iHeight * y / (double)iHeight
			);
			
			if(ycbcr.alfa != CPixel::kAlfaMax) MarkDirty(x, y);
		}
	}else{
		/*** x 方向の処理 ***/
		
		if(iWidth != m_iWidth){
			CVsdImage OldImg;
			Swap(&OldImg);
			Initialize(iWidth, OldImg.m_iHeight);
			
			if(iWidth > OldImg.m_iWidth){
				// x 拡大
				#ifdef AGRESSIVE_OPENMP
					#pragma omp parallel for
				#endif
				for(int y = 0; y < OldImg.m_iHeight; ++y) for(int x = 0; x < iWidth; ++x){
					CPixel	ycbcr;
					
					m_ImgBuf[x + iWidth * y] = ycbcr = OldImg.Resampling(
						OldImg.m_iWidth * x / (double)iWidth, y
					);
					if(ycbcr.alfa != CPixel::kAlfaMax) MarkDirty(x, y);
				}
			}else{
				// x 縮小
				#ifdef AGRESSIVE_OPENMP
					#pragma omp parallel for
				#endif
				for(int y = 0; y < OldImg.m_iHeight; ++y) for(int x = 0; x < iWidth; ++x){
					CPixel	ycbcr;
					
					m_ImgBuf[x + iWidth * y] = ycbcr = OldImg.ResamplingX(
						OldImg.m_iWidth * x       / (double)iWidth,
						OldImg.m_iWidth * (x + 1) / (double)iWidth,
						y
					);
					if(ycbcr.alfa != CPixel::kAlfaMax) MarkDirty(x, y);
				}
			}
		}
		
		/*** y 方向の処理 ***/
		
		if(iHeight != m_iHeight){
			CVsdImage OldImg;
			Swap(&OldImg);
			Initialize(iWidth, iHeight);
			
			if(iHeight > OldImg.m_iHeight){
				// y 拡大
				#ifdef AGRESSIVE_OPENMP
					#pragma omp parallel for
				#endif
				for(int y = 0; y < iHeight; ++y) for(int x = 0; x < iWidth; ++x){
					CPixel	ycbcr;
					
					m_ImgBuf[x + iWidth * y] = ycbcr = OldImg.Resampling(
						x, OldImg.m_iHeight * y / (double)iHeight
					);
					if(ycbcr.alfa != CPixel::kAlfaMax) MarkDirty(x, y);
				}
			}else{
				// y 縮小
				#ifdef AGRESSIVE_OPENMP
					#pragma omp parallel for
				#endif
				for(int y = 0; y < iHeight; ++y) for(int x = 0; x < iWidth; ++x){
					CPixel	ycbcr;
					
					m_ImgBuf[x + iWidth * y] = ycbcr = OldImg.ResamplingY(
						x,
						OldImg.m_iHeight * y       / (double)iHeight,
						OldImg.m_iHeight * (y + 1) / (double)iHeight
					);
					if(ycbcr.alfa != CPixel::kAlfaMax) MarkDirty(x, y);
				}
			}
		}
	}
	
	return ERR_OK;
}

/*** 回転 *******************************************************************/

UINT CVsdImage::Rotate(int cx, int cy, double dAngle){
	CVsdImage OldImg;
	Swap(&OldImg);
	Initialize(m_iWidth, m_iHeight);
	
	double dSin = sin(dAngle * ToRAD);
	double dCos = cos(dAngle * ToRAD);
	
	#ifdef AGRESSIVE_OPENMP
		#pragma omp parallel for
	#endif
	for(int y = 0; y < m_iHeight; ++y) for(int x = 0; x < m_iWidth; ++x){
		CPixel	ycbcr;
		
		m_ImgBuf[x + m_iWidth * y] = ycbcr = OldImg.Resampling(
			cx + (x - cx) * dCos + (y - cy) * dSin,
			cy - (x - cx) * dSin + (y - cy) * dCos
		);
		
		if(ycbcr.alfa != CPixel::kAlfaMax) MarkDirty(x, y);
	}
	
	return ERR_OK;
}

/*** async ロード完了待ち ***************************************************/

UINT CVsdImage::WaitAsyncLoadComplete(int iMsec){
	std::unique_lock<std::mutex> lock(m_Mutex);
	m_CondVar.wait(lock, [this]{ return !m_bLoading; });
	return m_iStatus;
}

/*** put pixel 系 ***********************************************************/

inline void CVsdImage::PutPixel(int x, int y, CPixel yc, UINT uFlag){
	
	if(uFlag & IMG_FILL){
		if(IsClippedY(y, y)) return;
		
		// ポリゴン描画
		if(x > m_PolyFillData[y].fRight){
			m_PolyFillData[y].fRight = (float)x;
		}
		if(x < m_PolyFillData[y].fLeft){
			m_PolyFillData[y].fLeft  = (float)x;
		}
		
		if(m_iPolyFillMinY > y) m_iPolyFillMinY = y;
		if(m_iPolyFillMaxY < y) m_iPolyFillMaxY = y;
	}else if(m_iClipX1 <= x && x <= m_iClipX2 && yc.alfa < CPixel::kAlfaMax){
		if(IsClipped(x, y)) return;
		
		PutPixelC(x, y, yc);
		MarkDirty(x, y);
	}
}

/////////////////////////////////////////////////////////////////////////////
// FillLine (clipped)

void CVsdImage::FillLineC(int x1, int y1, int x2, CPixel yc){
	for(int i = x1; i <= x2; ++i) PutPixelC(i, y1, yc);
	MarkDirty(x1, y1, x2, y1);
}

/*** DrawLine ***************************************************************/

void CVsdImage::DrawLine1(double x1, double y1, double x2, double y2, CPixel yc, UINT uPattern){
	int ix1 = ToInt(x1);
	int iy1 = ToInt(y1);
	int ix2 = ToInt(x2);
	int iy2 = ToInt(y2);

	if(IsClipped(ix1, iy1, ix2, iy2)) return;

	if(iy1 == iy2 && uPattern == -1){
		if(!IsClipped(ix1, iy1, ix2) && yc.alfa < 255){
			Sort2(ix1, ix2);
			ClipX(ix1, ix2);
			FillLineC(ix1, iy1, ix2, yc);
		}
		return;
	}

	int iXdiff = std::abs(ix1 - ix2) + 1;
	int iYdiff = std::abs(iy1 - iy2) + 1;

	int iXsign = (ix2 > ix1) ? 1 : -1;
	int iYsign = (iy2 > iy1) ? 1 : -1;

	bool bSwap = (iYdiff > iXdiff);
	if(bSwap){
		std::swap(ix1, iy1);
		std::swap(iXdiff, iYdiff);
		std::swap(iXsign, iYsign);
	}

	int E = iYdiff - 2 * iXdiff;
	for(int i = 0; i < iXdiff; ++i){
		int px = bSwap ? iy1 : ix1;
		int py = bSwap ? ix1 : iy1;
		int patCoord = bSwap ? py : px;

		if(uPattern == 0xFFFFFFFF || (uPattern & (1 << (patCoord & 0x1F)))){
			PutPixel(px, py, yc);
		}

		ix1 += iXsign;
		E += 2 * iYdiff;
		if(E > 0){
			iy1 += iYsign;
			E -= 2 * iXdiff;
		}
	}
}

void CVsdImage::DrawLine1AA(double x0, double y0, double x1, double y1, CPixel yc){
	double dx = x1 - x0;
	double dy = y1 - y0;
	
	bool swap = false;
	
	// 傾きを 1以下にして，x軸方向に走査する
	if(std::abs(dy) > std::abs(dx)){
		swap = true;
		std::swap(x0, y0);
		std::swap(x1, y1);
		std::swap(dx, dy);
	}

	// x 増加方向にする
	if(x0 > x1){
		std::swap(x0, x1);
		std::swap(y0, y1);
	}

	int ix0 = (int)std::ceil(x0);
	int ix1 = (int)std::floor(x1);

	double a	= (y1 - y0) / (x1 - x0);
	double y	= y0 + a * (ix0 - x0);
	int iy		= (int)std::floor(y);
	double e	= y - iy;
	
	for(int i = ix0; i <= ix1; ++i){
		int ialfa = (int)std::floor(e * 256);
		
		int xx, yy;	// swap を戻した座標
		if(swap){
			xx = iy; yy = i;
		}else{
			xx = i; yy = iy;
		}
		
		// (x, y) が塗りつぷし範囲でなければ pixel を置く
		if(
			0 <= yy && yy < m_iHeight &&
			!(m_PolyFillData[yy].fLeft <= xx && xx <= m_PolyFillData[yy].fRight)
		){
			CPixel yc0 = CPixel::Blend<256>(yc, 256 - ialfa);
			PutPixel(xx, yy, yc0);
		}

		// (x, y + 1) が塗りつぷし範囲でなければ pixel を置く
		if(swap) ++xx; else ++yy;
		if(
			0 <= yy && yy < m_iHeight &&
			!(m_PolyFillData[yy].fLeft <= xx && xx <= m_PolyFillData[yy].fRight)
		){
			CPixel yc0 = CPixel::Blend<256>(yc, ialfa);
			PutPixel(xx, yy, yc0);
		}

		e += a;
		if(e >= 1){
			++iy;
			e -= 1;
		}else if(e <= 0){
			--iy;
			e += 1;
		}
	}
};

void CVsdImage::DrawLineAA(double x0, double y0, double x1, double y1, CPixel yc, double width){
	if(width <= 0) return;
	if(width == 1){
		DrawLine1AA(x0, y0, x1, y1, yc);
		return;
	}
	
	double diffx = x1 - x0;
	double diffy = y1 - y0;
	
	// width 分太らせる
	double L = std::sqrt(diffx * diffx + diffy * diffy);	// x - y 三角形の斜辺長さ
	if(L <= 0) return;
	
	double widthx = -diffy / L * (width / 2);
	double widthy =  diffx / L * (width / 2);
	
	double x2 = x0 + widthx;
	x0 -=            widthx;
	double y2 = y0 + widthy;
	y0 -=            widthy;
	
	double x3 = x1 + widthx;
	x1 -=            widthx;
	double y3 = y1 + widthy;
	y1 -=            widthy;
	
	// 位置正規化
	//   辺が xy 軸と平行なら，左上:p0, 左下:p1, 右上:p2, 右下:p3
	//   そうでなければ 上:p0 下:p3 左:p1 右:p2 にする
	if(y0 > y1 || (y0 == y1 && x0 > x1)){
		std::swap(x0, x1);
		std::swap(y0, y1);
		std::swap(x2, x3);
		std::swap(y2, y3);
	}
	if(y0 > y2 || (y0 == y2 && x0 > x2)){
		std::swap(x0, x2);
		std::swap(y0, y2);
		std::swap(x1, x3);
		std::swap(y1, y3);
	}
	
	if(x1 > x2){
		std::swap(x1, x2);
		std::swap(y1, y2);
	}
	
	// チェック
	assert(y0 <= y1 && y0 <= y2 && y0 <= y3);
	assert(y3 >= y0 && y3 >= y1 && y3 >= y2);
	assert(x1 <= x0 && x1 <= x2 && x1 <= x3);
	assert(x2 >= x0 && x2 >= x1 && x2 >= x3);
	
	// fill box 生成
	m_iPolyFillMinY = (int)std::ceil(y0);  if(m_iPolyFillMinY < 0) m_iPolyFillMinY = 0;
	m_iPolyFillMaxY = (int)std::floor(y3); if(m_iPolyFillMaxY >= m_iHeight) m_iPolyFillMaxY = m_iHeight - 1;

	auto ComputeFillArea = [&](double x0, double y0, double x1, double y1){
		if (y0 == y1) return;
		int iy0 = (int)std::ceil(y0);  if (iy0 < 0) iy0 = 0;
		int iy1 = (int)std::floor(y1); if (iy1 >= m_iHeight) iy1 = m_iHeight - 1;

		double a = (x1 - x0) / (y1 - y0);
		double x = x0 + a * (iy0 - y0);

		for(int i = iy0; i <= iy1; ++i){
			if(x < m_PolyFillData[i].fLeft ) m_PolyFillData[i].fLeft  = (float)x;
			if(x > m_PolyFillData[i].fRight) m_PolyFillData[i].fRight = (float)x;
			x += a;
		}
	};

	ComputeFillArea(x0, y0, x1, y1);
	ComputeFillArea(x0, y0, x2, y2);
	ComputeFillArea(x1, y1, x3, y3);
	ComputeFillArea(x2, y2, x3, y3);

	DrawLine1AA(x0, y0, x1, y1, yc);
	DrawLine1AA(x0, y0, x2, y2, yc);
	DrawLine1AA(x1, y1, x3, y3, yc);
	DrawLine1AA(x2, y2, x3, y3, yc);
	
	FillPolygon(yc);
}

void CVsdImage::DrawLine(double x1, double y1, double x2, double y2, CPixel yc, double width, UINT uPattern) {
	if (width < 1) width = 1;

	if (uPattern != 0xFFFFFFFF) {
		if (width == 1) {
			DrawLine1(x1, y1, x2, y2, yc, uPattern);
		}
		else {
			for (int y = 0; y < width; ++y) for (int x = 0; x < width; ++x) {
				DrawLine1(
					x1 + x - width / 2, y1 + y - width / 2,
					x2 + x - width / 2, y2 + y - width / 2,
					yc, uPattern
				);
			}
		}
	}
	else {
		DrawLineAA(x1, y1, x2, y2, yc, width);
	}
}

/*** DrawRect ***************************************************************/

void CVsdImage::DrawRect(
	int x1, int y1, int x2, int y2,
	CPixel yc, UINT uFlag
){
	int	y;
	
	if(IsClipped(x1, y1, x2, y2)) return;
	
	if(uFlag & IMG_FILL){
		Sort2(x1, x2);
		Sort2(y1, y2);
		Clip(x1, y1, x2, y2);
		
		#ifdef AGRESSIVE_OPENMP
			#pragma omp parallel for
		#endif
		for(y = y1; y <= y2; ++y){
			FillLineC(x1, y, x2, yc);
		}
	}else{
		DrawLine1(x1, y1, x2, y1, yc);
		DrawLine1(x1, y2, x2, y2, yc);
		DrawLine1(x1, y1, x1, y2, yc);
		DrawLine1(x2, y1, x2, y2, yc);
	}
}

/*** DrawCircle *************************************************************/

void CVsdImage::DrawCircle(
	int x, int y, int r,
	CPixel yc,
	UINT uFlag
){
	if(!r) return;
	
	int	i = r;
	int j = 0;
	int f = -2 * r + 3;
	
	// 円を書く
	while(i >= j){
		PutPixel(x + i, y + j, yc, uFlag); PutPixel(x + i, y - j, yc, uFlag);
		PutPixel(x - i, y + j, yc, uFlag); PutPixel(x - i, y - j, yc, uFlag);
		PutPixel(x + j, y + i, yc, uFlag); PutPixel(x - j, y + i, yc, uFlag);
		PutPixel(x + j, y - i, yc, uFlag); PutPixel(x - j, y - i, yc, uFlag);
		
		if(f >= 0){
			--i;
			f -= 4 * i;
		}
		++j;
		f += 4 * j + 2;
	}
	
	// Polygon 合成
	if(uFlag & IMG_FILL) FillPolygon(yc);
}

// http://fussy.web.fc2.com/algo/algo2-2.htm
// の，a = r / A, b = r / B と置いて両辺に (A * B / r)^2 をかける
void CVsdImage::DrawCircle(int x, int y, int a, int b, CPixel yc, UINT uFlag){
	
	if(a == b){
		DrawCircle(x, y, a, yc, uFlag);
		return;
	}
	
	int		i	= a;
	int		j	= 0;
	int		a2	= b * b;
	int		b2	= a * a;
	int		d	= a * b * b;
	int		f	= -2 * d + a2 + 2 * b2;
	int		h	= -4 * d + 2 * a2 + b2;
	
	while(i >= 0){
		PutPixel(x + i, y + j, yc, uFlag);
		PutPixel(x - i, y + j, yc, uFlag);
		PutPixel(x + i, y - j, yc, uFlag);
		PutPixel(x - i, y - j, yc, uFlag);
		
		if(f >= 0){
			--i;
			f -= 4 * a2 * i;
			h -= 4 * a2 * i - 2 * a2;
		}
		if(h < 0){
			++j;
			f += 4 * b2 * j + 2 * b2;
			h += 4 * b2 * j;
		}
	}
	
	// Polygon 合成
	if(uFlag & IMG_FILL) FillPolygon(yc);
}

void CVsdImage::DrawArc(
	int x, int y,
	int a, int b,
	double dStart, double dEnd,
	CPixel yc, UINT uFlag
){
	dStart = fmod(dStart, 360); if(dStart < 0) dStart += 360;
	dEnd   = fmod(dEnd  , 360); if(dEnd   < 0) dEnd   += 360;
	BOOL	bEdGtSt	= dEnd > dStart;
	
	int		i	= a;
	int		j	= 0;
	int		a2	= b * b;
	int		b2	= a * a;
	int		d	= a * b * b;
	int		f	= -2 * d + a2 + 2 * b2;
	int		h	= -4 * d + 2 * a2 + b2;
	
	int		iStX = (int)(1024 * a * abs(cos(ToRAD * dStart)));
	int		iStY = (int)(1024 * b * abs(sin(ToRAD * dStart)));
	int		iEdX = (int)(1024 * a * abs(cos(ToRAD * dEnd)));
	int		iEdY = (int)(1024 * b * abs(sin(ToRAD * dEnd)));
	
	int		iStart	= (int)dStart;
	int		iEnd	= (int)dEnd;
	int		iStArea	= (iStart / (360 / 4)) << 4;
	int		iEdArea	= (iEnd   / (360 / 4)) << 4;
	
	int	iAreaCmpS, iAreaCmpE;
	
	while(i >= 0){
		// (i,j) が iStar / iEnd の角度よりも大きい / 小さい を計算しておく
		iAreaCmpS = iStX * j - iStY * i;
		iAreaCmpS = iAreaCmpS == 0 ? 0 :
					iAreaCmpS >= 0 ? 1 : -1;
		iAreaCmpS = iStArea + ((iStArea & 0x10) ? iAreaCmpS : -iAreaCmpS);
		
		iAreaCmpE = iEdX * j - iEdY * i;
		iAreaCmpE = iAreaCmpE == 0 ? 0 :
					iAreaCmpE >= 0 ? 1 : -1;
		iAreaCmpE = iEdArea + ((iEdArea & 0x10) ? iAreaCmpE : -iAreaCmpE);
		
		if(bEdGtSt){
			// st && ed
			if(iAreaCmpS <= 0x00 && 0x00 <= iAreaCmpE) PutPixel(x + i, y + j, yc, uFlag);
			if(iAreaCmpS <= 0x10 && 0x10 <= iAreaCmpE) PutPixel(x - i, y + j, yc, uFlag);
			if(iAreaCmpS <= 0x20 && 0x20 <= iAreaCmpE) PutPixel(x - i, y - j, yc, uFlag);
			if(iAreaCmpS <= 0x30 && 0x30 <= iAreaCmpE) PutPixel(x + i, y - j, yc, uFlag);
		}else{
			// st || ed
			if(iAreaCmpS <= 0x00 || 0x00 <= iAreaCmpE) PutPixel(x + i, y + j, yc, uFlag);
			if(iAreaCmpS <= 0x10 || 0x10 <= iAreaCmpE) PutPixel(x - i, y + j, yc, uFlag);
			if(iAreaCmpS <= 0x20 || 0x20 <= iAreaCmpE) PutPixel(x - i, y - j, yc, uFlag);
			if(iAreaCmpS <= 0x30 || 0x30 <= iAreaCmpE) PutPixel(x + i, y - j, yc, uFlag);
		}
		
		if(f >= 0){
			--i;
			f -= 4 * a2 * i;
			h -= 4 * a2 * i - 2 * a2;
		}
		if(h < 0){
			++j;
			f += 4 * b2 * j + 2 * b2;
			h += 4 * b2 * j;
		}
	}
	
	// Polygon 合成
	if(uFlag & IMG_FILL) FillPolygon(yc);
}

void CVsdImage::DrawArc(
	int x, int y,
	int a, int b,
	int c, int d,
	double dStart, double dEnd,
	CPixel yc
){
	dStart = fmod(dStart, 360); if(dStart < 0) dStart += 360;
	dEnd   = fmod(dEnd  , 360); if(dEnd   < 0) dEnd   += 360;
	BOOL	bEdGtSt	= dEnd > dStart;
	
	int		iStX = (int)(1024 * a * abs(cos(ToRAD * dStart)));
	int		iStY = (int)(1024 * b * abs(sin(ToRAD * dStart)));
	int		iEdX = (int)(1024 * a * abs(cos(ToRAD * dEnd)));
	int		iEdY = (int)(1024 * b * abs(sin(ToRAD * dEnd)));
	
	int		iStart	= (int)dStart;
	int		iEnd	= (int)dEnd;
	int		iStArea	= (iStart / (360 / 4)) << 4;
	int		iEdArea	= (iEnd   / (360 / 4)) << 4;
	
	int	iAreaCmpS, iAreaCmpE;
	
	double		a2		= pow(a + 0.5, 2);
	double		a2_b2	= a2 / pow(b + 0.5, 2);
	double		c2		= pow(c + 0.5, 2);
	double		c2_d2	= c2 / pow(d + 0.5, 2);
	
	for(int j = 0; j <= b; ++j){
		int iScanS = (j <= d) ? (int)sqrt(c2 - c2_d2 * (j * j)) : 0;
		int iScanE = (int)sqrt(a2 - a2_b2 * (j * j));
		
		for(int i = iScanS; i <= iScanE; ++i){
			
			// (i,j) が iStar / iEnd の角度よりも大きい / 小さい を計算しておく
			iAreaCmpS = iStX * j - iStY * i;
			iAreaCmpS = iAreaCmpS == 0 ? 0 :
						iAreaCmpS >= 0 ? 1 : -1;
			iAreaCmpS = iStArea + ((iStArea & 0x10) ? iAreaCmpS : -iAreaCmpS);
			
			iAreaCmpE = iEdX * j - iEdY * i;
			iAreaCmpE = iAreaCmpE == 0 ? 0 :
						iAreaCmpE >= 0 ? 1 : -1;
			iAreaCmpE = iEdArea + ((iEdArea & 0x10) ? iAreaCmpE : -iAreaCmpE);
			
			if(bEdGtSt){
				// st && ed
				if(          iAreaCmpS <= 0x00 && 0x00 <= iAreaCmpE) PutPixel(x + i, y + j, yc);
				if(i &&      iAreaCmpS <= 0x10 && 0x10 <= iAreaCmpE) PutPixel(x - i, y + j, yc);
				if(i && j && iAreaCmpS <= 0x20 && 0x20 <= iAreaCmpE) PutPixel(x - i, y - j, yc);
				if(j &&      iAreaCmpS <= 0x30 && 0x30 <= iAreaCmpE) PutPixel(x + i, y - j, yc);
			}else{
				// st || ed
				if(          iAreaCmpS <= 0x00 || 0x00 <= iAreaCmpE) PutPixel(x + i, y + j, yc);
				if(i &&      iAreaCmpS <= 0x10 || 0x10 <= iAreaCmpE) PutPixel(x - i, y + j, yc);
				if(i && j && iAreaCmpS <= 0x20 || 0x20 <= iAreaCmpE) PutPixel(x - i, y - j, yc);
				if(j &&      iAreaCmpS <= 0x30 || 0x30 <= iAreaCmpE) PutPixel(x + i, y - j, yc);
			}
		}
	}
}

/*** DrawFont ***************************************************************/
// DrawFont* の Y Clip, x1 > ClipX2 は DrawText* でやっているので省く
// x2 < ClipX1 だけチェックすれば良い

int CVsdImage::DrawFont0(int x, int y, WCHAR c, CVsdFont& Font, CPixel yc){
	
	// 文字幅を得る
	CFontGlyph &FontGlyph = Font.FontGlyph(c);
	
	int iCellIncX = Font.IsFixed() ? Font.GetWidth() : FontGlyph.iCellIncX;
	int iOrgX = (iCellIncX - FontGlyph.iW) / 2;
	
	if(iOrgX + FontGlyph.iW <= m_iClipX1){
		// nop
	}else if(!Font.IsNoAntialias()){
		int iBmpW = (FontGlyph.iW + 3) & ~3;
		
		#ifdef AGRESSIVE_OPENMP
			#pragma omp parallel for
		#endif
		for(int j = 0; j < FontGlyph.iH; ++j) for(int i = 0; i < FontGlyph.iW; ++i){
			int iDensity = FontGlyph.buf[iBmpW * j + i];	// 0～64
			
			if(iDensity){
				if(iDensity == 64){
					PutPixel(x + iOrgX + i, y + FontGlyph.iOrgY + j, yc);
				}else{
					PutPixel(x + iOrgX + i, y + FontGlyph.iOrgY + j, CPixel::Blend<64>(yc, iDensity));
				}
			}
		}
	}else{
		int iBmpW = ((FontGlyph.iW + 31) & ~31) / 8;
		
		UINT uBitmap;
		#ifdef AGRESSIVE_OPENMP
			#pragma omp parallel for
		#endif
		for(int j = 0; j < FontGlyph.iH; ++j) for(int i = 0; i < FontGlyph.iW; ++i){
			if((i & 0x7) == 0) uBitmap = FontGlyph.buf[iBmpW * j + (i >> 3)];
			
			if(uBitmap & 0x80){
				PutPixel(x + iOrgX + i, y + FontGlyph.iOrgY + j, yc);
			}
			uBitmap <<= 1;
		}
	}
	
	return iCellIncX;
}

int CVsdImage::DrawFont(int x, int y, WCHAR c, CVsdFont& Font, CPixel yc, CPixel ycOutline){
	
	// フォントが存在しない文字なら，space の文字幅を返す
	if(!CVsdFont::ExistFont(c))
		return (Font.IsFixed()) ? Font.GetWidth() : Font.GetW_Space();
	
	if(Font.IsOutline()){
		DrawFont0(x + 1, y + 0, c, Font, ycOutline);
		DrawFont0(x - 1, y + 0, c, Font, ycOutline);
		DrawFont0(x + 0, y + 1, c, Font, ycOutline);
		DrawFont0(x + 0, y - 1, c, Font, ycOutline);
	}
	return DrawFont0(x, y, c, Font, yc);
}

/*** DrawText *************************************************************/

void CVsdImage::DrawText(int x, int y, LPCWSTR wszMsg, CVsdFont& Font, CPixel yc, CPixel ycOutline){
	
	if(x != POS_DEFAULT) m_iTextPosX = x;
	if(y != POS_DEFAULT) m_iTextPosY = y;
	
	x = m_iTextPosX;
	
	if(!IsClippedY(m_iTextPosY, m_iTextPosY + Font.GetHeight() - 1)){
		for(int i = 0; wszMsg[i]; ++i){
			if(x > m_iClipX2) break;
			x += DrawFont(x, m_iTextPosY, wszMsg[i], Font, yc, ycOutline);
		}
	}
	
	m_iTextPosY += Font.GetHeight();
}

void CVsdImage::DrawTextAlign(int x, int y, UINT uAlign, LPCWSTR wszMsg, CVsdFont& Font, CPixel yc, CPixel ycOutline){
	
	if(x != POS_DEFAULT) m_iTextPosX = x;
	if(y != POS_DEFAULT) m_iTextPosY = y;
	
	if(uAlign & ALIGN_HCENTER){
		x = m_iTextPosX - Font.GetTextWidth(wszMsg) / 2;
	}else if(uAlign & ALIGN_RIGHT){
		x = m_iTextPosX - Font.GetTextWidth(wszMsg);
	}else{
		x = m_iTextPosX;
	}
	
	if(uAlign & ALIGN_VCENTER){
		y = m_iTextPosY - Font.GetHeight() / 2;
	}else if(uAlign & ALIGN_BOTTOM){
		y = m_iTextPosY - Font.GetHeight();
	}else{
		y = m_iTextPosY;
	}
	
	if(!IsClippedY(y, y + Font.GetHeight() - 1)){
		for(int i = 0; wszMsg[i]; ++i){
			if(x > m_iClipX2) break;
			x += DrawFont(x, y, wszMsg[i], Font, yc, ycOutline);
		}
	}
	
	m_iTextPosY += Font.GetHeight();
}

/*** ポリゴン描画 (今は DrawCircle の fill にしか使ってないはず *************/

inline void CVsdImage::InitPolyFillData(void){
	std::fill(
		m_PolyFillData.begin(), m_PolyFillData.end(),
		FillInfo_t{std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()}
	);
	
	m_iPolyFillMinY = GetHeight() - 1;
	m_iPolyFillMaxY = 0;
}

inline void CVsdImage::FillPolygon(CPixel yc){
	#ifdef AGRESSIVE_OPENMP
		#pragma omp parallel for
	#endif
	for(int y = m_iPolyFillMinY; y <= m_iPolyFillMaxY; ++y){
		if(
			m_PolyFillData[y].fRight >= m_iClipX1 &&
			m_PolyFillData[y].fLeft  <= m_iClipX2
		){
			int x1 = (int)ceil(m_PolyFillData[y].fLeft);
			int x2 = (int)floor(m_PolyFillData[y].fRight);
			ClipX(x1, x2);
			
			FillLineC(x1, y, x2, yc);
		}
		m_PolyFillData[y].fRight	= -std::numeric_limits<float>::max();	// right
		m_PolyFillData[y].fLeft		=  std::numeric_limits<float>::max();	// left
	}
	m_iPolyFillMinY = GetHeight() - 1;
	m_iPolyFillMaxY = 0;
}

/*** まともなポリゴン描画 ***************************************************/

enum {
	EDGE_DEL_END	= 1,	// ライン終端点を削除
	EDGE_H			= 2,	// 水平ライン
	EDGE_H_DEL_END	= 3,	// 水平ライン & ライン終点を削除
};

#define GetCoordinateI(n) ToInt((pixs[n] + 0.5))

/*
	PolyFill : 多角形描画(アクティブ・非アクティブの判断をフラグで行う)
	
	DrawingArea_IF& draw : 描画領域
	GPixelOp& pset : 点描画に使う関数オブジェクト
	VecEdge& EdgeList : 生成した辺リスト
*/
void CVsdImage::DrawPolygon(const std::vector<double>& pixs, CPixel yc, UINT uFlag){
	
	if(!(uFlag & IMG_FILL)){
		int uCnt = (int)pixs.size();
		
		for(int i = 0; i < uCnt; i = i + 2){
			DrawLine1(
				GetCoordinateI(i),
				GetCoordinateI(i + 1),
				GetCoordinateI((i + 2) % uCnt),
				GetCoordinateI((i + 3) % uCnt),
				yc
			);
			if((uFlag & IMG_NOCLOSE) && i == uCnt - 4) break;
		}
		return;
	}
	
	// 凹んでいても塗れるモード
	
	// 頂点数が3未満（要素数6未満）または座標ペアが不完全な場合は何もしない
	const size_t n = pixs.size() / 2;
	if (n < 3) return;

	// Y座標の最小・最大（走査線範囲）を求める
	double minY = pixs[1];
	double maxY = pixs[1];
	for (size_t i = 1; i < n; ++i) {
		const double y = pixs[i * 2 + 1];
		if (y < minY) minY = y;
		if (y > maxY) maxY = y;
	}

	// 走査線Yの整数範囲
	int yStart = std::max(m_iClipY1, static_cast<int>(std::ceil(minY)));
	int yEnd   = std::min(m_iClipY2, static_cast<int>(std::floor(maxY)));
	if (yStart > yEnd) return;

	std::vector<double> intersections;
	intersections.reserve(n);

	// 各走査線 y についてポリゴン辺との交差X座標を求める
	for (int y = yStart; y <= yEnd; ++y) {
		const double scanY = static_cast<double>(y) + 0.5; // ピクセル中心基準でサンプリング
		intersections.clear();

		for (size_t i = 0; i < n; ++i) {
			const size_t j = (i + 1) % n;
			const double x0 = pixs[i * 2 + 0];
			const double y0 = pixs[i * 2 + 1];
			const double x1 = pixs[j * 2 + 0];
			const double y1 = pixs[j * 2 + 1];

			// 水平辺はスキップ（隣接辺の端点判定で処理）
			if (y0 == y1) continue;

			// 半開区間 [min(y0, y1), max(y0, y1)) で交差判定し、頂点共有時の二重カウントを防ぐ
			const bool cond1 = (y0 <= scanY) && (scanY < y1);
			const bool cond2 = (y1 <= scanY) && (scanY < y0);
			if (cond1 || cond2) {
				const double t = (scanY - y0) / (y1 - y0);
				const double xIntersect = x0 + t * (x1 - x0);
				intersections.push_back(xIntersect);
			}
		}

		if (intersections.size() < 2) continue;

		std::sort(intersections.begin(), intersections.end());

		// 交差点を2つずつペアにして水平線を描画
		for (size_t k = 0; k + 1 < intersections.size(); k += 2) {
			int x1 = static_cast<int>(std::ceil(intersections[k] - 0.5));
			int x2 = static_cast<int>(std::floor(intersections[k + 1] - 0.5));
			
			x1 = std::max(m_iClipX1, x1);
			x2 = std::min(m_iClipX2, x2);
			
			if (x1 <= x2) FillLineC(x1, y, x2, yc);
		}
	}
}
// 高速モード，凸図形のみ
void CVsdImage::DrawPolygonFast(UINT uEdgeCnt, Edge *EdgeList, CPixel yc){
	
	for(UINT u = 0; u < uEdgeCnt; ++u){
		UINT v = (u + 1) % uEdgeCnt;
		int y1 = ToInt(EdgeList[u].dy);
		int y2 = ToInt(EdgeList[v].dy);
		
		if(y1 == y2){
			PutPixel(ToInt(EdgeList[u].dx), y1, yc, IMG_FILL);
			PutPixel(ToInt(EdgeList[v].dx), y1, yc, IMG_FILL);
		}else{
			if(y1 > y2){
				y1 = y2;
				y2 = ToInt(EdgeList[u].dy);
			}
			
			PutPixel(ToInt(EdgeList[u].dx), ToInt(EdgeList[u].dy), yc, IMG_FILL);
			
			for(int y = y1 + 1; y < y2; ++y){
				PutPixel(
					ToInt(
						(EdgeList[v].dx - EdgeList[u].dx) *
						(y              - EdgeList[u].dy) /
						(EdgeList[v].dy - EdgeList[u].dy)
						+ EdgeList[u].dx
					), y, yc, IMG_FILL
				);
			}
		}
	}
	
	FillPolygon(yc);
}

/*** PutImage の座標，width 等補正関数 **************************************/

void CVsdImage::PutImage(
	int x, int y, CVsdImage& img, UINT uAlign,
	int iImgX, int iImgY, int iImgW, int iImgH
){
	if(iImgW < 0) iImgW = img.m_iWidth;
	if(iImgH < 0) iImgH = img.m_iHeight;
	
	/// アラインの計算 ///////////////////////////////////////////////////////
	
	if(uAlign & ALIGN_HCENTER){
		x -= iImgW / 2;
	}else if(uAlign & ALIGN_RIGHT){
		x -= iImgW;
	}
	
	if(uAlign & ALIGN_VCENTER){
		y -= iImgH / 2;
	}else if(uAlign & ALIGN_BOTTOM){
		y -= iImgH;
	}
	
	/// 座標補正 /////////////////////////////////////////////////////////////
	
	// イメージ座標
	int ix_st, ix_ed, iy_st, iy_ed;
	
	// ImgX の補正（m_iOffsX = 0）
	if(0 < iImgX){
		// 画像の途中から始めることになる
		ix_st = iImgX;
	}else{
		// 画像の先頭から始まる，ただし表示は右にずれることになる
		ix_st = 0;
		x     -= iImgX;
		iImgW += iImgX;
	}
	
	// スクリーン座標が左にはみ出していたら，補正
	if(x < 0){
		ix_st -= x;
		iImgW += x;
		x = 0;
	}
	
	// ImgW をはみ出していたら，iImgW を補正
	if(img.m_iWidth < ix_st + iImgW) iImgW = img.m_iWidth - ix_st;
	
	// スクリーン右をはみ出していたら，iImgW を補正
	if(GetWidth() < x + iImgW) iImgW = GetWidth() - x;
	ix_ed = ix_st + iImgW;
	
	// ImgY の補正（m_iOffsY = 0）
	if(0 < iImgY){
		// 画像の途中から始めることになる
		iy_st = iImgY;
	}else{
		// 画像の先頭から始まる，ただし表示は下にずれることになる
		iy_st = 0;
		y     -= iImgY;
		iImgH += iImgY;
	}
	
	// スクリーン座標が上にはみ出していたら，補正
	if(y < 0){
		iy_st -= y;
		iImgH += y;
		y = 0;
	}
	
	// ImgH をはみ出していたら，iImgH を補正
	if(img.m_iHeight < iy_st + iImgH) iImgH = img.m_iHeight - iy_st;
	
	// スクリーン下をはみ出していたら，iImgH を補正
	if(GetHeight() < y + iImgH) iImgH = GetHeight() - y;
	iy_ed = iy_st + iImgH;
	
	PutImageForEachTile(x, y, img, ix_st, iy_st, ix_ed, iy_ed);
}

/////////////////////////////////////////////////////////////////////////////
// 座標，width 等補正後
//   *ed はその座標を含まない

void CVsdImage::PutImageForEachTile(
	int x, int y, CVsdImage &img,
	int ix_st, int iy_st, int ix_ed, int iy_ed
){
	const int tileSize = static_cast<int>(CVsdImage::DIRTY_TILE_SIZE);

	const int tx_st = ix_st / tileSize;
	const int ty_st = iy_st / tileSize;
	const int tx_ed = (ix_ed - 1) / tileSize;
	const int ty_ed = (iy_ed - 1) / tileSize;

	const int numTileRows = ty_ed - ty_st + 1;
	const int numTileCols = tx_ed - tx_st + 1;
	const int totalTiles = numTileRows * numTileCols;
	if(totalTiles <= 0) return;

	#ifdef AGRESSIVE_OPENMP
		#pragma omp parallel for schedule(dynamic, 1)
	#endif

	for(int t = 0; t < totalTiles; ++t){
		const int ty = ty_st + (t / numTileCols);
		const int tx = tx_st + (t % numTileCols);

		if(!img.IsTileDirty(tx, ty)) continue;

		const int tile_ix_st = std::max(ix_st, tx * tileSize);
		const int tile_ix_ed = std::min(ix_ed, (tx + 1) * tileSize);
		const int tile_iy_st = std::max(iy_st, ty * tileSize);
		const int tile_iy_ed = std::min(iy_ed, (ty + 1) * tileSize);

		int cur_y = y + (tile_iy_st - iy_st);

		for(int iy = tile_iy_st; iy < tile_iy_ed; ++iy, ++cur_y){
			int cur_x = x + (tile_ix_st - ix_st);
			int iIndex = cur_x + cur_y * GetWidth();
			int iIdxSrc = img.GetWidth() * iy;

			for(int ix = tile_ix_st; ix < tile_ix_ed; ++ix, ++iIndex, ++cur_x){
				CPixel yc = img.m_ImgBuf[iIdxSrc + ix];

				if(yc.alfa != CPixel::kAlfaMax){
					if(yc.alfa){
						m_ImgBuf[iIndex] = CPixel::Blend(m_ImgBuf[iIndex], yc);
					}else{
						m_ImgBuf[iIndex] = yc;
					}
					MarkDirty(cur_x, cur_y);
				}
			}
		}
	}
}

/*** 針描画 *****************************************************************/

void CVsdImage::DrawNeedle(
	int x, int y, int r1, int r2,
	int iStart, int iEnd, double dVal,
	CPixel yc,
	int iWidth
){
	iStart %= 360;
	iEnd   %= 360;
	double dAngle = (iStart + ((iStart > iEnd ? 360 : 0) + (iEnd - iStart)) * dVal) * ToRAD;
	
	DrawLine(
		(int)(cos(dAngle) * r1) + x,
		(int)(sin(dAngle) * r1) + y,
		(int)(cos(dAngle) * r2) + x,
		(int)(sin(dAngle) * r2) + y,
		yc, iWidth
	);
}

/*** 丸型メーターパネル目盛り ***********************************************/

void CVsdImage::DrawRoundMeterScaleSub(
	int iCx, int iCy, int iR,
	int iLineLen1, int iLineWidth1, CPixel ycLine1, int iLine1Cnt,
	int iLineLen2, int iLineWidth2, CPixel ycLine2, int iLine2Cnt,
	int iMinDeg, int iMaxDeg,
	int iMinVal, int iMaxVal,
	int iRNum, CPixel ycNum, CVsdFont& Font
){
	int	i;
	int	iValRange = iMaxVal - iMinVal;
	WCHAR	wszBuf[SPRINTF_BUF];
	
	int iDegRange	= (iMaxDeg + 360 - iMinDeg) % 360;
	if(iDegRange == 0) iDegRange = 360;
	
	/*** メーターパネル ***/
	
	// iStep は切り上げ
	int	iStep = (iValRange + iLine1Cnt - 1) / iLine1Cnt;
	
	if(iStep == 0){
		iStep = 1;
	}else if(iValRange >= 1000){
		// 1000以上では，100単位に切り上げ
		iStep = (iStep + 90) / 100 * 100;
	}else if(iValRange >= 50){
		// 50以上では，10単位に切り上げ
		iStep = (iStep + 9) / 10 * 10;
	}
	
	if(iLine2Cnt < 1) iLine2Cnt = 1;
	double dZeroDeg = -iMinVal * iDegRange / (double)iValRange + iMinDeg;
	
	for(
		i =  iMinVal * iLine2Cnt / iStep;
		i <= iMaxVal * iLine2Cnt / iStep;
		++i
	){
		double dAngle = (iDegRange * i * iStep / (double)iLine2Cnt / iValRange + dZeroDeg) * ToRAD;
		
		// メーターパネル目盛り
		if(i % iLine2Cnt == 0){
			DrawLine(
				(int)(cos(dAngle) * iR) + iCx,
				(int)(sin(dAngle) * iR) + iCy,
				(int)(cos(dAngle) * (iR - iLineLen1)) + iCx,
				(int)(sin(dAngle) * (iR - iLineLen1)) + iCy,
				ycLine1,
				iLineWidth1
			);
			
			// メーターパネル目盛り数値
			if(iDegRange != 360 || i != iMaxVal * iLine2Cnt / iStep){
				swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%d", iStep * i / iLine2Cnt);
				DrawTextAlign(
					(int)(cos(dAngle) * iRNum) + iCx,
					(int)(sin(dAngle) * iRNum) + iCy,
					ALIGN_HCENTER | ALIGN_VCENTER,
					wszBuf, Font, ycNum
				);
			}
		}else{
			// 小目盛り
			DrawLine(
				(int)(cos(dAngle) * iR) + iCx,
				(int)(sin(dAngle) * iR) + iCy,
				(int)(cos(dAngle) * (iR - iLineLen2)) + iCx,
				(int)(sin(dAngle) * (iR - iLineLen2)) + iCy,
				ycLine2,
				iLineWidth2
			);
		}
	}
}

/*** リニアメーターパネル目盛り *********************************************/

void CVsdImage::DrawLinearMeterScaleSub(
	UINT uFlag,
	int iX, int iY, int iWidth,
	int iLineLen1, int iLineWidth1, CPixel ycLine1, int iLine1Cnt,
	int iLineLen2, int iLineWidth2, CPixel ycLine2, int iLine2Cnt,
	int iMinVal, int iMaxVal,
	int iNumPos, CPixel ycNum, CVsdFont& Font
){
	int	i;
	WCHAR	wszBuf[SPRINTF_BUF];
	
	/*** メーターパネル ***/
	
	if(iMinVal == iMaxVal) iMaxVal = iMinVal + 10;
	int	iValRange = iMaxVal - iMinVal;
	
	// iStep は切り上げ
	int	iStep = (iValRange + iLine1Cnt - 1) / iLine1Cnt;
	
	if(iStep == 0){
		iStep = 1;
	}else if(iValRange >= 1000){
		// 1000以上では，100単位に切り上げ
		iStep = (iStep + 90) / 100 * 100;
	}else if(iValRange >= 50){
		// 50以上では，10単位に切り上げ
		iStep = (iStep + 9) / 10 * 10;
	}
	
	if(iLine2Cnt < 1) iLine2Cnt = 1;
	int iZeroPos = -iMinVal * iWidth / iValRange;
	
	for(
		i =  iMinVal * iLine2Cnt / iStep;
		i <= iMaxVal * iLine2Cnt / iStep;
		++i
	){
		int iPos = (iWidth * i * iStep / iLine2Cnt / iValRange + iZeroPos);
		
		// メーターパネル目盛り
		if(i % iLine2Cnt == 0){
			if(uFlag & LMS_VERTICAL){
				DrawLine(iX, iY + iPos, iX + iLineLen1, iY + iPos, ycLine1, iLineWidth1);
			}else{
				DrawLine(iX + iPos, iY, iX + iPos, iY + iLineLen1, ycLine1, iLineWidth1);
			}
			// メーターパネル目盛り数値
			swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%d", iStep * i / iLine2Cnt);
			
			if(uFlag & LMS_VERTICAL){
				DrawTextAlign(iX + iNumPos, iY + iPos, uFlag, wszBuf, Font, ycNum);
			}else{
				DrawTextAlign(iX + iPos, iY + iNumPos, uFlag, wszBuf, Font, ycNum);
			}
		}else{
			// 小目盛り
			if(uFlag & LMS_VERTICAL){
				DrawLine(iX, iY + iPos, iX + iLineLen2, iY + iPos, ycLine2, iLineWidth2);
			}else{
				DrawLine(iX + iPos, iY, iX + iPos, iY + iLineLen2, ycLine2, iLineWidth2);
			}
		}
	}
}
