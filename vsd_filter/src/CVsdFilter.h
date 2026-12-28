/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdFilter.h - CVsdFilter class header
	
*****************************************************************************/

#pragma once

#include "CVsdParam.h"
#include "CVsdLog.h"
#include "CVsdFont.h"
#include "CScript.h"
#include "CVsdImage.h"
#include "CPixel.h"
#include "CVsdLogJs.h"

#ifdef AVS_PLUGIN
	#include "avisynth.h"
#else
	#include "filter.h"
#endif

/****************************************************************************/

inline constexpr char PROG_NAME[] = "VSDFilter";
inline constexpr char PROG_NAME_J[] = "VSDメーター合成";
inline constexpr wchar_t PROG_NAME_J_W[] = L"VSDメーター合成";
inline constexpr char PROG_NAME_LONG[] = "`VSDFilter' vehicle data logger overlay plugin";

inline constexpr char DEFAULT_SKIN[] = "standard_r.js";
inline constexpr wchar_t DEFAULT_SKIN_W[] = L"standard_r.js";
inline constexpr char PLUGIN_DIR[] = "vsd_plugins";
inline constexpr wchar_t PLUGIN_DIR_W[] = L"vsd_plugins\\";
inline constexpr char LOG_READER_DIR[] = "_log_reader";
inline constexpr wchar_t LOG_READER_DIR_W[] = L"_log_reader";

// パラメータを変換
#define GetLogIndex(frame, to, prev) \
	m_##to##Log->GetIndex(frame, &m_Param.m_iVideoStart, &m_Param.m_i##to##Start, prev)

/*** new type ***************************************************************/

