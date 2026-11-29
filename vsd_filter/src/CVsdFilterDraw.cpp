/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdFilter.cpp - CVsdFilter class implementation
	
*****************************************************************************/

#include "StdAfx.h"
#include "CVsdFilter.h"
#include "CBlImage.h"

/*** macros *****************************************************************/

#define SPRINTF_BUF		128

#define ToInt(d)		((int)((d) + 0.5))

#define DEFAULT_FONT	"ＭＳ ゴシック"

#define ClipX(x1, x2)	(x1 = x1 < m_iClipX1 ? m_iClipX1 : x1, x2 = x2 > m_iClipX2 ? m_iClipX2 : x2)
#define ClipY(y1, y2)	(y1 = y1 < m_iClipY1 ? m_iClipY1 : y1, y2 = y2 > m_iClipY2 ? m_iClipY2 : y2)
#define Clip(x1, y1, x2, y2) (ClipX(x1, x2), ClipY(y1, y2))

/*** put pixel 系 ***********************************************************/

inline void CVsdFilter::PutPixel(int x, int y, uint32_t color, UINT uFlag){
	
	if(!(m_iClipY1 <= y && y <= m_iClipY2)) return;
	
	if(uFlag & IMG_FILL){
		// ポリゴン描画
		if(x > m_Polygon[y].iRight){
			m_Polygon[y].iRight = x;
		}
		if(x < m_Polygon[y].iLeft){
			m_Polygon[y].iLeft  = x;
		}
		
		if(m_iPolygonMinY > y) m_iPolygonMinY = y;
		if(m_iPolygonMaxY < y) m_iPolygonMaxY = y;
	}else if(m_iClipX1 <= x && x <= m_iClipX2){
		CPixel yc(color);
		if(yc.alfa < 255) PutPixelC(x, y, color);
	}
}

/*** DrawLine ***************************************************************/

void CVsdFilter::DrawLine1(int x1, int y1, int x2, int y2, uint32_t color, UINT uPattern){
	Bl_DrawLine(x1, y1, x2, y2, color, 1.0, uPattern);
}

void CVsdFilter::DrawLine(int x1, int y1, int x2, int y2, uint32_t yc, int width, UINT uPattern){
	Bl_DrawLine(x1, y1, x2, y2, yc, (double)width, uPattern);
}

/*** DrawRect ***************************************************************/

void CVsdFilter::DrawRect(
	int x1, int y1, int x2, int y2,
	uint32_t yc, UINT uFlag
){
	Bl_DrawRect(x1, y1, x2, y2, yc, uFlag);
}

/*** DrawCircle *************************************************************/

void CVsdFilter::DrawCircle(
	int x, int y, int r,
	uint32_t yc,
	UINT uFlag
){
	Bl_DrawCircle(x, y, r, yc, uFlag);
}

// http://fussy.web.fc2.com/algo/algo2-2.htm
// の，a = r / A, b = r / B と置いて両辺に (A * B / r)^2 をかける
void CVsdFilter::DrawCircle(int x, int y, int a, int b, uint32_t yc, UINT uFlag){
	Bl_DrawCircle(x, y, a, b, yc, uFlag);
}

void CVsdFilter::DrawArc(
	int x, int y,
	int a, int b,
	double dStart, double dEnd,
	uint32_t yc, UINT uFlag
){
	Bl_DrawArc(x, y, a, b, dStart, dEnd, yc, uFlag);
}

void CVsdFilter::DrawArc(
	int x, int y,
	int a, int b,
	int c, int d,
	double dStart, double dEnd,
	uint32_t yc
){
	Bl_DrawArc(x, y, a, b, c, d, dStart, dEnd, yc);
}

/*** DrawFont ***************************************************************/
// DrawFont* の Y Clip, x1 > ClipX2 は DrawText* でやっているので省く
// x2 < ClipX1 だけチェックすれば良い

