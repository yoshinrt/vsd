/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdFilter.cpp - CVsdFilter class implementation
	
*****************************************************************************/

#include "StdAfx.h"
#include "CVsdFilter.h"

/*** macros *****************************************************************/

#define SPRINTF_BUF		128
#define DEFAULT_FONT	"ＭＳ ゴシック"

/*** パラメータ調整用スピードグラフ *****************************************/

#define GRAPH_SCALE	(1.0 / SLIDER_TIME * 2)	// 1dot あたりの log 時間
#define GRAPH_STEP	1						// x をこれ dot ずつのステップで描く

void CVsdFilter::DrawGraphSingle(
	int x1, int y1, int x2, int y2,
	const std::string& u8strKey,
	LPCWSTR wszFormat,
	CVsdFont& Font,
	CPixel yc
){
	CVsdLog 	*pLog;
	CLog	*pData;
	
	// key から log を探す
	if(m_VsdLog && (pData = m_VsdLog->GetLog(u8strKey))){
		pLog = m_VsdLog.get();
	}else if(m_GpsLog && (pData = m_GpsLog->GetLog(u8strKey))){
		pLog = m_GpsLog.get();
	}else{
		// 有効な Log がないので帰る
		return;
	}
	
	DrawGraphSub(
		x1, y1, x2, y2,
		wszFormat, Font, yc, *pLog, *pData
	);
}

void CVsdFilter::DrawGraphSub(
	int x1, int y1, int x2, int y2,
	LPCWSTR wszFormat,
	CVsdFont& Font,
	CPixel yc,
	CVsdLog& Log,
	CLog	&Data
){
	int	iWidth  = x2 - x1 + 1;
	int iHeight = y2 - y1 + 1;
	
	int		iPrevY = INVALID_INT;
	double	dVal;
	WCHAR	wszBuf[SPRINTF_BUF];
	
	int		iTime0 = Log.GetTime() - (int)((iWidth / 2) * GRAPH_SCALE);
	int		iIndex = -1;
	double	dIndex;
	
	// 0 ラインを描く
	if(Data.GetMax() >= 0 && Data.GetMin() <= 0){
		int iPosY = y2 - (int)(-Data.GetMin() * iHeight / (Data.GetMax() - Data.GetMin()));
		DrawLine1(
			x1, iPosY, x2, iPosY,
			CPixel::Blend(yc, CPixel::kDensityMax / 4)
		);
	}
	
	for(int x = 0; x < iWidth; x += GRAPH_STEP){
		dIndex = Log.GetIndex(iTime0 + (int)(x * GRAPH_SCALE), iIndex);
		iIndex = (int)dIndex;
		
		dVal = Data.Get(dIndex);
		
		int iPosY = y2 - (int)((dVal - Data.GetMin()) * iHeight / (Data.GetMax() - Data.GetMin()));
		if(iPrevY != INVALID_INT)
			DrawLine1(x1 + x - GRAPH_STEP, iPrevY, x1 + x, iPosY, yc);
		
		iPrevY = iPosY;
		
		if(x == iWidth / 2){
			int x = x1 + iWidth / 2;
			DrawLine1(
				x, iPosY,
				x + 10, iPosY - 10,
				yc
			);
			
			swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), wszFormat, dVal);
			DrawText(
				x + 10,
				iPosY - 10 - Font.GetHeight(),
				wszBuf, Font, yc
			);
		}
	}
}

// スピード・タコグラフ
void CVsdFilter::DrawSyncGraph(int x1, int y1, int x2, int y2, CVsdFont& Font){
	CLog	*pLog;
	
	if(m_VsdLog && (pLog = m_VsdLog->m_pLogSpeed)){
		DrawGraphSub(
			x1, y1, x2, y2,
			L"%.0f km/h", Font, color_orange,
			*m_CurLog,
			*pLog
		);
	}
	
	if(m_GpsLog && (pLog = m_GpsLog->m_pLogSpeed)){
		DrawGraphSub(
			x1, y1, x2, y2,
			L"%.0f km/h", Font, color_cyan,
			*m_GpsLog,
			*pLog
		);
	}
}

/*** G スネーク描画 *********************************************************/

void CVsdFilter::DrawGSnake(
	int iCx, int iCy, int iR, int iIndicatorR, int iWidth,
	CPixel ycBall, CPixel ycLine,
	double dLength
){
	int	iGx = 0, iGy = 0;
	int	i;
	
	SelectLogVsd;
	
	if(m_CurLog && m_CurLog->m_pLogGx){
		if(dLength > 0){
			
			int iGxPrev = INVALID_INT, iGyPrev;
			
			for(i = -(int)(dLength * m_CurLog->m_dFreq) ; i <= 1 ; ++i){
				
				if(m_CurLog->m_iLogNum + i >= 0){
					// i == 1 時は最後の中途半端な LogNum
					iGx = (int)(((i != 1) ? m_CurLog->Gx(m_CurLog->m_iLogNum + i) : m_CurLog->Gx()) * iR);
					iGy = (int)(((i != 1) ? m_CurLog->Gy(m_CurLog->m_iLogNum + i) : m_CurLog->Gy()) * iR);
					
					iGx = (int)(iGx);
					
					if(iGxPrev != INVALID_INT) DrawLine(
						iCx + iGx, iCy - iGy, iCx + iGxPrev, iCy - iGyPrev,
						ycLine, iWidth
					);
					
					iGxPrev = iGx;
					iGyPrev = iGy;
				}
			}
		}else{
			iGx = (int)(m_CurLog->Gx() * iR);
			iGy = (int)(m_CurLog->Gy() * iR);
		}
	}else{
		iGx = iGy = 0;
	}
	
	// G インジケータ
	DrawCircle(
		iCx + iGx, iCy - iGy, iIndicatorR,
		ycBall, CVsdFilter::IMG_FILL
	);
}

