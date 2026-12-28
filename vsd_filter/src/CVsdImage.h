/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdImage.h - Image file operation
	
*****************************************************************************/

#pragma once
#include "CPixel.h"
#include "CVsdFont.h"
#include "CHttpClient.h"

//////////////////////////////////////////////////////////////////////////////

class CVsdImage {
	/*** new type ***************************************************************/
	
	typedef struct {
		float fLeft, fRight;
	} FillInfo_t;
	
	/* 辺の定義 */
	struct Edge {
		double	dx, dy;	// 座標
	};
	
	static constexpr int IMG_INET_ASYNC = 0x1;
	
  public:
	CVsdImage();
	
	CVsdImage(qjsb::Value file, qjsb::Value flag);
	/* !js_constructor
		.constructor<qjsb::Value, qjsb::Value>()
	*/
	~CVsdImage();
	void Dispose();	// !js_func
	
	UINT Load(LPCWSTR wszFileName, UINT uFlag = 0);
	void Clone(const CVsdImage *pOrg);
	void Swap(CVsdImage *pOrg);
	
	void Initialize(int x, int y);
	void Clear();
	
	void MarkDirty(int x1, int y1, int x2, int y2, int padding = 0.0);
	void MarkDirty(int x1, int y1){
		m_DirtyTiles[x1 / DIRTY_TILE_SIZE + y1 / DIRTY_TILE_SIZE * m_iDirtyCols] = 1;
	}
	
	bool IsTileDirtyByIndex(int tileIdx) const {
		if(tileIdx < 0 || tileIdx >= static_cast<int>(m_DirtyTiles.size())) return false;
		return m_DirtyTiles[tileIdx] != 0;
	}
	bool IsTileDirty(int tx, int ty) const {return IsTileDirtyByIndex(ty * m_iDirtyCols + tx);}
	
	inline CPixel GetPixel0(int x, int y){
		return m_ImgBuf[x + y * m_iWidth];
	}
	
	inline CPixel GetPixel(int x, int y){
		if(0 <= x && x < m_iWidth && 0 <= y && y < m_iHeight) return GetPixel0(x, y);
		return color_transparent;
	}
	
	template<typename Tx, typename Ty>
	CPixel Resampling(Tx x, Ty y);
	CPixel ResamplingX(double x0, double x1, int y);
	CPixel ResamplingY(int x, double y0, double y1);
	UINT Resize(int iWidth, int iHeight);			// !js_func
	UINT Rotate(int cx, int cy, double dAngle);	// !js_func
	
	UINT WaitAsyncLoadComplete(int iMsec);	// !js_func
	
	int	GetWidth(void)		{return m_iWidth;}	// !js_var:Width
	int	GetHeight(void)		{return m_iHeight;}	// !js_var:Height
	
	int GetStatus(){return m_iStatus;}	// !js_var:Status
	
	/*** 画像オペレーション *************************************************/
	// *C なメソッドは，クリッピングが完了している想定
	
	void PutPixelC(int x, int y, CPixel yc){
		if(yc.alfa == CPixel::kAlfaMax) return;
		
		int index = x + y * m_iWidth;
		
		if (yc.alfa == 0){
			m_ImgBuf[index] = yc;
		}else{
			m_ImgBuf[index] = CPixel::Blend(m_ImgBuf[index], yc);
		}
	}

	void PutPixel(int x, int y, CPixel yc, UINT uFlag);
	void PutPixel(int x, int y, CPixel yc){	// !js_func
		if(!IsClipped(x, y)){
			PutPixelC(x, y, yc);
			MarkDirty(x, y);
		}
	}
	
	void FillLineC(int x1, int y1, int x2, CPixel yc);
	
	void PutImage(	// !js_func
		int x, int y, CVsdImage& img,
		UINT uAlign = 0,		// !default:0
		int iImgX = 0,			// !default:0
		int iImgY = 0,			// !default:0
		int iImgW = INT_MIN,	// !default:INT_MIN
		int iImgH = INT_MIN		// !default:INT_MIN
	);
	// 座標，width 等補正後
	void PutImageForEachTile(
		int x, int y, CVsdImage& img,
		int ix_st, int iy_st, int ix_ed, int iy_ed
	);
	
	void DrawLine1(double x1, double y1, double x2, double y2, CPixel yc, UINT uPattern = 0xFFFFFFFF);
	void DrawLine1AA(double x1, double y1, double x2, double y2, CPixel yc);
	
	void DrawLine(		// !js_func
		double x1, double y1, double x2, double y2,
		CPixel yc,
		double width,		// !default:1
		UINT uPattern = 0xFFFFFFFF	// !default:0xFFFFFFFF
	);
	