int CVsdFilter::DrawFont0(int x, int y, WCHAR c, CVsdFont& Font, uint32_t yc){
	
	// 文字幅を得る
	CFontGlyph &FontGlyph = Font.FontGlyph(c);
	
	int iCellIncX = Font.IsFixed() ? Font.GetWidth() : FontGlyph.iCellIncX;
	int iOrgX = (iCellIncX - FontGlyph.iW) / 2;
	
	if(iOrgX + FontGlyph.iW <= m_iClipX1){
		// nop
	}else if(!Font.IsNoAntialias()){
		int iBmpW = (FontGlyph.iW + 3) & ~3;
		
		#ifdef _OPENMP_AVS
			#pragma omp parallel for
		#endif
		for(int j = 0; j < FontGlyph.iH; ++j) for(int i = 0; i < FontGlyph.iW; ++i){
			int iDensity = FontGlyph.buf[iBmpW * j + i];	// 0～64
			
			if(iDensity){
				if(iDensity == 64){
					PutPixel(x + iOrgX + i, y + FontGlyph.iOrgY + j, yc, 0);
				}else{
					PutPixel(
						x + iOrgX + i, y + FontGlyph.iOrgY + j,
						(yc & 0x00FFFFFF) | (0xFF - (((( 0xFF - (yc >> 24)) * iDensity) / 64) << 24)),
						0
					);
				}
			}
		}
	}else{
		int iBmpW = ((FontGlyph.iW + 31) & ~31) / 8;
		
		#ifdef _OPENMP_AVS
			#pragma omp parallel
		#endif
		{
			UINT uBitmap;
			#ifdef _OPENMP_AVS
				#pragma omp for
			#endif
			for(int j = 0; j < FontGlyph.iH; ++j) for(int i = 0; i < FontGlyph.iW; ++i){
				if((i & 0x7) == 0) uBitmap = FontGlyph.buf[iBmpW * j + (i >> 3)];
				
				if(uBitmap & 0x80){
					PutPixel(x + iOrgX + i, y + FontGlyph.iOrgY + j, yc, 0);
				}
				uBitmap <<= 1;
			}
		}
	}
	
	return iCellIncX;
}