/*** 走行軌跡表示 ***********************************************************/

void CVsdFilter::DrawMap(
	int x1, int y1, int x2, int y2,
	UINT uFlag,
	int iLineWidth,
	int iIndicatorR,
	CPixel ycIndicator,
	CPixel ycG0,
	CPixel ycGPlus,
	CPixel ycGMinus,
	int	iLength
){
	double dGx, dGy;
	int	iGx, iGy;
	int i;
	
	SelectLogGPS;
	
	if(iLength == INVALID_INT) iLength = LineTrace();
	
	if(!iLength || !m_CurLog || !m_CurLog->m_pLogX) return;
	
	if(iLineWidth  < 1) iLineWidth  = 1;
	if(iIndicatorR < 1) iIndicatorR = 1;
	
	double dMapSizeX = m_CurLog->m_pLogX->GetMax() - m_CurLog->m_pLogX->GetMin();
	double dMapOffsX = m_CurLog->m_pLogX->GetMin();
	double dMapSizeY = m_CurLog->m_pLogY->GetMax() - m_CurLog->m_pLogY->GetMin();
	double dMapOffsY = m_CurLog->m_pLogY->GetMin();
	
	int iWidth  = x2 - x1 + 1;
	int iHeight = y2 - y1 + 1;
	double dScaleX = iWidth  / dMapSizeX;
	double dScaleY = iHeight / dMapSizeY;
	double dScale;
	
	if(dScaleX < dScaleY){
		// 幅律速なので y1 を再計算
		dScale = dScaleX;
		if(uFlag & ALIGN_HCENTER){
			y1 = y1 + (iHeight - (int)(dMapSizeY * dScale)) / 2;
		}else if(uFlag & ALIGN_BOTTOM){
			y1 = y1 + (iHeight - (int)(dMapSizeY * dScale));
		}
	}else{
		// 高さ律速なので x1 を再計算
		dScale = dScaleY;
		if(uFlag & ALIGN_HCENTER){
			x1 = x1 + (iWidth - (int)(dMapSizeX * dScale)) / 2;
		}else if(uFlag & ALIGN_BOTTOM){
			x1 = x1 + (iWidth - (int)(dMapSizeX * dScale));
		}
	}
	
	int iGxPrev = INVALID_INT, iGyPrev;
	
	int iLineSt, iLineEd;
	
	if(m_LapLog){
		iLineSt = (int)LapNum2LogNum(m_CurLog, m_LapLog->m_iLapIdx);
		iLineEd = m_LapLog->m_iLapIdx < m_LapLog->m_iLapNum - 1 ?
			(int)LapNum2LogNum(m_CurLog, m_LapLog->m_iLapIdx + 1) :
			m_CurLog->GetCnt() - 1;
	}else{
		iLineSt = 0;
		iLineEd = m_CurLog->GetCnt() - 1;
	}
	
	if(dMapSizeX <= 10000 && dMapSizeY <= 10000){
		// 一辺が 10km を超えたら，サーキットのログじゃないとみなし
		// 全ログの軌跡を表示
		// そうでなければ，走行軌跡長さにしたがって描画長さを決定
		
		if(m_CurLog->m_iLogNum - iLineSt > (int)(iLength * m_CurLog->m_dFreq))
			iLineSt = m_CurLog->m_iLogNum - (int)(iLength * m_CurLog->m_dFreq);
		
		if(iLineEd - m_CurLog->m_iLogNum > (int)(iLength * m_CurLog->m_dFreq))
			iLineEd = m_CurLog->m_iLogNum + (int)(iLength * m_CurLog->m_dFreq);
	}
	
	for(i = iLineSt; i <= iLineEd ; ++i){
		#define GetMapPos(p, a) (((p) - dMapOffs ## a) * dScale)
		iGx = x1 + (int)GetMapPos(m_CurLog->X(i), X);
		iGy = y1 + (int)GetMapPos(m_CurLog->Y(i), Y);
		
		if(iGxPrev != INVALID_INT){
			if(
				(iGx - iGxPrev) * (iGx - iGxPrev) +
				(iGy - iGyPrev) * (iGy - iGyPrev) >= (25)
			){
				// Line の色用に G を求める
				
				double dG = m_CurLog->Gy(i);
				int iAlfa = (int)(dG / (dG >= 0 ? m_CurLog->m_pLogGy->GetMax() : m_CurLog->m_pLogGy->GetMin()) * 256);
				if(iAlfa < 0) iAlfa = 0;
				else if(iAlfa > 256) iAlfa = 256;
				
				// Line を引く
				DrawLine(
					iGx,     iGy,
					iGxPrev, iGyPrev,
					CPixel::Blend(ycG0, dG >= 0 ? ycGPlus : ycGMinus, iAlfa, 256),
					iLineWidth
				);
				iGxPrev = iGx;
				iGyPrev = iGy;
			}
		}else{
			iGxPrev = iGx;
			iGyPrev = iGy;
		}
	}
	
	// MAP インジケータ (自車)
	dGx = x1 + GetMapPos(m_CurLog->X(), X);
	dGy = y1 + GetMapPos(m_CurLog->Y(), Y);
	
	DrawCircle(
		(int)(dGx), (int)dGy, iIndicatorR,
		ycIndicator, CVsdFilter::IMG_FILL
	);
	
	// スタートライン表示
	if((uFlag & DRAW_MAP_START) && m_LapLog && m_LapLog->m_iLapMode == LAPMODE_GPS){
		double dAngle = m_Param.m_iMapAngle * (-ToRAD / 10);
		
		int xs1 = x1 + (int)(( cos(dAngle) * m_dStartLineX1 + sin(dAngle) * m_dStartLineY1 - dMapOffsX) * dScale);
		int ys1 = y1 + (int)((-sin(dAngle) * m_dStartLineX1 + cos(dAngle) * m_dStartLineY1 - dMapOffsY) * dScale);
		int xs2 = x1 + (int)(( cos(dAngle) * m_dStartLineX2 + sin(dAngle) * m_dStartLineY2 - dMapOffsX) * dScale);
		int ys2 = y1 + (int)((-sin(dAngle) * m_dStartLineX2 + cos(dAngle) * m_dStartLineY2 - dMapOffsY) * dScale);
		
		DrawLine1(xs1, ys1, xs2, ys2, color_blue);
	}
	SelectLogVsd;
}

