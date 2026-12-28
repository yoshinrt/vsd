/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdLog.h - CVsdLog class header
	
*****************************************************************************/

#pragma once

/*** macros *****************************************************************/

inline constexpr int TIME_NONE = INT_MIN;
inline constexpr int WATCHDOG_TIME = 0x70000000;

inline constexpr int WATCHDOG_REC_NUM = 2;		// ログ先頭の番犬分のレコード数
inline constexpr int TIME_STOP = 3000;			// 停車とみなす Log 時間間隔
inline constexpr int TIME_STOP_MARGIN = 300;	// 停車とみなす Log に付加する Log の時間差分
inline constexpr int KPH_STOP = 4;				// TIME_STOP を満たした時，停車とみなす速度

class CVsdFilter;

/*** Lap Time ***************************************************************/

enum {
	LAPMODE_HAND,		// 手動計測モード
	LAPMODE_GPS,		// GPS 自動計測モード
	LAPMODE_MAGNET,		// 磁気センサー自動計測モード
	LAPMODE_CHART,		// ラップチャート
};
enum {
	LAPSRC_VIDEO,		// 時計は Video フレーム
	LAPSRC_VSD,			// 時計は VSD ログ時計
	LAPSRC_GPS,			// 時計は GPS ログ時計
};

typedef struct {
	UINT	uLap;
	float	fLogNum;
	int		iTime;
} LAP_t;

class CLapLog {
  public:
	CLapLog(){
		// 初期化
		m_iLapNum		= 0;
		m_iBestTime		= TIME_NONE;
		m_iBestLap		= 0;
		m_iLapMode		= LAPMODE_HAND;
		m_iLapSrc		= LAPSRC_VIDEO;
		m_iLapIdx		= -1;
		m_iBestLogNumRunning	= 0;
	}
	
	void PushLap(LAP_t &Lap){
		m_Lap.push_back(Lap);
		
		if(
			m_iLapNum && Lap.iTime && (
				m_iBestTime == TIME_NONE || Lap.iTime < m_iBestTime
			)
		){
			m_iBestTime	= Lap.iTime;
			m_iBestLap	= m_iLapNum - 1;
		}
		
		++m_iLapNum;
	}
	
	std::vector<LAP_t>	m_Lap;
	int	m_iLapMode;
	int	m_iLapSrc;
	int	m_iLapNum;
	int	m_iBestTime;
	int	m_iBestLap;
	int	m_iLapIdx;
	int	m_iCurTime;		// 現在ラップ経過時間
	int	m_iDiffTime;
	int m_iBestLogNumRunning;
};

class CLapLogAll : public CLapLog {
  public:
	CLapLogAll(CVsdFilter* pVsd) : m_pVsd(pVsd){
		m_iStartFrame	= 0;
		m_iEndFrame		= INT_MAX;
		m_iCamCarIdx	= 0;
		m_iPrevFrame	= INT_MAX;
		m_iSearchStartIdx	= -1;
	}
	
	std::vector<std::wstring>		m_wstrName;
	std::vector<std::vector<int> >	m_LapTable;
	std::vector<int>				m_iAllLapIdx;
	std::vector<int>				m_iAllGapInfo;
	std::vector<int>				m_iPositionInfo;
	std::vector<int>				m_iLapLeader;
	
	int GetLapTime(int iCar, int iLap){
		if(iLap >= (int)m_LapTable[iCar].size()) --iLap;
		return (iLap < 1) ? TIME_NONE : (m_LapTable[iCar][iLap] - m_LapTable[iCar][iLap - 1]);
	}
	int GetLapTime(int iLap){
		return GetLapTime(m_iCamCarIdx, iLap);
	}
	
	int GetLapFrame(int iCar, int iLap){
		return m_iStartFrame +
			(int)(
				(double)(m_iEndFrame - m_iStartFrame) *
				(m_LapTable[iCar][iLap]            - CamCarLap()[0]) /
				(CamCarLap()[CamCarLap().size() - 1] - CamCarLap()[0])
			);
	}
	int GetLapFrame(int iLap){
		return GetLapFrame(m_iCamCarIdx, iLap);
	}
	
