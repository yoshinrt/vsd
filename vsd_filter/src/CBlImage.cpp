/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CBlImage.cpp - Image file operation
	
*****************************************************************************/

#include "StdAfx.h"
#include "CBlImage.h"

//////////////////////////////////////////////////////////////////////////////
// コンストラクタ・デストラクタ


//////////////////////////////////////////////////////////////////////////////
// イメージバッファ確保

void CBlImage::BlInitialize(int x, int y){
	m_Image		= std::make_unique<BLImage>(x, y, BL_FORMAT_PRGB32);
	m_Context	= std::make_unique<BLContext>(*m_Image);
	m_Context->set_stroke_caps(BL_STROKE_CAP_BUTT);
	
	m_iWidth		= x;
	m_iHeight		= y;
	m_iDirtyCols	= (x + DIRTY_TILE_SIZE - 1) / DIRTY_TILE_SIZE;
	m_iDirtyRows	= (y + DIRTY_TILE_SIZE - 1) / DIRTY_TILE_SIZE;
	m_DirtyTiles.assign(m_iDirtyCols * m_iDirtyRows, 0);
}

void CBlImage::BlMarkDirty(double x1, double y1, double x2, double y2, double padding){
	if(m_DirtyTiles.empty()) return;
	
	if(x1 > x2) std::swap(x1, x2);
	if(y1 > y2) std::swap(y1, y2);
	
	int ix1 = static_cast<int>(std::floor(x1 - padding));
	int iy1 = static_cast<int>(std::floor(y1 - padding));
	int ix2 = static_cast<int>(std::ceil(x2 + padding));
	int iy2 = static_cast<int>(std::ceil(y2 + padding));
	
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
		for(int tx = tx1; tx <= tx2; ++tx){
			pRow[tx] = 1;
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
// 点

void CBlImage::Bl_PutPixel(double x, double y, UINT uColor){
	m_Context->fill_rect(x, y, 1, 1, BLRgba32(uColor ^ 0xFF000000));
	BlMarkDirty(x, y, x, y);
}

//////////////////////////////////////////////////////////////////////////////
// 直線

void CBlImage::Bl_DrawLine(double x1, double y1, double x2, double y2, UINT uColor, double width, UINT uPattern){
	m_Context->set_stroke_width(width);
	m_Context->stroke_line(x1, y1, x2, y2, BLRgba32(uColor ^ 0xFF000000));
	
	BlMarkDirty(x1, y1, x2, y2, width);
}

//////////////////////////////////////////////////////////////////////////////
// DrawRect

void CBlImage::Bl_DrawRect(
	double x1, double y1, double x2, double y2,
	uint32_t uColor, UINT uFlag
){
	if(x1 > x2) std::swap(x1, x2);
	if(y1 > y2) std::swap(y1, y2);
	
	double w = x2 - x1 + 1;
	double h = y2 - y1 + 1;
	
	if(uFlag & IMG_FILL){
		m_Context->fill_rect(x1, y1, w, h, BLRgba32(uColor ^ 0xFF000000));
	}else{
		m_Context->set_stroke_width(1);
		m_Context->stroke_rect(x1, y1, w, h, BLRgba32(uColor ^ 0xFF000000));
	}
	
	BlMarkDirty(x1, y1, x2, y2);
}

//////////////////////////////////////////////////////////////////////////////
// DrawCircle

void CBlImage::Bl_DrawCircle(
	double x, double y, double r,
	uint32_t uColor,
	UINT uFlag
){
	if(uFlag & IMG_FILL){
		m_Context->fill_circle(x, y, r, BLRgba32(uColor ^ 0xFF000000));
	}else{
		m_Context->set_stroke_width(1);
		m_Context->stroke_circle(x, y, r, BLRgba32(uColor ^ 0xFF000000));
	}
	
	BlMarkDirty(x - r, y - r, x + r,  y + r, 1);
}

void CBlImage::Bl_DrawCircle(
	double x, double y,
	double a, double b,
	uint32_t uColor, UINT uFlag
){
	if(uFlag & IMG_FILL){
		m_Context->fill_ellipse(x, y, a, b, BLRgba32(uColor ^ 0xFF000000));
	}else{
		m_Context->set_stroke_width(1);
		m_Context->stroke_ellipse(x, y, a, b, BLRgba32(uColor ^ 0xFF000000));
	}
	
	BlMarkDirty(x - a, y - b, x + a,  y + b, 1);
}

void CBlImage::Bl_DrawArc(
	double x, double y,
	double a, double b,
	double dStart, double dEnd,
	uint32_t uColor, UINT uFlag
){
	if(!m_Context || a <= 0.0 || b <= 0.0) return;
	
	dStart *= ToRAD;
	dEnd   *= ToRAD;
	
	// BLArc の第 6 引数は「終了角度」ではなく「掃引角（開始からの変化量: end - start）」
	const double dSweep = dEnd - dStart;
	const BLArc arc(x, y, a, b, dStart, dSweep);
	const BLRgba32 color(uColor ^ 0xFF000000);

	if(uFlag & IMG_FILL){
		// 扇形（中心 (x, y) を結んで塗りつぶす場合）
		BLPath path;
		path.move_to(x, y);
		path.add_arc(arc);
		path.close();
		m_Context->fill_path(path, color);
	}else{
		m_Context->set_stroke_width(1);
		m_Context->stroke_arc(arc, color);
	
	}
	
	BlMarkDirty(x - a, y - b, x + a,  y + b, 1);
}

void CBlImage::Bl_DrawArc(
	int x, int y,
	int a, int b,
	int c, int d,
	double dStart, double dEnd,
	uint32_t uColor
){
	if(!m_Context || a <= 0 || b <= 0){
		return;
	}

	auto normDeg = [](double deg) {
		double m = std::fmod(deg, 360.0);
		if(m < 0.0) m += 360.0;
		return m;
	};

	const double sDeg = normDeg(dStart);
	const double eDeg = normDeg(dEnd);

	double sweepDeg = eDeg - sDeg;
	if(sweepDeg <= 0.0){
		sweepDeg += 360.0;
	}

	const double startRad = sDeg * ToRAD;
	const double sweepRad = sweepDeg * ToRAD;

	const double cx = static_cast<double>(x);
	const double cy = static_cast<double>(y);
	const double rxOut = static_cast<double>(a) + 0.5;
	const double ryOut = static_cast<double>(b) + 0.5;

	const int innerA = (c < 0) ? 0 : c;
	const int innerB = (d < 0) ? 0 : d;
	const bool hasHole = (innerA > 0 && innerB > 0 && (innerA < a || innerB < b));

	BLPath path;
	if(hasHole){
		const double rxIn = static_cast<double>(innerA) + 0.5;
		const double ryIn = static_cast<double>(innerB) + 0.5;

		// 外周弧（開始 -> 終了）
		path.move_to(cx + rxOut * std::cos(startRad), cy + ryOut * std::sin(startRad));
		path.arc_to(BLPoint(cx, cy), BLPoint(rxOut, ryOut), startRad, sweepRad);

		// 内周弧の終点へ直線で移動し、逆向き（終了 -> 開始）に弧を描く
		const double endRad = startRad + sweepRad;
		path.line_to(cx + rxIn * std::cos(endRad), cy + ryIn * std::sin(endRad));
		path.arc_to(BLPoint(cx, cy), BLPoint(rxIn, ryIn), endRad, -sweepRad);
		path.close();
	}else{
		// 内側くり抜きなし（中心から始まる扇形）
		path.move_to(cx, cy);
		path.line_to(cx + rxOut * std::cos(startRad), cy + ryOut * std::sin(startRad));
		path.arc_to(BLPoint(cx, cy), BLPoint(rxOut, ryOut), startRad, sweepRad);
		path.close();
	}

	m_Context->set_fill_rule(BL_FILL_RULE_EVEN_ODD);
	m_Context->fill_path(path, BLRgba32(uColor ^ 0xFF000000));
	
	BlMarkDirty(x - a, y - b, x + a,  y + b, 1);
}

//////////////////////////////////////////////////////////////////////////////
// ポリゴン

void CBlImage::Bl_DrawPolygon(
	const std::vector<double>& pixs,
	uint32_t uColor,
	UINT uFlag
){
	if(!m_Context || pixs.size() < 4){
		return;
	}
	
	const size_t pointCount = pixs.size() / 2;
	if(pointCount < 2){
		return;
	}
	
	double x1 =  (std::numeric_limits<double>::max)();
	double y1 =  (std::numeric_limits<double>::max)();
	double x2 = -(std::numeric_limits<double>::max)();
	double y2 = -(std::numeric_limits<double>::max)();
	
	BLPath path;
	path.move_to(pixs[0], pixs[1]);
	for(size_t i = 1; i < pointCount; ++i){
		x1 = std::min<double>(x1, pixs[0]);
		y1 = std::min<double>(y1, pixs[1]);
		x2 = std::max<double>(x2, pixs[0]);
		y2 = std::max<double>(y2, pixs[1]);
		
		path.line_to(pixs[i * 2], pixs[i * 2 + 1]);
	}

	const BLRgba32 color(uColor ^ 0xFF000000);

	if(uFlag & IMG_FILL){
		if(pointCount < 3){
			return;
		}
		if(!(uFlag & IMG_NOCLOSE)){
			path.close();
		}
		m_Context->fill_path(path, color);
	}else{
		if(!(uFlag & IMG_NOCLOSE)){
			path.close();
		}
		m_Context->set_stroke_width(1.0);
		m_Context->stroke_path(path, color);
	}
	
	BlMarkDirty(x1, y1, x2, y2, 1);
}