/*** 走行軌跡表示 ***********************************************************/

static inline int Lng2Pix(double dLng, int iZoomLv){
	return (int)((dLng + 180) / 360.0 * (1 << (iZoomLv + 8)));
}

static inline int Lat2Pix(double dLat, int iZoomLv){
	double dRad = dLat * (M_PI / 180);
	return (int)((1 - log(tan(dRad) + 1 / cos(dRad)) / M_PI) / 2 * (1 << (iZoomLv + 8)));
}

void CVsdFilter::DrawMap(
	int x1, int y1, int x2, int y2,
	int iLineWidth,
	int iZoomLv,
	CPixel yc
){
	SelectLogGPS;
	
	if(!m_CurLog || !m_CurLog->m_pLogX) return;
	if(iLineWidth  < 1) iLineWidth  = 1;
	
	SetClip(x1, y1, x2, y2);
	
	// センター座標
	for(int iStep = -1; iStep <= 1; iStep += 2){
		int iX, iY;
		int iOffsX = (x1 + x2) / 2 - Lng2Pix(m_CurLog->Longitude(), iZoomLv);
		int iOffsY = (y1 + y2) / 2 - Lat2Pix(m_CurLog->Latitude(),  iZoomLv);
		int iPrevX = Lng2Pix(m_CurLog->Longitude(m_CurLog->m_iLogNum), iZoomLv) + iOffsX;
		int iPrevY = Lat2Pix(m_CurLog->Latitude (m_CurLog->m_iLogNum), iZoomLv) + iOffsY;
		
		int iIdxEnd = m_CurLog->m_iLogNum + iStep;
		
		for(
			int iLogIdx = m_CurLog->m_iLogNum + iStep;
			0 <= iLogIdx && iLogIdx < m_CurLog->GetCnt();
			iLogIdx += iStep
		){
			iX = Lng2Pix(m_CurLog->Longitude(iLogIdx), iZoomLv) + iOffsX;
			iY = Lat2Pix(m_CurLog->Latitude(iLogIdx), iZoomLv) + iOffsY;
			
			// 5px 以上離れてたら描画
			if((iX - iPrevX) * (iX - iPrevX) + (iY - iPrevY) * (iY - iPrevY) >= 25){
				DrawLine(iX, iY, iPrevX, iPrevY, yc, iLineWidth);
				iPrevX = iX;
				iPrevY = iY;
				
				// iIdxEnd は，最後にクリッピング内に描画した idx から *5 したもの，
				// その範囲を超えたら描画処理終了
				if(
					x1 < iPrevX && iPrevX < x2 &&
					y1 < iPrevY && iPrevY < y2
				){
					iIdxEnd = m_CurLog->m_iLogNum + (iLogIdx - m_CurLog->m_iLogNum) * 5;
				}
				if(iStep > 0 ? iIdxEnd < iLogIdx : iIdxEnd > iLogIdx) break;
			}
		}
	}
	
	SetClip();
	SelectLogVsd;
}

/*** 走行位置表示 ***********************************************************/

