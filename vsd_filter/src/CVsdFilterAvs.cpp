/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	vsd_filter_avs.cpp - vsd_filter for AviSynth
	
*****************************************************************************/

#include "StdAfx.h"

#include "CVsdFilter.h"
#include "rev_num.h"

const AVS_Linkage* AVS_linkage = nullptr;

/****************************************************************************/

enum {
	ARGID_CLIP,
	
	#define DEF_PARAM_STR(name, type, var, init, ...)	ARGID_##name,
	#define DEF_PARAM_TRK	DEF_PARAM_STR
	#define DEF_PARAM_CHK	DEF_PARAM_STR
	#define DEF_PARAM_SDW	DEF_PARAM_STR
	#include "def_param.h"
	
	ARGID_MARK,
	ARGID_NUM
};

/*** コンストラクタ・デストラクタ *******************************************/

// param 指定
CVsdFilter::CVsdFilter(
	PClip _child,
	AVSValue args,
	IScriptEnvironment* env
) : GenericVideoFilter(_child){
	
	Constructor();	// 基本クラスのコンストラクタ
	
	const char *p;
	
	if(!GenericVideoFilter::vi.IsYUY2()) env->ThrowError("%s: requires YUY2 input.", PROG_NAME);
	
	// 引数指定により初期化
	#define DEF_PARAM_STR(name, type, var, init, ...)	if(args[ARGID_ ## name].Defined()) m_Param.var = AnsiToWide(args[ARGID_ ## name].AsString(""));
	#define DEF_PARAM_TRK(name, type, var, init, ...)	if(args[ARGID_ ## name].Defined()) m_Param.var = args[ARGID_ ## name].AsInt();
	#define DEF_PARAM_CHK	DEF_PARAM_TRK
	#define DEF_PARAM_SDW	DEF_PARAM_TRK
	#include "def_param.h"
	
	// mark= 引数処理
	if (p = args[ARGID_MARK].AsString("")) ParseMarkStr(p);
	
	// ラップチャート
	if(!m_Param.m_wstrLapChart.empty()){
		if(!LapChartRead(m_Param.m_wstrLapChart.c_str())){
			env->ThrowError("%s: read lap chart \"%s\" failed.", PROG_NAME, m_Param.m_wstrLapChart.c_str());
		}
	}
	
	// ログリード
	if(!m_Param.m_wstrLogFile.empty()){
		if(!ReadLog(m_VsdLog, m_Param.m_wstrLogFile.c_str(), m_Param.m_wstrLogFileReader.c_str())){
			env->ThrowError("%s: read log \"%s\" failed.", PROG_NAME, m_Param.m_wstrLogFile.c_str());
		}
	}
	
	// GPS ログリード
	if (!m_Param.m_wstrGPSLogFile.empty()) {
		if (!ReadLog(m_GpsLog, m_Param.m_wstrGPSLogFile.c_str(), m_Param.m_wstrGPSLogFileReader.c_str())) {
			env->ThrowError("%s: read GPS log \"%s\" failed.", PROG_NAME, m_Param.m_wstrGPSLogFile.c_str());
		}
	}

	// スキンロード
	if(!m_Param.m_wstrSkinFile.empty()){
		SetSkinFileDir(m_Param.m_wstrSkinFile.c_str());
	}else{
		SetSkinFileDir(DEFAULT_SKIN_W);
	}
}

CVsdFilter::~CVsdFilter(){
	Destructor();	// 基本クラスのデストラクタ
	
}

/*** PutImage ***************************************************************/