class CVsdFilter : public CVsdImage
	#ifdef AVS_PLUGIN
		, public GenericVideoFilter
	#endif
{
  public:
	~CVsdFilter();
	void Constructor(void);
	void Destructor(void);
	
	BOOL DrawVSD(void);
	void Overlay(
		CVsdImage &img,
		int x = 0, int y = 0,
		int ix_st = 0, int iy_st = 0, int ix_ed = INT_MAX, int iy_ed = INT_MAX
	);
	
	/*** 画像オペレーション *************************************************/
	
	void DrawGraphSingle(	// !js_func
		int x1, int y1, int x2, int y2,
		const std::string& u8strKey,
		LPCWSTR wszFormat,
		CVsdFont& Font,
		CPixel yc
	);
	
	void DrawGraphSub(
		int x1, int y1, int x2, int y2,
		LPCWSTR wszFormat,
		CVsdFont& Font,
		CPixel yc,
		CVsdLog& Log,
		CLog	&Data
	);
	
	enum {
		GRAPH_HTILE	= 1 << 30,
		GRAPH_VTILE	= 1 << 31,
	};
	
	void DrawSyncGraph(	// !js_func
		int x1, int y1, int x2, int y2,
		CVsdFont& Font
	);
	
	// 同期情報表示
	void DrawSyncInfo(// !js_func
		int x, int y, CVsdFont& Font,
		UINT uAlign = 0	// !default:0
	);
	
	WCHAR *DrawSyncInfoFormatTime(WCHAR	*pBuf, UINT uBufSize, INT64 &iBaseTime, int iTime);
	
	void DrawSyncInfoSub(
		int x, int y, CVsdFont& Font,
		LPCWSTR	wszCaption,
		INT64	&iBaseTime,
		int		iCurTime,
		int		iStartTime,
		int		iEndTime
	);
	
	void DrawGSnake(// !js_func
		int iCx, int iCy, int iR, int iIndicatorR, int iWidth,
		CPixel ycBall, CPixel ycLine,
		double dLength	// !default:3
	);
	
	void DrawMap(
		int x1, int y1, int x2, int y2,
		UINT uFlag,
		int iWidth,
		int iIndicatorR,
		CPixel ycIndicator,
		CPixel ycG0,
		CPixel ycGPlus,
		CPixel ycGMinus,
		int	iLength = INVALID_INT
	);
	void DrawMap(
		int x1, int y1, int x2, int y2,
		int iLineWidth,
		int iZoomLv,
		CPixel yc
	);
	
	/* !js_bind
		// 引数 8個の方は argv[4] は無視してそれ以外を渡す
		.method("DrawMap", [](JSContext* ctx, CVsdFilter* self, int argc, JSValueConst* argv) -> JSValue {
			if(argc == 8){
				self->DrawMap(
					qjsb::from_js<int>(ctx, argv[0]),
					qjsb::from_js<int>(ctx, argv[1]),
					qjsb::from_js<int>(ctx, argv[2]),
					qjsb::from_js<int>(ctx, argv[3]),
					qjsb::from_js<int>(ctx, argv[5]),
					qjsb::from_js<int>(ctx, argv[6]),
					CPixel(qjsb::from_js<int>(ctx, argv[7]))
				);
			}else if(11 <= argc && argc <= 12){
				self->DrawMap(
					qjsb::from_js<int>(ctx, argv[0]),
					qjsb::from_js<int>(ctx, argv[1]),
					qjsb::from_js<int>(ctx, argv[2]),
					qjsb::from_js<int>(ctx, argv[3]),
					qjsb::from_js<int>(ctx, argv[4]),
					qjsb::from_js<int>(ctx, argv[5]),
					qjsb::from_js<int>(ctx, argv[6]),
					CPixel(qjsb::from_js<int>(ctx, argv[7])),
					CPixel(qjsb::from_js<int>(ctx, argv[8])),
					CPixel(qjsb::from_js<int>(ctx, argv[9])),
					CPixel(qjsb::from_js<int>(ctx, argv[10])),
					argc <= 11 ? INVALID_INT : qjsb::from_js<int>(ctx, argv[11])
				);
			}else{
				JsErrorNumOfArg();
			}
			
			return JS_UNDEFINED;
		})
	*/
	
	void DrawMapPosition(	// !js_func
		int x1, int y1, int x2, int y2,	UINT uFlag,
		int iLineWidth, CPixel yc,
		CVsdFont& Font,
		CPixel ycFont,					// !default:color_white
		CPixel ycOutline = color_black	// !default:color_black
	);
	void DrawLapTime(	// !js_func
		int x, int y, UINT uAlign, CVsdFont& Font,
		CPixel yc,			// !default:color_white
		CPixel ycBest,		// !default:color_cyan
		CPixel ycPlus,		// !default:color_red
		CPixel ycOutline		// !default:color_black
	);
	void DrawLapTimeLog(	// !js_func
		int x, int y, UINT uAlign, int iNum, CVsdFont& Font,
		CPixel yc,			// !default:color_white
		CPixel ycBest,		// !default:color_cyan
		CPixel ycOutline		// !default:color_black
	);
	void DrawRaceLapTime(	// !js_func
		int x, int y, UINT uAlign, int iNum, CVsdFont& Font,
		CPixel yc,			// !default:color_white
		CPixel ycOutline		// !default:color_black
	);
	
	// ラップタイム情報
	std::string FormatTime(int iTime); // !js_func
	std::wstring FormatTimeW(int iTime);

	int CurTime(){	// !js_var:ElapsedTime
		if(!m_LapLog) return TIME_NONE;
		return m_LapLog->m_iCurTime;
	}
	int BestLapTime(){	// !js_var:BestLapTime
		if(!m_LapLog) return TIME_NONE;
		return m_LapLog->m_iBestTime;
	}
	int DiffTime(){	// !js_var:DiffTime
		if(!m_LapLog) return TIME_NONE;
		return m_LapLog->m_iDiffTime;
	}
	int LapTime(){	// !js_var:LapTime
		if(!m_LapLog || m_LapLog->m_iLapIdx < 0){
			return TIME_NONE;
		}else if(m_LapLog->m_Lap[m_LapLog->m_iLapIdx + 1].iTime){
			return m_LapLog->m_Lap[m_LapLog->m_iLapIdx + 1].iTime;
		}
		return m_LapLog->m_Lap[m_LapLog->m_iLapIdx].iTime;
	}
	
	int LapCnt(void){// !js_var:LapCnt
		if(!m_LapLog) return 0;
		return m_LapLog->m_Lap[m_LapLog->m_iLapIdx + 1].uLap;
	}
	int MaxLapCnt(void){// !js_var:MaxLapCnt
		return m_LapLog ? m_LapLog->m_Lap[m_LapLog->m_iLapNum - 1].uLap : 0;
	}
	
	void DispErrorMessage(LPCWSTR wszMsg){Print(wszMsg);}
	void DispErrorMessage(LPCSTR szMsg){DispErrorMessage(Utf8ToWide(szMsg).c_str());}
	
	// ダイアログ設定リード
	
	int LineTrace(void){return m_Param.m_iMapLength;}	// !js_var:Config_map_length
	int MapAngle(void){return m_Param.m_iMapAngle;}		// !js_var:Config_map_angle
	int DispLap(void){return m_Param.m_bShowLapTime;}	// !js_var:Config_lap_time
	int DispGraph(void){return m_Param.m_bShowGraph;}	// !js_var:Config_graph
	
	std::wstring	m_wstrSkinDir;
	std::wstring	m_wstrPluginDir;
	
	std::string GetSkinDirU(){	return WideToUtf8(m_wstrSkinDir);}	// !js_const:SkinDir
	std::string GetPluginDirU(){return WideToUtf8(m_wstrPluginDir);}	// !js_const:VsdRootDir
	
	// リビジョン番号
	static const int	m_iRevision;	// !js_const:Revision
	static const int	m_iPrivateBuild;	// !js_const:PrivateBuild
	
	// ログリードヘルパ
	int ReadLog(std::unique_ptr<CVsdLog> &pLog, LPCWSTR wszFileName, LPCWSTR wszReaderFunc);
	double LapNum2LogNum(CVsdLog *Log, int iLapNum);
	std::unique_ptr<CLapLog> CreateLapTimeHand(int iLapSrc);
	std::unique_ptr<CLapLog> CreateLapTimeAuto(void);
	void CalcLapTime(void);
	
	// ラップチャートリーダ
	int LapChartRead(const wchar_t *wszFileName);
	
	// スキン dir 取得
	std::wstring &SetSkinFileDir(const std::wstring& wstrSkinFile){
		if(wstrSkinFile.empty()){
			m_wstrSkinDir.clear();
			return m_wstrSkinDir;
		}
		
		m_Param.m_wstrSkinFile = wstrSkinFile;
		
		// スキンファイル名を CWD=m_wstrPluginDir とみなしフルパスに変換
		auto wstrSkinPath = StrTokFile(wstrSkinFile, STF_FULL | STF_PATH2, m_wstrPluginDir);
		
		// ↑のディレクトリ名を得る
		m_wstrSkinDir = wstrSkinPath;
		return m_wstrSkinDir;
	}
	
	// プラグイン dll dir 取得
	std::wstring &SetPluginDir(void){
		m_wstrPluginDir = StrTokFile(GetModuleFileNameDirectString(m_hInst), STF_PATH2) + PLUGIN_DIR_W;
		return m_wstrPluginDir;
	}
	
	CVsdParam m_Param;

	double GetStartLineWidth() const {
		return m_Param.m_iStartWidth / 10.0;
	}
	
	std::unique_ptr<CVsdLog> m_VsdLog;
	std::unique_ptr<CVsdLog> m_GpsLog;
	CVsdLog *m_CurLog;
	std::unique_ptr<CLapLog> m_LapLog;
	
	// ログ選択
	// VSD log を優先，ただしチェックボックスでオーバーライドできる
	void SelectLogVsd(){
		m_CurLog = (m_Param.m_bPreferGps && m_GpsLog || !m_VsdLog) ? m_GpsLog.get() : m_VsdLog.get();
	}
	
	// GPS log を優先
	void SelectLogGPS(){
		m_CurLog = m_GpsLog ? m_GpsLog.get() : m_VsdLog.get();
	}
	
	// Laptime 計算用
	void SelectLogForLapTime(){
		m_CurLog =
			m_LapLog && m_LapLog->m_iLapSrc == LAPSRC_VSD
			? m_VsdLog.get() : m_GpsLog.get();
	}
	
	BOOL ParseMarkStr(const char *szMark);
	
	BOOL		m_bCalcLapTimeReq;
	
	// JavaScript 用パラメータ
	
	#define DEF_LOG(name) double Get##name(void){\
		if(m_VsdLog && m_VsdLog->m_pLog##name) return m_VsdLog->name(); \
		return m_GpsLog->name(); \
	}
	#include "def_log.h"
	
	double DateTime(){	// !js_var:DateTime
		if     (m_VsdLog) return m_VsdLog->DateTime();
		else if(m_GpsLog) return m_GpsLog->DateTime();
		return NaN;
	}
	
	static HINSTANCE	m_hInst;	// dll handle
	
	void DeleteScript(void){
		m_Script.reset();
		m_LogJs.reset();
	}
	
	static void OpenConsole(void);
	static void Print(LPCWSTR wszMsg);
	
	std::unique_ptr<CScript> m_Script;
	
  private:
	// GDI+オブジェクト（画像展開に必要）
	Gdiplus::GdiplusStartupInput	m_gdiplusStartupInput;
	ULONG_PTR						m_gdiplusToken;
	
	std::unique_ptr<CVsdLogJs> m_LogJs;

	// スタートライン@GPS 計測モード
	double	m_dStartLineX1;
	double	m_dStartLineY1;
	double	m_dStartLineX2;
	double	m_dStartLineY2;
	
	void SetFrameMark(int iFrame);
	int  GetFrameMark(int iFrame);
	
	// 解像度変更検出用
	int		m_iWidth;
	int		m_iHeight;
	BOOL	m_bSaving;

	INT64	m_iVideoStartTime;
	
#ifdef AVS_PLUGIN
	/*** AviSynth ***********************************************************/
  public:
	CVsdFilter(
		PClip _child,
		AVSValue args,
		IScriptEnvironment* env
	);
	
	PVideoFrame __stdcall GetFrame(int n, IScriptEnvironment* env);
	int __stdcall SetCacheHints(int cachehints, int frame_range);

	/////////////
	
	int GetIndex(int x, int y){return m_iBytesPerLine * y + x * 2;}
	void PutPixelC(int iIndex, CPixel yc, int iAlfa);
	
	// 仮想関数
	int	GetWidth(void)		{return m_SrcFrame->GetRowSize()>>1;}
	int	GetHeight(void)		{return m_SrcFrame->GetHeight();}
	int	GetFrameMax(void)	{return vi.num_frames;}									// !js_var:MaxFrameCnt
	int	GetFrameCnt(void)	{return m_iFrameCnt;}									// !js_var:FrameCnt
	double GetFPS(void)		{return (double)vi.fps_numerator / vi.fps_denominator;} // !js_var:FramePerSecond
	int IsSaving(void)		{return m_Param.m_bSaving;}								// !js_var:IsSaving
	
	// パラメータ
	int	m_iFrameCnt;
	int m_iBytesPerLine;
	std::vector<int> m_iMark;
	
	BYTE		*m_pPlane;
	PVideoFrame	m_SrcFrame;
#else
	/*** AviUtl *************************************************************/
	
  public:
	void						*editp;
	FILTER						*filter;
	std::unique_ptr<FILE_INFO>	fileinfo;
	FILTER_PROC_INFO			*fpip;
	
	CVsdFilter(FILTER *filter, void *editp);
	
	int GetIndex(int x, int y){return fpip->max_w * y + x;}
	
	bool ConfigSave(const wchar_t *wszFileName);
	bool ConfigLoad(const wchar_t *wszFileName);
	
	BOOL ReadVsdLog(HWND hwnd);
	BOOL ReadGPSLog(HWND hwnd);
	void SetSkinName(const wchar_t *wszSkinFile, HWND hwnd);

	// ログリーダ用
	BOOL CreateLogFileNameFilter(void);
	BOOL FileOpenDialog(std::wstring &wstrOut, std::wstring &wszReaderFunc);
	std::wstring				m_wstrLogFilter;
	std::vector<std::wstring>	m_vecReaderFunc;
	
	// 仮想関数
	int	GetWidth(void)		{return fpip->w;}
	int	GetHeight(void)		{return fpip->h;}
	int	GetFrameMax(void)	{return filter->exfunc->get_frame_n(editp);}
	int	GetFrameCnt(void)	{return fpip->frame;}
	double	GetFPS(void)	{return (double)fileinfo->video_rate / fileinfo->video_scale;}
	int IsSaving(void)		{return filter->exfunc->is_saving(editp);}
	
	// 1スライダ調整用パラメータ
	int	m_iAdjustPointNum;
	int	m_iAdjustPointVid[2];
	int	m_iAdjustPointVsd[2];
	int	m_iAdjustPointGPS[2];
	
	void GetFileCreationTime(void);
#endif
};