void CVsdFilter::DrawMapPosition(
	int x1, int y1, int x2, int y2,	UINT uFlag,
	int iLineWidth, CPixel yc,
	CVsdFont& Font, CPixel ycFont, CPixel ycOutline
){
	int	x, y;
	int i;
	CLapLogAll *pLap = reinterpret_cast<CLapLogAll *>(m_LapLog.get());
	
	// ラップチャートを未リードならリターン
	if(!m_LapLog || m_LapLog->m_iLapMode != LAPMODE_CHART) return;
	
	SelectLogGPS;
	
	if(!m_CurLog || !m_CurLog->m_pLogX) return;
	
	DrawMap(
		x1, y1, x2, y2, uFlag, iLineWidth, 0,
		color_transparent, yc, yc, yc
	);
	
	double dMapSizeX = m_CurLog->m_pLogX->GetMax() - m_CurLog->m_pLogX->GetMin();
	double dMapOffsX = m_CurLog->m_pLogX->GetMin();
	double dMapSizeY = m_CurLog->m_pLogY->GetMax() - m_CurLog->m_pLogY->GetMin();
	double dMapOffsY = m_CurLog->m_pLogY->GetMin();
	
	int iWidth  = x2 - x1 + 1;
	int iHeight = y2 - y1 + 1;
	double dScaleX = iWidth  / dMapSizeX;
	double dScaleY = iHeight / dMapSizeY;
	double dScale;
	
	if(dScaleX < dScaleY){
		// 幅律速なので y1 を再計算
		dScale = dScaleX;
		if(uFlag & ALIGN_HCENTER){
			y1 = y1 + (iHeight - (int)(dMapSizeY * dScale)) / 2;
		}else if(uFlag & ALIGN_BOTTOM){
			y1 = y1 + (iHeight - (int)(dMapSizeY * dScale));
		}
	}else{
		// 高さ律速なので x1 を再計算
		dScale = dScaleY;
		if(uFlag & ALIGN_HCENTER){
			x1 = x1 + (iWidth - (int)(dMapSizeX * dScale)) / 2;
		}else if(uFlag & ALIGN_BOTTOM){
			x1 = x1 + (iWidth - (int)(dMapSizeX * dScale));
		}
	}
	
	int	iMyTime = m_CurLog->GetTime();		// 自分のタイム
	
	// 遅い順に表示
	int iSearchStartIdx = pLap->m_iSearchStartIdx;
	
	for(i = (int)pLap->m_iAllGapInfo.size() - 1; i >= 0; --i){
		double dIndex = m_CurLog->GetIndex(iMyTime - (pLap->m_iAllGapInfo[i] >> 8), iSearchStartIdx);
		iSearchStartIdx = (int)dIndex;
		if(i == 0) pLap->m_iSearchStartIdx = iSearchStartIdx;
		
		// 座標取得
		x = x1 + (int)GetMapPos(m_CurLog->X(dIndex), X);
		y = y1 + (int)GetMapPos(m_CurLog->Y(dIndex), Y);
		
		DrawTextAlign(
			x, y, ALIGN_VCENTER | ALIGN_HCENTER,
			pLap->m_wstrName[pLap->m_iAllGapInfo[i] & 0xFF].c_str(), Font, ycFont, ycOutline
		);
	}
	
	SelectLogVsd;
}

/*** ラップタイム format ****************************************************/

std::string CVsdFilter::FormatTime(int iTime) {
	if (iTime == TIME_NONE) return "-'--.---";
	return std::format("{:d}'{:02d}.{:03d}", iTime / 60000, iTime / 1000 % 60, iTime % 1000);
}

std::wstring CVsdFilter::FormatTimeW(int iTime) {
	if (iTime == TIME_NONE) return L"-'--.---";
	return std::format(L"{:d}'{:02d}.{:03d}", iTime / 60000, iTime / 1000 % 60, iTime % 1000);
}

/*** ラップタイム情報計算 ***************************************************/

void CVsdFilter::CalcLapTime(void){
	SelectLogForLapTime;
	//if(!m_CurLog) return;
	
	// ラップインデックスを求める
	// VSD/GPS 両方のログがなければ，手動計測での m_LapLog[].fLogNum はフレーム# なので
	// m_LapLog[].fLogNum と精度をあわせるため，m_dLogNum はいったん float に落とす
	float fLogNum = m_LapLog->m_iLapSrc == LAPSRC_VIDEO ? GetFrameCnt() : (float)m_CurLog->m_dLogNum;
	
	// カレントポインタがおかしいときは，-1 にリセット
	if(
		m_LapLog->m_iLapIdx >= m_LapLog->m_iLapNum ||
		m_LapLog->m_iLapIdx >= 0 && m_LapLog->m_Lap[m_LapLog->m_iLapIdx].fLogNum > fLogNum
	) m_LapLog->m_iLapIdx = -1;
	
	for(; m_LapLog->m_Lap[m_LapLog->m_iLapIdx + 1].fLogNum <= fLogNum; ++m_LapLog->m_iLapIdx);
	
	// 時間表示
	m_LapLog->m_iCurTime = TIME_NONE;
	
	if(m_LapLog->m_iLapIdx >= 0 && m_LapLog->m_Lap[m_LapLog->m_iLapIdx + 1].iTime != 0){
		if(m_LapLog->m_iLapSrc == LAPSRC_VIDEO){
			// 手動計測モードのときは，フレーム数から計算
			m_LapLog->m_iCurTime = (int)((GetFrameCnt() - m_LapLog->m_Lap[m_LapLog->m_iLapIdx].fLogNum) * 1000.0 / GetFPS());
		}else{
			// 自動計測時は，タイム / ログ数 から計算
			m_LapLog->m_iCurTime = m_CurLog->GetTime() - m_CurLog->GetTime(m_LapLog->m_Lap[m_LapLog->m_iLapIdx].fLogNum);
		}
	}
	
	/*** ベストとの車間距離表示 - ***/
	m_LapLog->m_iDiffTime = TIME_NONE;
	
	if(m_CurLog && m_LapLog->m_iCurTime != TIME_NONE){
		
		if(m_LapLog->m_iBestLap == m_LapLog->m_iLapIdx){
			m_LapLog->m_iDiffTime = 0;
		}else{
			// ベストラップ開始の LogNum
			double dBestLapLogNumStart = LapNum2LogNum(m_CurLog, m_LapLog->m_iBestLap);
			
			// 現在ラップ開始の LogNum
			double dCurLapLogNumStart = LapNum2LogNum(m_CurLog, m_LapLog->m_iLapIdx);
			
			// この周の走行距離を求める
			double dDistanceCurLapStart = m_CurLog->Distance(dCurLapLogNumStart);
			double dDistance = m_CurLog->Distance() - dDistanceCurLapStart;
			
			// この周の 1周の走行距離から，現在の走行距離を補正する
			double dDistanceBestLapStart = m_CurLog->Distance(dBestLapLogNumStart);
			dDistance =
				dDistance
				* (m_CurLog->Distance(LapNum2LogNum(m_CurLog, m_LapLog->m_iBestLap + 1)) - dDistanceBestLapStart)
				/ (m_CurLog->Distance(LapNum2LogNum(m_CurLog, m_LapLog->m_iLapIdx  + 1)) - dDistanceCurLapStart);
			
			// 最速 Lap の，同一走行距離におけるタイム (=ログ番号,整数) を求める
			// m_LapLog->m_iBestLogNumRunning <= 最終的に求める結果 < m_LapLog->m_iBestLogNumRunning + 1  となる
			// m_LapLog->m_iBestLogNumRunning がおかしかったら，リセット
			if(
				m_LapLog->m_iBestLogNumRunning < dBestLapLogNumStart ||
				m_LapLog->m_iBestLogNumRunning >= m_CurLog->GetCnt() ||
				(m_CurLog->Distance(m_LapLog->m_iBestLogNumRunning) - dDistanceBestLapStart) > dDistance
			) m_LapLog->m_iBestLogNumRunning = (int)dBestLapLogNumStart;
			
			for(
				;
				(m_CurLog->Distance(m_LapLog->m_iBestLogNumRunning + 1) - dDistanceBestLapStart) <= dDistance &&
				m_LapLog->m_iBestLogNumRunning < m_CurLog->GetCnt();
				++m_LapLog->m_iBestLogNumRunning
			);
			
			// 最速 Lap の，1/15秒以下の値を求める = A / B
			double dBestLapLogNumRunning =
				(double)m_LapLog->m_iBestLogNumRunning +
				// A: 最速ラップは，後これだけ走らないと dDistance と同じではない
				(dDistance - (m_CurLog->Distance(m_LapLog->m_iBestLogNumRunning) - dDistanceBestLapStart)) /
				// B: 最速ラップは，1/15秒の間にこの距離を走った
				(m_CurLog->Distance(m_LapLog->m_iBestLogNumRunning + 1) - m_CurLog->Distance(m_LapLog->m_iBestLogNumRunning));
			
			m_LapLog->m_iDiffTime =
				(m_CurLog->GetTime() - m_CurLog->GetTime(dCurLapLogNumStart)) -
				(m_CurLog->GetTime(dBestLapLogNumRunning) - m_CurLog->GetTime(dBestLapLogNumStart));
		}
	}
}