void CVsdFilter::Overlay(
	CVsdImage &img, int x, int y,
	int ix_st, int iy_st, int ix_ed, int iy_ed
){
	x     &= ~1;
	ix_st &= ~1;
	ix_ed &= ~1;
	
	if(ix_st > ix_ed) std::swap(ix_st, ix_ed);
	if(iy_st > iy_ed) std::swap(iy_st, iy_ed);
	
	ix_ed = std::min(ix_ed, img.GetWidth());
	iy_ed = std::min(iy_ed, img.GetHeight());
	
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
		const int cur_x_base = x + (tile_ix_st - ix_st);

		for(int iy = tile_iy_st; iy < tile_iy_ed; ++iy, ++cur_y){
			int	iIndex = GetIndex(cur_x_base, cur_y);	// バイト index
			int iImgIdx = img.GetWidth() * iy;
			
			for(int ix = tile_ix_st; ix < tile_ix_ed; ix += 2, iIndex += 4){
				CPixel yc0 = img.m_ImgBuf[iImgIdx + ix];
				CPixel yc1 = img.m_ImgBuf[iImgIdx + ix + 1];
				
				// 2ピクセルともに透明
				if(yc0.alfa == CPixel::kAlfaMax && yc1.alfa == CPixel::kAlfaMax) continue;

				uint8_t *p = (uint8_t *)m_pPlane + iIndex;
				
				// 2ピクセルが共に 100% 不透明
				if(yc0.alfa == 0 && yc1.alfa == 0){
					p[0] = yc0.y;
					p[1] = (yc0.cb + yc1.cb) >> 1;
					p[2] = yc1.y;
					p[3] = (yc0.cr + yc1.cr) >> 1;
				}
				
				// そうではなかった
				else{
					int cr	= (yc0.cr + yc1.cr) >> 1;
					int cb	= (yc0.cb + yc1.cb) >> 1;
					
					// 0:偶数xのy  1:cb  2:奇数xのy  3:cr
					
					if(yc0.alfa != CPixel::kAlfaMax){
						if(yc0.alfa == 0){
							p[0] = yc0.y;
							p[1] = cb;
						}else{
							int alfa0  = yc0.alfa + (yc0.alfa >> 7);
							
							p[0] = ((p[0] * alfa0) >> 8) + yc0.y;
							p[1] = (((p[1] - 0x80) * alfa0) >> 8) + cb;
						}
					}
					
					if(yc1.alfa != CPixel::kAlfaMax){
						if(yc1.alfa == 0){
							p[2] = yc1.y;
							p[3] = cr;
						}else{
							int alfa1  = yc1.alfa + (yc1.alfa >> 7);
							
							p[2] = ((p[2] * alfa1) >> 8) + yc1.y;
							p[3] = (((p[3] - 0x80) * alfa1) >> 8) + cr;
						}
					}
				}
			}
		}
	}
}

/*** フレームをマーク *******************************************************/

void CVsdFilter::SetFrameMark(int iFrame){
	m_iMark.push_back(iFrame);
};

int CVsdFilter::GetFrameMark(int iFrame){
	UINT	u;
	for(u = 0; u < m_iMark.size(); ++u){
		if(m_iMark[u] >= iFrame) return m_iMark[u];
	}
	return -1;
}

/****************************************************************************/

PVideoFrame __stdcall CVsdFilter::GetFrame(int n, IScriptEnvironment* env){
	m_SrcFrame = child->GetFrame(n, env);
	env->MakeWritable(&m_SrcFrame);
	
	m_iBytesPerLine		= m_SrcFrame->GetPitch();
	m_iFrameCnt			= n;
	
	m_pPlane			= m_SrcFrame->GetWritePtr();
	
	DrawVSD();
	
	return m_SrcFrame;
}

int __stdcall CVsdFilter::SetCacheHints(int cachehints, int frame_range){
	if(cachehints == CACHE_GET_MTMODE) return MT_SERIALIZED;
	return 0;
}
AVSValue __cdecl Create_VSDFilter(AVSValue args, void* user_data, IScriptEnvironment* env){
	return new CVsdFilter(
		args[0].AsClip(),
		args,
		env
	);
}

extern "C" __declspec(dllexport) const char* __stdcall AvisynthPluginInit3(
	IScriptEnvironment* env,
	const AVS_Linkage* const vectors
){
	AVS_linkage = vectors;
	
	env->AddFunction("VSDFilter",
		"c"
		#define DEF_PARAM_STR(name, type, var, init, ...)	"[" #name "]s"
		#define DEF_PARAM_TRK(name, type, var, init, ...)	"[" #name "]i"
		#define DEF_PARAM_CHK	DEF_PARAM_TRK
		#define DEF_PARAM_SDW	DEF_PARAM_TRK
		#include "def_param.h"
		"[mark]s",
		Create_VSDFilter, 0
	);
	
	static const std::string pluginInfo = std::string(PROG_NAME_LONG) + " " + PROG_REVISION_STR;
	return pluginInfo.c_str();
}
