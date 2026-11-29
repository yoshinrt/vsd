/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CBlImage.h - Image file operation
	
*****************************************************************************/

#pragma once

inline constexpr uint32_t	Bl_color_black			= 0x00000000;
inline constexpr uint32_t	Bl_color_white			= 0x00FFFFFF;
inline constexpr uint32_t	Bl_color_blue			= 0x000000FF;
inline constexpr uint32_t	Bl_color_red			= 0x00FF0000;
inline constexpr uint32_t	Bl_color_cyan			= 0x0000FFFF;
inline constexpr uint32_t	Bl_color_orange			= 0x00FF4000;
inline constexpr uint32_t	Bl_color_transparent	= 0xFF000000;

class CBlImage {
  public:
	static constexpr int DIRTY_TILE_SIZE = 32;
	
	CBlImage(){}
	CBlImage(int x, int y){BlInitialize(x, y);}
	~CBlImage(){}
	
	void BlInitialize(int x, int y);
	void BlBegin() { m_Context->begin(*m_Image); }
	void BlEnd(){m_Context->end();}
	void BlClear() {
		m_Context->clear_all();
		std::fill(m_DirtyTiles.begin(), m_DirtyTiles.end(), 0);
	}
	void BlMarkDirty(double x1, double y1, double x2, double y2, double padding = 0.0);
	
	bool BlIsTileDirty(int tx, int ty) const {
		return m_DirtyTiles[ty * m_iDirtyCols + tx] != 0;
	}
	
	bool IsTileDirtyByIndex(int tileIdx) const {
		if(tileIdx < 0 || tileIdx >= static_cast<int>(m_DirtyTiles.size())) return false;
		return m_DirtyTiles[tileIdx] != 0;
	}
	
	BLImage& GetBlImage() { return *m_Image; }
	BLContext& GetBlContext() { return *m_Context; }
	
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
	
	//////////////////////////////////////////////////////////////////////////
	// 描画系
	
	void Bl_PutPixel(double x, double y, UINT uColor);
	
	void Bl_DrawLine(		// !js_func
		double x1, double y1, double x2, double y2,
		UINT uColor,
		double width,		// !default:1
		UINT uPattern = 0xFFFFFFFF	// !default:0xFFFFFFFF
	);
	
	void Bl_DrawRect(
		double x1, double y1, double x2, double y2,
		uint32_t uColor, UINT uFlag
	);
	
	void Bl_DrawCircle(
		double x, double y, double r,
		uint32_t uColor,
		UINT uFlag
	);
	
	void Bl_DrawCircle(
		double x, double y,
		double a, double b,
		uint32_t uColor, UINT uFlag
	);
	
	void Bl_DrawArc(
		double x, double y,
		double a, double b,
		double dStart, double dEnd,
		uint32_t uColor, UINT uFlag
	);
	
	void Bl_DrawArc(
		int x, int y,
		int a, int b,
		int c, int d,
		double dStart, double dEnd,
		uint32_t uColor
	);
	
	void Bl_DrawPolygon(
		const std::vector<double>& pixs,
		uint32_t uColor,
		UINT uFlag
	);
	
	//////////////////////////////////////////////////////////////////////////

  private:
	std::unique_ptr<BLImage>	m_Image;
	std::unique_ptr<BLContext>	m_Context;
	int							m_iWidth		= 0;
	int							m_iHeight		= 0;
	int							m_iDirtyCols	= 0;
	int							m_iDirtyRows	= 0;
	std::vector<uint8_t>		m_DirtyTiles;
};