/*** ラップタイム表示 *******************************************************/

void CVsdFilter::DrawLapTime(
	int x, int y, UINT uAlign, CVsdFont& Font,
	CPixel yc, CPixel ycBest, CPixel ycPlus, CPixel ycOutline
){
	WCHAR	wszBuf[SPRINTF_BUF];
	
	if(!DispLap() || !m_LapLog) return;
	
	SelectLogForLapTime;
	
	if(uAlign & ALIGN_VCENTER){
		m_iTextPosY = y - (Font.GetHeight() * 6 + Font.GetHeight() / 4) / 2;
	}else if(uAlign & ALIGN_BOTTOM){
		m_iTextPosY = y - (Font.GetHeight() * 6 + Font.GetHeight() / 4);
	}else{
		m_iTextPosY = y;
	}
	m_iTextPosX = x;
	uAlign &= ALIGN_LEFT | ALIGN_HCENTER | ALIGN_RIGHT;
	
	// 時間表示
	BOOL	bInLap = FALSE;
	
	if(m_LapLog->m_iCurTime != TIME_NONE){
		swprintf(
			wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"Time%2d'%02d.%03d",
			m_LapLog->m_iCurTime / 60000,
			m_LapLog->m_iCurTime / 1000 % 60,
			m_LapLog->m_iCurTime % 1000
		);
		DrawTextAlign(POS_DEFAULT, POS_DEFAULT, uAlign, wszBuf, Font, yc, ycOutline);
		
		if(m_LapLog->m_iDiffTime != TIME_NONE){
			/*** ベストとの車間距離表示 - ***/
			BOOL bSign = m_LapLog->m_iDiffTime <= 0;
			if(m_LapLog->m_iDiffTime < 0) m_LapLog->m_iDiffTime = -m_LapLog->m_iDiffTime;
			
			swprintf(
				wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"    %c%d'%02d.%03d",
				bSign ? '-' : '+',
				m_LapLog->m_iDiffTime / 60000,
				m_LapLog->m_iDiffTime / 1000 % 60,
				m_LapLog->m_iDiffTime % 1000
			);
			DrawTextAlign(POS_DEFAULT, POS_DEFAULT, uAlign, wszBuf, Font, bSign ? ycBest : ycPlus, ycOutline);
		}else{
			m_iTextPosY += Font.GetHeight();
		}
		
		bInLap = TRUE;
	}else{
		// まだ開始していない
		DrawTextAlign(POS_DEFAULT, POS_DEFAULT, uAlign, L"Time -'--.---", Font, yc, ycOutline);
		m_iTextPosY += Font.GetHeight();
	}
	
	if(m_LapLog->m_iBestTime >= 0){
		m_iTextPosY += Font.GetHeight() / 4;
		
		// Best 表示
		swprintf(
			wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"Best%2d'%02d.%03d",
			m_LapLog->m_iBestTime / 60000,
			m_LapLog->m_iBestTime / 1000 % 60,
			m_LapLog->m_iBestTime % 1000
		);
		DrawTextAlign(POS_DEFAULT, POS_DEFAULT, uAlign, wszBuf, Font, yc, ycOutline);
		
		// Lapタイム表示
		DrawLapTimeLog(
			m_iTextPosX, m_iTextPosY, uAlign,
			3, Font, yc, ycBest, ycOutline
		);
	}
	SelectLogVsd;
}