	int GetGap(int iCar){
		int iLap = m_iAllLapIdx[iCar];
		return m_LapTable[iCar][iLap] - m_LapTable[m_iLapLeader[iLap]][iLap];
	}
	
	std::vector<int>& CamCarLap(void){return m_LapTable[m_iCamCarIdx];}
	int LapChartRead(const wchar_t *wszFileName);
	void MakeCamLapData(int iStartFrame, int iEndFrame);
	void CalcLapInfo(int iFrameCnt, double dFPS);
	
	int	m_iStartFrame;
	int	m_iEndFrame;
	int	m_iCamCarIdx;
	int	m_iPrevFrame;
	int m_iSearchStartIdx;

private:
	CVsdFilter* m_pVsd;
};

/*** ログ 1項目 *************************************************************/

class CVsdLog;
class CLog {
	
public:
	CLog(CVsdLog *pParent) : m_pParent(pParent) {}
	virtual ~CLog() = default;

	// 値取得
	virtual double GetRaw(int    iIndex) = 0;
	virtual double Get(double dIndex) = 0;

	double Get();
	
	virtual double GetMin() = 0;
	virtual double GetMax() = 0;
	virtual void SetMaxMin(double dMaxVal, double dMinVal) = 0;
	
	// 値設定
	virtual void Set(int iIndex, double dVal) = 0;
	virtual void SetRaw(int iIndex, double dVal) = 0;
	virtual void InitMinMax(void) = 0;
	virtual int GetCnt(void) = 0;
	virtual void Resize(size_t size, double dVal) = 0;
	virtual void Reserve(size_t size) = 0;

private:
	CVsdLog *m_pParent;
};

template <class T, int Scale = 1>
class CLogVariant : public CLog {
	
  public:
	CLogVariant(CVsdLog* pParent, size_t size = 0) : CLog(pParent) {
		InitMinMax();
		if(size > 0) m_Log.reserve(size);
	}
	
	// 値取得
	double GetRaw(int    iIndex){return UnScaled(m_Log[iIndex]);}
	double Get(double dIndex){
		int nCnt = GetCnt();
		if(nCnt <= 0) return 0.0;
		if(dIndex <= 0.0) return GetRaw(0);
		if(dIndex >= nCnt - 1) return GetRaw(nCnt - 1);
		int idx = (int)dIndex;
		double alfa = dIndex - (double)idx;
		return
			GetRaw(idx) +
			(GetRaw(idx + 1) - GetRaw(idx)) * alfa;
	}
	
	double GetMin(){return UnScaled(m_Min);}
	double GetMax(){return UnScaled(m_Max);}
	virtual void SetMinRaw(double d){m_Min = Scaled(d);}
	virtual void SetMaxRaw(double d){m_Max = Scaled(d);}
	
	void SetMaxMin(double dMaxVal, double dMinVal){
		if(GetMin() > dMinVal) SetMinRaw(dMinVal);
		if(GetMax() < dMaxVal) SetMaxRaw(dMaxVal);
	}
	
	// 値設定
	void Set(int iIndex, double dVal){
		SetMaxMin(dVal, dVal);
		SetRaw(iIndex, dVal);
	}
	
	void SetRaw(int iIndex, double dVal){
		// ★無い値を線形補間する必要あり
		if(GetCnt() > iIndex) m_Log[iIndex] = Scaled(dVal);
		else while(GetCnt() <= iIndex) m_Log.push_back(Scaled(dVal));
	}
	
	int GetCnt(void){return (int)m_Log.size();}
	
	void InitMinMax(void){
		SetMax(m_Min);
		SetMin(m_Max);
	}
	
	void Resize(size_t size, double dVal){
		m_Log.resize(size, Scaled(dVal));
	}
	
	void Reserve(size_t size){m_Log.reserve(size);}
	
  protected:
	std::vector<T>	m_Log;
	T	m_Min;
	T	m_Max;
	
	// 最大・最小設定ヘルパ
	void SetMax(T &v){v = std::numeric_limits<T>::max();}
	void SetMin(T &v){v = std::numeric_limits<T>::lowest();}
	
	// 内部形式変換
	T Scaled(double d){return (T)(d * Scale);}
	double UnScaled(T v){return (double)v / Scale;}
};