int CVsdFilter::DrawFont(int x, int y, WCHAR c, CVsdFont& Font, uint32_t yc, uint32_t ycOutline){
	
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

void CVsdFilter::DrawText(int x, int y, LPCWSTR wszMsg, CVsdFont& Font, uint32_t yc, uint32_t ycOutline){
	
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

void CVsdFilter::DrawTextAlign(int x, int y, UINT uAlign, LPCWSTR wszMsg, CVsdFont& Font, uint32_t yc, uint32_t ycOutline){
	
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

/*** まともなポリゴン描画 ***************************************************/

enum {
	EDGE_DEL_END	= 1,	// ライン終端点を削除
	EDGE_H			= 2,	// 水平ライン
	EDGE_H_DEL_END	= 3,	// 水平ライン & ライン終点を削除
};

#define GetCoordinateI(n) ToInt((pixs[n] + 0.5))
#define GetCoordinateD(n) (pixs[n])

/*
	PolyFill : 多角形描画(アクティブ・非アクティブの判断をフラグで行う)
	
	DrawingArea_IF& draw : 描画領域
	GPixelOp& pset : 点描画に使う関数オブジェクト
	VecEdge& EdgeList : 生成した辺リスト
*/
void CVsdFilter::DrawPolygon(const std::vector<double>& pixs, uint32_t yc, UINT uFlag){
	Bl_DrawPolygon(pixs, yc, uFlag);
}

// 高速モード，凸図形のみ
void CVsdFilter::DrawPolygon(UINT uEdgeCnt, Edge *EdgeList, uint32_t yc){
}

// 凹んでいても塗れるモード
void CVsdFilter::DrawPolygon(UINT uEdgeCnt, Edge *EdgeList, int iMinY, int iMaxY, uint32_t yc){
}

/*** PutImage の座標，width 等補正関数 **************************************/

void CVsdFilter::PutImage(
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
	
	// Raw イメージ座標
	int ix_st, ix_ed, iy_st, iy_ed;
	
	// RawImgX の補正
	if(img.m_iOffsX < iImgX){
		// RawImg の途中から始めることになる
		ix_st = iImgX - img.m_iOffsX;
	}else{
		// RawImg の先頭から始まる，ただし表示は右にずれることになる
		ix_st = 0;
		x     += img.m_iOffsX - iImgX;
		iImgW -= img.m_iOffsX - iImgX;
	}
	
	// スクリーン座標が左にはみ出していたら，補正
	if(x < 0){
		ix_st -= x;
		iImgW += x;
		x = 0;
	}
	
	// RawImgW をはみ出していたら，iImgW を補正
	if(img.m_iRawWidth < ix_st + iImgW) iImgW = img.m_iRawWidth - ix_st;
	
	// スクリーン右をはみ出していたら，iImgW を補正
	if(GetWidth() < x + iImgW) iImgW = GetWidth() - x;
	ix_ed = ix_st + iImgW;
	
	// RawImgY の補正
	if(img.m_iOffsY < iImgY){
		// RawImg の途中から始めることになる
		iy_st = iImgY - img.m_iOffsY;
	}else{
		// RawImg の先頭から始まる，ただし表示は下にずれることになる
		iy_st = 0;
		y     += img.m_iOffsY - iImgY;
		iImgH -= img.m_iOffsY - iImgY;
	}
	
	// スクリーン座標が上にはみ出していたら，補正
	if(y < 0){
		iy_st -= y;
		iImgH += y;
		y = 0;
	}
	
	// RawImgH をはみ出していたら，iImgH を補正
	if(img.m_iRawHeight < iy_st + iImgH) iImgH = img.m_iRawHeight - iy_st;
	
	// スクリーン下をはみ出していたら，iImgH を補正
	if(GetHeight() < y + iImgH) iImgH = GetHeight() - y;
	iy_ed = iy_st + iImgH;
	
	PutImage0C(x, y, img, ix_st, iy_st, ix_ed, iy_ed);
}

/*** パラメータ調整用スピードグラフ *****************************************/

#define GRAPH_SCALE	(1.0 / SLIDER_TIME * 2)	// 1dot あたりの log 時間
#define GRAPH_STEP	1						// x をこれ dot ずつのステップで描く

void CVsdFilter::DrawGraphSingle(
	int x1, int y1, int x2, int y2,
	const std::string& u8strKey,
	LPCWSTR wszFormat,
	CVsdFont& Font,
	uint32_t uColor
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
		wszFormat, Font, uColor, *pLog, *pData
	);
}

void CVsdFilter::DrawGraphSub(
	int x1, int y1, int x2, int y2,
	LPCWSTR wszFormat,
	CVsdFont& Font,
	uint32_t uColor,
	CVsdLog& Log,
	CLog	&Data
){
	int	iWidth  = x2 - x1 + 1;
	int	iHeight = y2 - y1 + 1;
	
	double	dPrevY = std::numeric_limits<double>::quiet_NaN();
	double	dVal;
	WCHAR	wszBuf[SPRINTF_BUF];
	
	int		iTime0 = Log.GetTime() - (int)((iWidth / 2) * GRAPH_SCALE);
	int		iIndex = -1;
	double	dIndex;
	
	// 0 ラインを描く
	if(Data.GetMax() >= 0 && Data.GetMin() <= 0){
		double dPosY = y2 - (-Data.GetMin() * iHeight / (Data.GetMax() - Data.GetMin()));
		Bl_DrawLine(
			x1, dPosY, x2, dPosY,
			(uColor & 0x00FFFFFF) | ((0xFF - ((0xFF - (uColor >> 24)) / 4)) << 24), 1
		);
	}
	
	for(int x = 0; x < iWidth; x += GRAPH_STEP){
		dIndex = Log.GetIndex(iTime0 + (int)(x * GRAPH_SCALE), iIndex);
		iIndex = (int)dIndex;
		
		dVal = Data.Get(dIndex);
		
		double dPosY = y2 - ((dVal - Data.GetMin()) * iHeight / (Data.GetMax() - Data.GetMin()));
		if(!std::isnan(dPrevY))
			Bl_DrawLine(x1 + x - GRAPH_STEP, dPrevY, x1 + x, dPosY, uColor, 1);
		
		dPrevY = dPosY;
		
		if(x == iWidth / 2){
			int x = x1 + iWidth / 2;
			Bl_DrawLine(
				x, dPosY,
				x + 10, dPosY - 10,
				uColor, 1
			);
			
			swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), wszFormat, dVal);
			DrawText(
				x + 10,
				dPosY - 10 - Font.GetHeight(),
				wszBuf, Font, uColor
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
			L"%.0f km/h", Font, Bl_color_orange,
			*m_CurLog,
			*pLog
		);
	}
	
	if(m_GpsLog && (pLog = m_GpsLog->m_pLogSpeed)){
		DrawGraphSub(
			x1, y1, x2, y2,
			L"%.0f km/h", Font, Bl_color_cyan,
			*m_GpsLog,
			*pLog
		);
	}
}

/*** G スネーク描画 *********************************************************/

void CVsdFilter::DrawGSnake(
	double x, double y, double r, double dIndicatorR, double width,
	uint32_t uColorBall, uint32_t uColorLine,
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
					iGx = (int)(((i != 1) ? m_CurLog->Gx(m_CurLog->m_iLogNum + i) : m_CurLog->Gx()) * r);
					iGy = (int)(((i != 1) ? m_CurLog->Gy(m_CurLog->m_iLogNum + i) : m_CurLog->Gy()) * r);
					
					iGx = (int)(iGx);
					
					if(iGxPrev != INVALID_INT) Bl_DrawLine(
						x + iGx, y - iGy, x + iGxPrev, y - iGyPrev,
						uColorLine, width
					);
					
					iGxPrev = iGx;
					iGyPrev = iGy;
				}
			}
		}else{
			iGx = (int)(m_CurLog->Gx() * r);
			iGy = (int)(m_CurLog->Gy() * r);
		}
	}else{
		iGx = iGy = 0;
	}
	
	// G インジケータ
	Bl_DrawCircle(
		x + iGx, y - iGy, dIndicatorR,
		uColorBall, CVsdFilter::IMG_FILL
	);
}