/*** ラップタイム履歴表示 ***************************************************/

void CVsdFilter::DrawLapTimeLog(
	int x, int y, UINT uAlign, int iNum, CVsdFont& Font,
	CPixel yc, CPixel ycBest, CPixel ycOutline
){
	int	i;
	WCHAR	wszBuf[SPRINTF_BUF];
	
	if(!DispLap() || !m_LapLog) return;
	
	SelectLogForLapTime;
	
	if(uAlign & ALIGN_VCENTER){
		m_iTextPosY = y - Font.GetHeight() * iNum / 2;
	}else if(uAlign & ALIGN_BOTTOM){
		m_iTextPosY = y - Font.GetHeight() * iNum;
	}else{
		m_iTextPosY = y;
	}
	m_iTextPosX = x;
	uAlign &= ALIGN_LEFT | ALIGN_HCENTER | ALIGN_RIGHT;
	
	// Lapタイム表示
	// 3つタイム表示する分の，最後の LapIdx を求める．
	// 通常は m_iLapIdx + 1 だが，m_LapLog[iLapIdxEnd].iTime == 0 の時は
	// 周回モードでは最後のラップを走り終えた
	// ジムカモードでは 1周走り終えたことを示しているので
	// LapIdx を -1 する
	int iLapIdxEnd = m_LapLog->m_iLapIdx + 1;
	if(m_LapLog->m_Lap[iLapIdxEnd].iTime == 0) --iLapIdxEnd;
	
	// iLapIdxEnd から有効なラップタイムが 2個見つかるまで遡る
	int iLapIdxStart = iLapIdxEnd - 1;
	for(i = 1; iLapIdxStart > 0; --iLapIdxStart){
		if(m_LapLog->m_Lap[iLapIdxStart].iTime){
			if(++i >= iNum) break;
		}
	}
	
	if(iLapIdxStart >= 0) for(; iLapIdxStart <= iLapIdxEnd; ++iLapIdxStart){
		if(m_LapLog->m_Lap[iLapIdxStart].iTime != 0){
			swprintf(
				wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%3d%3d'%02d.%03d",
				m_LapLog->m_Lap[iLapIdxStart].uLap,
				m_LapLog->m_Lap[iLapIdxStart].iTime / 60000,
				m_LapLog->m_Lap[iLapIdxStart].iTime / 1000 % 60,
				m_LapLog->m_Lap[iLapIdxStart].iTime % 1000
			);
			DrawTextAlign(
				POS_DEFAULT, POS_DEFAULT, uAlign, wszBuf, Font,
				m_LapLog->m_iBestTime == m_LapLog->m_Lap[iLapIdxStart].iTime ? ycBest : yc,
				ycOutline
			);
		}
	}
	SelectLogVsd;
}

/*** 全車ラップタイム表示 ***************************************************/

#define RACELAP_POS_W	2
#define RACELAP_CAR_W	10
#define RACELAP_CAR_L	(RACELAP_POS_W + 1)
#define RACELAP_LAP_R	(RACELAP_CAR_L + RACELAP_CAR_W)
#define RACELAP_TIME_L	(RACELAP_LAP_R + 1)
#define RACELAP_TIME_W	9
#define RACELAP_TIME_R	(RACELAP_TIME_L + RACELAP_TIME_W)
#define RACELAP_GAP_L	(RACELAP_TIME_R + 1)
#define RACELAP_GAP_W	7
#define RACELAP_GAP_R	(RACELAP_GAP_L + RACELAP_GAP_W)