typedef CLogVariant<int8_t>				CLogInt8;
typedef CLogVariant<int16_t>			CLogInt16;
typedef CLogVariant<int32_t>			CLogInt32;
typedef CLogVariant<uint8_t>			CLogUInt8;
typedef CLogVariant<uint16_t>			CLogUInt16;
typedef CLogVariant<uint32_t>			CLogUInt32;
typedef CLogVariant<double>				CLogDouble;
typedef CLogVariant<float>				CLogFloat;
typedef CLogVariant<short,	4096>		CLogShortQ12;
typedef CLogVariant<USHORT,	64>			CLogUShort64;
typedef CLogVariant<USHORT,	128>		CLogUShort128;
typedef CLogVariant<USHORT>				CLogUShort;
typedef CLogVariant<UINT,	1024>		CLogUIntQ10;
typedef CLogVariant<int,	1 << 23>	CLogIntQ23;

class CLogTime : public CLogVariant<int> {
  public:

	CLogTime(CVsdLog* pParent, size_t size = 0) : CLogVariant<int>(pParent, size) {}
	int GetIntRaw(int iIndex){return m_Log[iIndex];}
	int GetInt(double dIndex){
		double alfa = dIndex - (UINT)dIndex;
		return
			GetIntRaw((int)dIndex) +
			(int)((GetIntRaw((int)dIndex + 1) - GetIntRaw((int)dIndex)) * alfa);
	}
};

class CLogFloatOffset : public CLogFloat {
  public:
	CLogFloatOffset(CVsdLog* pParent, size_t size = 0) : CLogFloat(pParent, size) {
		m_dBaseVal	= 0;
	}
	
	// 値取得
	double GetRaw(int    iIndex){return CLogFloat::GetRaw(iIndex) + m_dBaseVal;}
	
	double GetDiff(int    iIndex){return CLogFloat::GetRaw(iIndex);}
	double GetDiff(double dIndex){
		double alfa = dIndex - (UINT)dIndex;
		return
			GetDiff((int)dIndex) +
			(GetDiff((int)dIndex + 1) - GetDiff((int)dIndex)) * alfa;
	}
	
	double GetMin(){return CLogFloat::GetMin() + m_dBaseVal;}
	double GetMax(){return CLogFloat::GetMax() + m_dBaseVal;}
	void SetMinRaw(double d){CLogFloat::SetMinRaw(d - m_dBaseVal);}
	void SetMaxRaw(double d){CLogFloat::SetMaxRaw(d - m_dBaseVal);}
	
	void SetRaw(int iIndex, double dVal){
		CLogFloat::SetRaw(iIndex, dVal - m_dBaseVal);
	}
	
	void SetBaseVal(double dVal){m_dBaseVal = dVal;}
	
  protected:
	double	m_dBaseVal;
};

class CLogDirection : public CLogUShort128 {
  public:
	CLogDirection(CVsdLog* pParent, size_t size = 0) : CLogUShort128(pParent, size) {}
	
	double Get(double dIndex){
		int nCnt = GetCnt();
		if(nCnt <= 0) return 0.0;
		if(dIndex <= 0.0) return GetRaw(0);
		if(dIndex >= nCnt - 1) return GetRaw(nCnt - 1);
		int idx = (int)dIndex;
		double alfa = dIndex - (double)idx;
		double a = GetRaw(idx);
		double b = GetRaw(idx + 1);
		
		if     (a - b >= 180) a -= 360;
		else if(a - b < -180) b -= 360;
		
		double dResult = a + (b - a)* alfa;
		if(dResult < 0) dResult += 360;
		
		return dResult;
	}
};

/*** 1個のログセット ********************************************************/

class CVsdLog {
	
  public:
	int GetCnt(void){return m_pLogTime->GetCnt();}
	
	/////////////////////////
	
	int		m_iLogNum;
	double	m_dLogNum;
	
	double	m_dFreq;
	INT64	m_iLogStartTime;	// ログ開始時間
	
	// VSD ログ位置自動認識用
	int		m_iCalibStart;
	int		m_iCalibStop;
	
	// ログの map
	std::map<std::string, std::unique_ptr<CLog>> m_Logs;
	
	// コンストラクタ・デストラクタ
	CVsdLog(CVsdFilter *pVsd);
	~CVsdLog();
	