/*** 走行軌跡表示 ***********************************************************/

void CVsdFilter::DrawMap(
	double x1, double y1, double x2, double y2,
	UINT uFlag,
	double dLineWidth,
	double dIndicatorR,
	uint32_t uColorIndicator,
	uint32_t uColorG0,
	uint32_t uColorGPlus,
	uint32_t uColorGMinus,
	int	iLength
){
	double dGx, dGy;
	int	iGx, iGy;
	int i;
	
	SelectLogGPS;
	
	if(iLength == INVALID_INT) iLength = LineTrace();
	
	if(!iLength || !m_CurLog || !m_CurLog->m_pLogX) return;
	
	if(dLineWidth  < 1) dLineWidth  = 1;
	if(dIndicatorR < 1) dIndicatorR = 1;
	
	double dMapSizeX = m_CurLog->m_pLogX->GetMax() - m_CurLog->m_pLogX->GetMin();
	double dMapOffsX = m_CurLog->m_pLogX->GetMin();
	double dMapSizeY = m_CurLog->m_pLogY->GetMax() - m_CurLog->m_pLogY->GetMin();
	double dMapOffsY = m_CurLog->m_pLogY->GetMin();
	
	double dWidth  = x2 - x1 + 1;
	double dHeight = y2 - y1 + 1;
	double dScaleX = dWidth  / dMapSizeX;
	double dScaleY = dHeight / dMapSizeY;
	double dScale;
	
	if(dScaleX < dScaleY){
		// 幅律速なので y1 を再計算
		dScale = dScaleX;
		if(uFlag & ALIGN_HCENTER){
			y1 = y1 + (dHeight - (int)(dMapSizeY * dScale)) / 2;
		}else if(uFlag & ALIGN_BOTTOM){
			y1 = y1 + (dHeight - (int)(dMapSizeY * dScale));
		}
	}else{
		// 高さ律速なので x1 を再計算
		dScale = dScaleY;
		if(uFlag & ALIGN_HCENTER){
			x1 = x1 + (dWidth - (int)(dMapSizeX * dScale)) / 2;
		}else if(uFlag & ALIGN_BOTTOM){
			x1 = x1 + (dWidth - (int)(dMapSizeX * dScale));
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
		iGx = (int)(x1 + GetMapPos(m_CurLog->X(i), X));
		iGy = (int)(y1 + GetMapPos(m_CurLog->Y(i), Y));
		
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
				
				uint32_t uColorG = dG >= 0 ? uColorGPlus : uColorGMinus;
				uint32_t uColorGmixed = (
					(((((uColorG0 >> 16) & 0xFF) * (256 - iAlfa) + ((uColorG >> 16) & 0xFF) * iAlfa) << 8) & 0xFF0000) |
					(((((uColorG0 >>  8) & 0xFF) * (256 - iAlfa) + ((uColorG >>  8) & 0xFF) * iAlfa)     ) & 0x00FF00) |
					(((((uColorG0      ) & 0xFF) * (256 - iAlfa) + ((uColorG      ) & 0xFF) * iAlfa) >> 8) & 0x0000FF)
				);
				
				// Line を引く
				Bl_DrawLine(
					iGx,     iGy,
					iGxPrev, iGyPrev,
					uColorGmixed,
					dLineWidth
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
	
	Bl_DrawCircle(
		dGx, dGy, dIndicatorR,
		uColorIndicator, IMG_FILL
	);
	
	// スタートライン表示
	if((uFlag & DRAW_MAP_START) && m_LapLog && m_LapLog->m_iLapMode == LAPMODE_GPS){
		double dAngle = m_Param.m_iMapAngle * (-ToRAD / 10);
		
		double xs1 = x1 + ( cos(dAngle) * m_dStartLineX1 + sin(dAngle) * m_dStartLineY1 - dMapOffsX) * dScale;
		double ys1 = y1 + (-sin(dAngle) * m_dStartLineX1 + cos(dAngle) * m_dStartLineY1 - dMapOffsY) * dScale;
		double xs2 = x1 + ( cos(dAngle) * m_dStartLineX2 + sin(dAngle) * m_dStartLineY2 - dMapOffsX) * dScale;
		double ys2 = y1 + (-sin(dAngle) * m_dStartLineX2 + cos(dAngle) * m_dStartLineY2 - dMapOffsY) * dScale;
		
		Bl_DrawLine(xs1, ys1, xs2, ys2, 1, Bl_color_blue);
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
	uint32_t yc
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
	int iLineWidth, uint32_t yc,
	CVsdFont& Font, uint32_t ycFont, uint32_t ycOutline
){
	int	x, y;
	int i;
	CLapLogAll *pLap = reinterpret_cast<CLapLogAll *>(m_LapLog.get());
	
	// ラップチャートを未リードならリターン
	if(!m_LapLog || m_LapLog->m_iLapMode != LAPMODE_CHART) return;
	
	SelectLogGPS;
	
	if(!m_CurLog || !m_CurLog->m_pLogX) return;
	
//	DrawMap(
//		x1, y1, x2, y2, uFlag, iLineWidth, 0,
//		Bl_color_transparent, yc, yc, yc
//	);
	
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

/*** 針描画 *****************************************************************/

void CVsdFilter::DrawNeedle(
	double x, double y, double r1, double r2,
	double dStart, double dEnd, double dVal,
	uint32_t uColor,
	double dWidth
){
	dStart = std::fmod(dStart, 360);
	dEnd   = std::fmod(dEnd,   360);
	double dAngle = (dStart + ((dStart > dEnd ? 360 : 0) + (dEnd - dStart)) * dVal) * ToRAD;
	
	Bl_DrawLine(
		(cos(dAngle) * r1) + x,
		(sin(dAngle) * r1) + y,
		(cos(dAngle) * r2) + x,
		(sin(dAngle) * r2) + y,
		uColor, dWidth
	);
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
	uint32_t yc, uint32_t ycBest, uint32_t ycPlus, uint32_t ycOutline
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
	uint32_t yc, uint32_t ycBest, uint32_t ycOutline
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
	uint32_t yc, uint32_t ycOutline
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

/*** 丸型メーターパネル目盛り ***********************************************/

void CVsdFilter::DrawRoundMeterScaleSub(
	double dCx, double dCy, double dR,
	double dLineLen1, double dLineWidth1, uint32_t uColorLine1, int iLine1Cnt,
	double dLineLen2, double dLineWidth2, uint32_t uColorLine2, int iLine2Cnt,
	double dMinDeg, double dMaxDeg,
	int iMinVal, int iMaxVal,
	double dRNum, uint32_t uColorNum, CVsdFont& Font
){
	int	i;
	double	dValRange = iMaxVal - iMinVal;
	WCHAR	wszBuf[SPRINTF_BUF];
	
	double dDegRange	= std::fmod(dMaxDeg + 360 - dMinDeg, 360);
	if(dDegRange == 0) dDegRange = 360;
	
	/*** メーターパネル ***/
	
	// iStep は切り上げ
	int	iStep = (int)std::ceil(dValRange / iLine1Cnt);
	
	if(iStep == 0){
		iStep = 1;
	}else if(dValRange >= 1000){
		// 1000以上では，100単位に切り上げ
		iStep = (iStep + 90) / 100 * 100;
	}else if(dValRange >= 50){
		// 50以上では，10単位に切り上げ
		iStep = (iStep + 9) / 10 * 10;
	}
	
	if(iLine2Cnt < 1) iLine2Cnt = 1;
	double dZeroDeg = -iMinVal * dDegRange / dValRange + dMinDeg;
	
	for(
		i =  iMinVal * iLine2Cnt / iStep;
		i <= iMaxVal * iLine2Cnt / iStep;
		++i
	){
		double dAngle = (dDegRange * i * iStep / (double)iLine2Cnt / dValRange + dZeroDeg) * ToRAD;
		
		// メーターパネル目盛り
		if(i % iLine2Cnt == 0){
			Bl_DrawLine(
				(cos(dAngle) * dR) + dCx,
				(sin(dAngle) * dR) + dCy,
				(cos(dAngle) * (dR - dLineLen1)) + dCx,
				(sin(dAngle) * (dR - dLineLen1)) + dCy,
				uColorLine1,
				dLineWidth1
			);
			
			// メーターパネル目盛り数値
			if(dDegRange != 360 || i != iMaxVal * iLine2Cnt / iStep){
				swprintf(wszBuf, sizeof(wszBuf) / sizeof(*wszBuf), L"%i", iStep * i / iLine2Cnt);
				DrawTextAlign(
					(cos(dAngle) * dRNum) + dCx,
					(sin(dAngle) * dRNum) + dCy,
					ALIGN_HCENTER | ALIGN_VCENTER,
					wszBuf, Font, uColorNum
				);
			}
		}else{
			// 小目盛り
			Bl_DrawLine(
				(cos(dAngle) * dR) + dCx,
				(sin(dAngle) * dR) + dCy,
				(cos(dAngle) * (dR - dLineLen2)) + dCx,
				(sin(dAngle) * (dR - dLineLen2)) + dCy,
				uColorLine2,
				dLineWidth2
			);
		}
	}
}

/*** リニアメーターパネル目盛り *********************************************/

void CVsdFilter::DrawLinearMeterScaleSub(
	UINT uFlag,
	int iX, int iY, int iWidth,
	int iLineLen1, int iLineWidth1, uint32_t ycLine1, int iLine1Cnt,
	int iLineLen2, int iLineWidth2, uint32_t ycLine2, int iLine2Cnt,
	int iMinVal, int iMaxVal,
	int iNumPos, uint32_t ycNum, CVsdFont& Font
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
	DrawText(x, y, wszCaption, Font, Bl_color_white);
	
	// 日付
	struct tm	tmLocal;
	time_t time	= (time_t)(iBaseTime + iCurTime) / 1000;
	
	localtime_s(&tmLocal, &time);
	wcsftime(szBuf, sizeof(szBuf) / sizeof(WCHAR), L"%Y/%m/%d", &tmLocal);
	DrawText(POS_DEFAULT, POS_DEFAULT, szBuf, Font, Bl_color_white);
	
	// 時間 x 3
	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iBaseTime, iCurTime),
		Font, Bl_color_white
	);
	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iBaseTime, iStartTime),
		Font, Bl_color_white
	);
	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iBaseTime, iEndTime),
		Font, Bl_color_white
	);

	// ローカルタイムの 0:00:00 の time_t を得る
	tmLocal.tm_sec =
	tmLocal.tm_min =
	tmLocal.tm_hour = 0;

	INT64 iTmp = (INT64)mktime(&tmLocal) * 1000;

	DrawText(
		POS_DEFAULT, POS_DEFAULT,
		DrawSyncInfoFormatTime(szBuf, sizeof(szBuf), iTmp, iEndTime - iStartTime),
		Font, Bl_color_white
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
	DrawText(POS_DEFAULT, POS_DEFAULT, L"時刻", Font, Bl_color_white);
	m_iTextPosY += Font.GetHeight();
	DrawText(POS_DEFAULT, POS_DEFAULT, L"開始", Font, Bl_color_white);
	DrawText(POS_DEFAULT, POS_DEFAULT, L"終了", Font, Bl_color_white);
	DrawText(POS_DEFAULT, POS_DEFAULT, L"範囲", Font, Bl_color_white);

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

		// ポリゴン用バッファリサイズ
		m_Polygon = std::make_unique<PolygonData_t[]>(m_iHeight);
		
		// JavaScript 再起動用に削除
		if (m_Script) DeleteScript();

		// フォントサイズ初期化
		m_pFont = std::make_unique<CVsdFont>(WIDEN(DEFAULT_FONT), 18, CVsdFont::ATTR_OUTLINE | CVsdFont::ATTR_NOANTIALIAS);

		// Blend2d 初期化
		BlInitialize(m_iWidth, m_iHeight);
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
		BlBegin();
		BlClear();
		m_Script->Call<void>("Draw");
		if (m_Script->m_uError) DispErrorMessage(m_Script->GetErrorMessage());
		BlEnd();
		BlOverlay();
	}
	else {
		DrawText(0, 0, L"Skin not loaded.", *m_pFont, Bl_color_white);
	}

	return TRUE;
}