void CVsdFilter::DrawRaceLapTime(
	int x, int y, UINT uAlign, int iNum, CVsdFont& Font,
	CPixel yc, CPixel ycOutline
){
	WCHAR	wszBuf[SPRINTF_BUF];
	
	// ラップチャートを未リードならリターン
	if(!m_LapLog || m_LapLog->m_iLapMode != LAPMODE_CHART) return;
	
	CLapLogAll *pLap = reinterpret_cast<CLapLogAll *>(m_LapLog.get());
	
	if(iNum == 0){
		iNum = (int)pLap->m_wstrName.size();
	}else if(iNum < 0){
		iNum = (int)pLap->m_wstrName.size() < -iNum ? (int)pLap->m_wstrName.size() : -iNum;
	}
	
	// x, y 補正
	if(uAlign & ALIGN_HCENTER){
		x -= Font.GetWidth() * RACELAP_GAP_R / 2;
	}else if(uAlign & ALIGN_RIGHT){
		x -= Font.GetWidth() * RACELAP_GAP_R + 1;
	}
	if(uAlign & ALIGN_VCENTER){
		y -= Font.GetHeight() * iNum / 2;
	}else if(uAlign & ALIGN_BOTTOM){
		y -= Font.GetHeight() * (iNum + 1) + 1;
	}
	
	// ヘッダ
	DrawTextAlign(
		x + RACELAP_POS_W * Font.GetWidth() - 1, y, ALIGN_TOP | ALIGN_RIGHT,
		L"P", Font, yc, ycOutline
	);
	DrawTextAlign(
		x + RACELAP_CAR_L * Font.GetWidth(), y, ALIGN_TOP | ALIGN_LEFT,
		L"Car", Font, yc, ycOutline
	);
	DrawTextAlign(
		x + RACELAP_LAP_R * Font.GetWidth() - 1, y, ALIGN_TOP | ALIGN_RIGHT,
		L"Lap", Font, yc, ycOutline
	);
	DrawTextAlign(
		x + RACELAP_TIME_L * Font.GetWidth(), y, ALIGN_TOP | ALIGN_LEFT,
		L"Time", Font, yc, ycOutline
	);
	DrawTextAlign(
		x + RACELAP_GAP_L * Font.GetWidth(), y, ALIGN_TOP | ALIGN_LEFT,
		L"Gap", Font, yc, ycOutline
	);
	
	y += Font.GetHeight();
	
	for(int i = 0; i < iNum && i < (int)pLap->m_iPositionInfo.size(); ++i){
		int iCar = pLap->m_iPositionInfo[i];
		if(iCar < 0) break;
		
		// pos
		swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%d", i + 1);
		DrawTextAlign(
			x + RACELAP_POS_W * Font.GetWidth() - 1, y, ALIGN_TOP | ALIGN_RIGHT,
			wszBuf, Font, yc, ycOutline
		);
		
		// name
		DrawTextAlign(
			x + RACELAP_CAR_L * Font.GetWidth(), y, ALIGN_TOP | ALIGN_LEFT,
			pLap->m_wstrName[iCar].c_str(), Font, yc, ycOutline
		);
		
		// Lap#
		if(pLap->m_iAllLapIdx[iCar] < (int)pLap->m_LapTable[iCar].size() - 1){
			swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%d", pLap->m_iAllLapIdx[iCar] + 1);
		}else{
			swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"F%d", pLap->m_iAllLapIdx[iCar]);
		}
		DrawTextAlign(
			x + RACELAP_LAP_R * Font.GetWidth() - 1, y, ALIGN_TOP | ALIGN_RIGHT,
			wszBuf, Font, yc, ycOutline
		);
		
		// Time
		DrawTextAlign(
			x + RACELAP_TIME_R * Font.GetWidth() - 1, y, ALIGN_TOP | ALIGN_RIGHT,
			FormatTimeW(pLap->GetLapTime(iCar, pLap->m_iAllLapIdx[iCar] + 1)).c_str(),
			Font, yc, ycOutline
		);
		
		int iLap = pLap->m_iAllLapIdx[iCar];
		
		if(i){
			if(iLap >= 0){
				int iGap = pLap->GetGap(iCar);
				swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%d.%03d",
					iGap / 1000, iGap % 1000
				);
			}
			DrawTextAlign(
				x + RACELAP_GAP_R * Font.GetWidth() - 1, y, ALIGN_TOP | ALIGN_RIGHT,
				iLap >= 0 ? wszBuf : L"-.---", Font, yc, ycOutline
			);
		}
		y += Font.GetHeight();
	}
}

/*** 同期情報描画 ***********************************************************/

WCHAR *CVsdFilter::DrawSyncInfoFormatTime(
	WCHAR	*pBuf, UINT uBufSize, INT64 &iBaseTime, int iTime
){
	struct tm	tmLocal;
	time_t	time = (iBaseTime + iTime) / 1000;
	localtime_s(&tmLocal, &time);
	
	wcsftime(pBuf, uBufSize, L"%H:%M:%S", &tmLocal);
	
	LPWSTR	p = wcschr(pBuf, '\0');
	swprintf(
		p, uBufSize - (p - pBuf), L".%02d",
		(UINT)((iBaseTime + iTime) % 1000) / 10
	);
	
	return pBuf;
}

void CVsdFilter::DrawSyncInfoSub(
	int x, int y, CVsdFont &Font,
	LPCWSTR	wszCaption,
	INT64	&iBaseTime,
	int		iCurTime,
	int		iStartTime,
	int		iEndTime
){
	WCHAR	szBuf[32];
	
	// キャプション
	DrawText(x, y, wszCaption, Font, color_white);
	
	// 日付
	struct tm	tmLocal;
	time_t time	= (time_t)(iBaseTime + iCurTime) / 1000;
	
	localtime_s(&tmLocal, &time);
	wcsftime(szBuf, sizeof(szBuf) / sizeof(WCHAR), L"%Y/%m/%d", &tmLocal);
	DrawText(POS_DEFAULT, POS_DEFAULT, szBuf, Font, color_white);
	
	// 時間 x 3
	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iBaseTime, iCurTime),
		Font, color_white
	);
	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iBaseTime, iStartTime),
		Font, color_white
	);
	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iBaseTime, iEndTime),
		Font, color_white
	);

	// ローカルタイムの 0:00:00 の time_t を得る
	tmLocal.tm_sec =
	tmLocal.tm_min =
	tmLocal.tm_hour = 0;

	INT64 iTmp = (INT64)mktime(&tmLocal) * 1000;

	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iTmp, iEndTime - iStartTime),
		Font, color_white
	);
}