	void DrawLineAA(		// !js_func
		double x1, double y1, double x2, double y2,
		CPixel yc,
		double width = 1		// !default:1
	);
	
	void DrawRect(	// !js_func
		int x1, int y1, int x2, int y2,
		CPixel yc,
		UINT uFlag	// !default:0
	);
	void DrawCircle(	// !js_func
		int x, int y, int r,
		CPixel yc,
		UINT uFlag		// !default:0
	);
	void DrawCircle(int x, int y, int a, int b, CPixel yc, UINT uFlag);
	void DrawArc(
		int x, int y,
		int a, int b,
		double dStart, double dEnd,
		CPixel yc,
		UINT uFlag
	);
	void DrawArc(
		int x, int y,
		int a, int b,
		int c, int d,
		double dStart, double dEnd,
		CPixel yc
	);
	
	/* !js_bind
		.method("DrawArc", [](JSContext* ctx, CVsdImage* self, int argc, JSValueConst* argv) -> JSValue {
			if(argc == 9){
				self->DrawArc(
					qjsb::from_js<int>(ctx, argv[0]),
					qjsb::from_js<int>(ctx, argv[1]),
					qjsb::from_js<int>(ctx, argv[2]),
					qjsb::from_js<int>(ctx, argv[3]),
					qjsb::from_js<int>(ctx, argv[4]),
					qjsb::from_js<int>(ctx, argv[5]),
					qjsb::from_js<double>(ctx, argv[6]),
					qjsb::from_js<double>(ctx, argv[7]),
					CPixel(qjsb::from_js<int>(ctx, argv[8]))
				);
			}else if(7 <= argc && argc <= 8){
				self->DrawArc(
					qjsb::from_js<int>(ctx, argv[0]),
					qjsb::from_js<int>(ctx, argv[1]),
					qjsb::from_js<int>(ctx, argv[2]),
					qjsb::from_js<int>(ctx, argv[3]),
					qjsb::from_js<double>(ctx, argv[4]),
					qjsb::from_js<double>(ctx, argv[5]),
					qjsb::from_js<int>(ctx, argv[6]),
					argc <= 7 ? 0 : qjsb::from_js<int>(ctx, argv[7])
				);
			}else{
				JsErrorNumOfArg();
			}
			
			return JS_UNDEFINED;
		})
	*/
	
	int DrawFont0(int x, int y, WCHAR c, CVsdFont& Font, CPixel yc);
	int DrawFont(int x, int y, WCHAR c, CVsdFont& Font, CPixel yc, CPixel ycOutline = color_black);
	void DrawText(// !js_func
		int x, int y, LPCWSTR wszMsg, CVsdFont& Font,
		CPixel yc,						// !default:color_white
		CPixel ycOutline = color_black	// !default:color_black
	);
	void DrawTextAlign(// !js_func
		int x, int y, UINT uAlign, LPCWSTR wszMsg, CVsdFont& Font,
		CPixel yc,						// !default:color_white
		CPixel ycOutline = color_black	// !default:color_black
	);
	
	// ポリゴン描写
	void InitPolyFillData(void);
	void FillPolygon(CPixel yc);
	void DrawPolygon(
		const std::vector<double>& pixs,
		CPixel yc,
		UINT uFlag
	);
	/* !js_bind
		.method("DrawPolygon", [](JSContext* ctx, CVsdImage* self, int argc, JSValueConst* argv) -> JSValue {
			if(!(2 <= argc && argc <= 3)) JsErrorNumOfArg();
			
			self->DrawPolygon(
				qjsb::from_js<std::vector<double> >(ctx, argv[0]),
				CPixel(qjsb::from_js<int>(ctx, argv[1])),
				argc <= 2 ? 0 : qjsb::from_js<UINT>(ctx, argv[2])
			);
			
			return JS_UNDEFINED;
		})
	*/
	void DrawPolygonFast(UINT uEdgeCnt, Edge *EdgeList, CPixel yc);
	
	void DrawRoundMeterScaleSub(	// !js_func
		int iCx, int iCy, int iR,
		int iLineLen1, int iLineWidth1, CPixel ycLine1, int iLine1Cnt,
		int iLineLen2, int iLineWidth2, CPixel ycLine2, int iLine2Cnt,
		int iMinDeg, int iMaxDeg,
		int iMinVal, int iMaxVal,
		int iRNum, CPixel ycNum, CVsdFont& Font
	);
	
	void DrawLinearMeterScaleSub(	// !js_func
		UINT uFlag,
		int iX, int iY, int iWidth,
		int iLineLen1, int iLineWidth1, CPixel ycLine1, int iLine1Cnt,
		int iLineLen2, int iLineWidth2, CPixel ycLine2, int iLine2Cnt,
		int iMinVal, int iMaxVal,
		int iNumPos, CPixel ycNum, CVsdFont& Font
	);
	