	UINT GPSLogRescan();
	void RotateMap(double dAngle);
	double GetIndex(double dFromVal, int *piFrom, int *piLog, int iPrevIdx = -1);
	double GetIndex(int iTime, int iPrevIdx = -1);
	
	#ifdef DEBUG
 void Dump(const char *szFileName);
	#endif
	
	BOOL IsDataExist(int iLogNum){
		return 0 <= iLogNum && iLogNum < GetCnt();
	}
	
	int ReadLog(LPCWSTR wszFileName, LPCWSTR wszReaderFunc, std::unique_ptr<CLapLog> &pLapLog);
	
	static double GPSLogGetLength(
		double dLong0, double dLati0,
		double dLong1, double dLati1
	);
	
	// 番犬追加
	void AddWatchDog(void);
	void AddStopRecord(int iIndex, int iTime){
		if(m_pLogSpeed) SetSpeed(iIndex, 0);
		if(m_pLogGx) SetGx(iIndex, 0);
		if(m_pLogGy) SetGy(iIndex, 0);
		SetTime(iIndex, iTime);
	}
	
	// element 生成
	
	CLog *GenerateElement(const std::string& u8strKey, size_t size = 0, const std::string& type = "");
	
	// レコードコピー
	void CopyRecord(int iTo, int iFrom);
	
	// CLog 取得
	CLog *GetLog(const std::string& u8strKey){
		auto itr = m_Logs.find(u8strKey);
		if(itr == m_Logs.end()){
			return nullptr;
		}
		return itr->second.get();
	}
	
	// set / get 関数
	double Get(const std::string& u8strKey, double dIndex){
		auto itr = m_Logs.find(u8strKey);
		if(itr == m_Logs.end()) return NaN;	// 要素なし
		return itr->second->Get(dIndex);
	}
	
	double GetMin(const std::string& u8strKey){
		CLog	*pLog = GetLog(u8strKey);
		return pLog ? pLog->GetMin() : NaN;
	}
	
	double GetMax(const std::string& u8strKey){
		CLog	*pLog = GetLog(u8strKey);
		return pLog ? pLog->GetMax() : NaN;
	}
	
	#define DEF_LOG(name)	DEF_LOG_T(name, CLogFloat)
	#define DEF_LOG_T(name, type)	type	*m_pLog##name;
	#include "def_log.h"
	
	#define DEF_LOG(name) double name(void){return m_pLog##name->Get(m_dLogNum);}
	#include "def_log.h"
	#define DEF_LOG(name) double name(int    iIndex){return m_pLog##name->GetRaw(iIndex);}
	#include "def_log.h"
	#define DEF_LOG(name) double name(double dIndex){return m_pLog##name->Get(dIndex);}
	#include "def_log.h"
	
	#define DEF_LOG(name)	void Set##name(int iIndex, double dVal){m_pLog##name->Set(iIndex, dVal);}
	#include "def_log.h"
	
	#define DEF_LOG(name)	void SetRaw##name(int iIndex, double dVal){m_pLog##name->SetRaw(iIndex, dVal);}
	#include "def_log.h"
	
	double DateTime(void){
		return (m_pLogTime->Get(m_dLogNum) + m_iLogStartTime);
	}
	
	int GetTime(int    iIndex)	{return m_pLogTime->GetIntRaw(iIndex);}
	int GetTime(double dIndex)	{return m_pLogTime->GetInt(dIndex);}
	int GetTime(void)			{return m_pLogTime->GetInt(m_dLogNum);}
	
	double X0(int    iIndex){return (Longitude(iIndex) - Longitude(0)) * m_dLong2Meter;}
	double X0(double dIndex){return (Longitude(dIndex) - Longitude(0)) * m_dLong2Meter;}
	double Y0(int    iIndex){return (Latitude (iIndex) - Latitude (0)) * m_dLati2Meter;}
	double Y0(double dIndex){return (Latitude (dIndex) - Latitude (0)) * m_dLati2Meter;}
	
  private:
	std::vector<std::string> GetLogKeys(JSContext* ctx);
	CVsdFilter *m_pVsd;
	
	double m_dLong2Meter;
	double m_dLati2Meter;
};