void CVsdFilter::DrawSyncInfo(int x, int y, CVsdFont &Font, UINT uAlign){
	
	// フレーム表示
	
	#define SYNC_INFO_LINES	6
	
	if(uAlign & ALIGN_HCENTER){
		x -= Font.GetWidth() * 40 / 2;
	}else if(uAlign & ALIGN_RIGHT){
		x -= Font.GetWidth() * 40;
	}
	
	if(uAlign & ALIGN_VCENTER){
		y -= Font.GetHeight() * SYNC_INFO_LINES / 2;
	}else if(uAlign & ALIGN_BOTTOM){
		y -= Font.GetHeight() * SYNC_INFO_LINES;
	}
	
	m_iTextPosX = x;
	m_iTextPosY = y;
	
	m_iTextPosY += Font.GetHeight();
	DrawText(POS_DEFAULT, POS_DEFAULT, L"時刻", Font, color_white);
	m_iTextPosY += Font.GetHeight();
	DrawText(POS_DEFAULT, POS_DEFAULT, L"開始", Font, color_white);
	DrawText(POS_DEFAULT, POS_DEFAULT, L"終了", Font, color_white);
	DrawText(POS_DEFAULT, POS_DEFAULT, L"範囲", Font, color_white);

	x += Font.GetWidth() * 5;
	
	if(m_iVideoStartTime != -1){
		DrawSyncInfoSub(
			x, y, Font, L"ビデオ",
			m_iVideoStartTime,
			(int)(GetFrameCnt() * 1000 / GetFPS()),
			(int)(m_Param.m_iVideoStart * 1000 / GetFPS()),
			(int)(m_Param.m_iVideoEnd   * 1000 / GetFPS())
		);
		x += Font.GetWidth() * 12;
	}
	
	if(m_VsdLog){
		DrawSyncInfoSub(
			x, y, Font, L"車両ログ",
			m_VsdLog->m_iLogStartTime,
			m_VsdLog->GetTime(),
			(int)(m_Param.m_iVsdStart / SLIDER_TIME),
			(int)(m_Param.m_iVsdEnd   / SLIDER_TIME)
		);
		x += Font.GetWidth() * 12;
	}
	
	if(m_GpsLog){
		DrawSyncInfoSub(
			x, y, Font, L"GPSログ",
			m_GpsLog->m_iLogStartTime,
			m_GpsLog->GetTime(),
			(int)(m_Param.m_iGpsStart / SLIDER_TIME),
			(int)(m_Param.m_iGpsEnd   / SLIDER_TIME)
		);
		x += Font.GetWidth() * 12;
	}
}

/*** メーター等描画 *********************************************************/

BOOL CVsdFilter::DrawVSD(void) {

	// 解像度変更
	if (m_iWidth != GetWidth() || m_iHeight != GetHeight() || m_bSaving != IsSaving()) {
		m_iWidth = GetWidth();
		m_iHeight = GetHeight();
		m_bSaving = IsSaving();

		// Image 初期化
		Initialize(m_iWidth, m_iHeight);

		// JavaScript 再起動用に削除
		if (m_Script) DeleteScript();

		// フォントサイズ初期化
		m_pFont = std::make_unique<CVsdFont>(WIDEN(DEFAULT_FONT), 18, CVsdFont::ATTR_OUTLINE | CVsdFont::ATTR_NOANTIALIAS);
	}

	// ログ位置の計算
	if (m_VsdLog) {
		m_VsdLog->m_dLogNum = GetLogIndex(GetFrameCnt(), Vsd, m_VsdLog->m_iLogNum);
		m_VsdLog->m_iLogNum = (int)m_VsdLog->m_dLogNum;
	}
	if (m_GpsLog) {
		m_GpsLog->m_dLogNum = GetLogIndex(GetFrameCnt(), Gps, m_GpsLog->m_iLogNum);
		m_GpsLog->m_iLogNum = (int)m_GpsLog->m_dLogNum;
	}

	// ラップタイムの再生成
	if (DispLap() && m_bCalcLapTimeReq) {
		m_bCalcLapTimeReq = FALSE;

		if (m_LapLog && m_LapLog->m_iLapMode == LAPMODE_CHART) {
			// ラップチャートからラップ情報構築
			reinterpret_cast<CLapLogAll*>(m_LapLog.get())->MakeCamLapData(
				m_Param.m_iLapChartStart,
				m_Param.m_iLapChartEnd
			);
		}
		else if (m_LapLog == nullptr || m_LapLog->m_iLapMode != LAPMODE_MAGNET) {
			m_LapLog.reset();

			// GPS からラップタイム計算してみる
			if (m_GpsLog && m_Param.m_iStartWidth > 0) {
				m_LapLog = CreateLapTimeAuto();
			}

			// できなかったので手動で
			if (!m_LapLog) {
				m_LapLog = CreateLapTimeHand(
					m_GpsLog ? LAPSRC_GPS :
					LAPSRC_VIDEO
				);
			}
		}
	}

	// ラップタイム等再計算
	if (m_LapLog) {
		CalcLapTime();
		if (m_LapLog->m_iLapMode == LAPMODE_CHART) {
			reinterpret_cast<CLapLogAll*>(m_LapLog.get())->CalcLapInfo(GetFrameCnt(), GetFPS());
		}
	}

	// スクリプト実行
	DebugMsgD(":DrawVSD():Running script... %X\n", GetCurrentThreadId());
	if (!m_Script && !m_Param.m_wstrSkinFile.empty()) {
		Clear();
		m_Script = std::make_unique<CScript>(this);
		m_LogJs = std::make_unique<CVsdLogJs>(this);

		if (m_Script->RunFile(L"_system/InitSkin.js") == ERR_OK) {
			m_Script->RunFile(m_Param.m_wstrSkinFile.c_str());

			if (m_Script->m_uError == ERR_OK) {
				m_Script->Call<void>("Initialize");
			}

			m_iClipX1 = m_iClipY1 = 0;
			m_iClipX2 = GetWidth() - 1;
			m_iClipY2 = GetHeight() - 1;
		}

		if (m_Script->m_uError) {
			DispErrorMessage(m_Script->GetErrorMessage());
		}
	}

	if (m_Script && !m_Script->m_uError) {
		Clear();
		m_Script->Call<void>("Draw");
		Overlay(*this);
		if (m_Script->m_uError) DispErrorMessage(m_Script->GetErrorMessage());
	}
	else {
		DrawText(0, 0, L"Skin not loaded.", *m_pFont, color_white);
	}

	return TRUE;
}