	void DrawNeedle(// !js_func
		int x, int y, int r1, int r2,
		int iStart, int iEnd, double dVal,
		CPixel yc,
		int iWidth // !default:1
	);
	
	//////////////////////////////////////////////////////////////////////////
	
	enum {
		IMG_FILL		= (1 << 0),
		IMG_NOCLOSE		= (1 << 1),
	};
	
	enum {
		ALIGN_LEFT		= 0,
		ALIGN_TOP		= 0,
		ALIGN_HCENTER	= 1 << 0,
		ALIGN_RIGHT		= 1 << 1,
		ALIGN_VCENTER	= 1 << 2,
		ALIGN_BOTTOM	= 1 << 3,
		DRAW_MAP_START	= 1 << 4,	// DrawMap 専用フラグ，スタートライン描画
		IMG_LOADMAP		= 1 << 5,	// 地図用軌跡描画
		LMS_VERTICAL	= 1 << 4,	// DrawLinearMeterScale 専用フラグ
	};
	
	static constexpr int POS_DEFAULT = 0x80000000;
	
	// clip
	int m_iClipX1, m_iClipY1, m_iClipX2, m_iClipY2;
	void SetClip(
		int x1 = INVALID_INT,
		int y1 = INVALID_INT,
		int x2 = INVALID_INT,
		int y2 = INVALID_INT
	){
		if(x1 > x2){int x = x1; x1 = x2; x2 = x;}
		if(y1 > y2){int y = y1; y1 = y2; y2 = y;}
		
		if(x1 < 0 || x1 == INVALID_INT) x1 = 0;
		if(x2 >= GetWidth() || x2 == INVALID_INT) x2 = GetWidth() - 1;
		if(y1 < 0 || y1 == INVALID_INT) y1 = 0;
		if(y2 >= GetHeight() || y2 == INVALID_INT) y2 = GetHeight() - 1;
		
		m_iClipX1 = x1;
		m_iClipX2 = x2;
		m_iClipY1 = y1;
		m_iClipY2 = y2;
	}
	
	template <class T> static void Sort2(T &a, T &b){if(a > b) std::swap<T>(a, b);}
	
	BOOL IsClippedX(int x1, int x2){
		return x1 < m_iClipX1 && x2 < m_iClipX1 || x1 > m_iClipX2 && x2 > m_iClipX2;
	}
	
	BOOL IsClippedY(int y1, int y2){
		return y1 < m_iClipY1 && y2 < m_iClipY1 || y1 > m_iClipY2 && y2 > m_iClipY2;
	}
	
	BOOL IsClipped(int x1, int y1, int x2, int y2){
		return IsClippedX(x1, x2) || IsClippedY(y1, y2);
	}
	
	BOOL IsClipped(int x1, int y1, int x2){
		return (
			IsClippedX(x1, x2) ||
			(y1 < m_iClipY1 || y1 > m_iClipY2)
		);
	}
	
	BOOL IsClipped(int x1, int y1){
		return (
			(x1 < m_iClipX1 || x1 > m_iClipX2) ||
			(y1 < m_iClipY1 || y1 > m_iClipY2)
		);
	}

	void ClipX(int& x1, int& x2) const {
		x1 = x1 < m_iClipX1 ? m_iClipX1 : x1;
		x2 = x2 > m_iClipX2 ? m_iClipX2 : x2;
	}

	void ClipY(int& y1, int& y2) const {
		y1 = y1 < m_iClipY1 ? m_iClipY1 : y1;
		y2 = y2 > m_iClipY2 ? m_iClipY2 : y2;
	}

	void Clip(int& x1, int& y1, int& x2, int& y2) const {
		ClipX(x1, x2);
		ClipY(y1, y2);
	}
	
	//////////////////////////////////////////////////////////////////////////
	
	// メンバ変数
	std::atomic<int> m_iStatus{ CHttpClient::Loading }; // volatile int から置換
	std::unique_ptr<CHttpClient> m_pHttpClient;
	
	std::vector<CPixel>	m_ImgBuf;
	int m_iWidth	= 0;
	int m_iHeight	= 0;
	
	std::mutex				m_Mutex;
	std::condition_variable	m_CondVar;
	bool					m_bLoading = false;
	
	static inline constexpr uint32_t DIRTY_TILE_SIZE = 32;
	
	int						m_iDirtyCols	= 0;
	int						m_iDirtyRows	= 0;
	std::vector<uint8_t>	m_DirtyTiles;

	int m_iTextPosX, m_iTextPosY;
	
  private:
	std::vector<FillInfo_t> m_PolyFillData;
	int m_iPolyFillMinY;
	int m_iPolyFillMaxY;
};
