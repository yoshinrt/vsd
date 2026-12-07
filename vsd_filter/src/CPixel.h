/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CPixel.h - CPixel structure
	
*****************************************************************************/

#pragma once

/*** new type ***************************************************************/

class CPixel {
  public:
	
	// yuv 個別指定
	UCHAR	y;
	UCHAR	cb;		// -128～127 ではなくて 0～255
	UCHAR	alfa;	// 0:不透明  0xFF:完全透明
	UCHAR	cr;		// -128～127 ではなくて 0～255
	
	uint32_t& ycbcr(){return *reinterpret_cast<uint32_t *>(this);}
	
	static constexpr int kAlfaMax = 255;
	
	constexpr CPixel(){Set(0xFF000000);}
	constexpr CPixel(UINT uColor){Set(uColor);}
	
	constexpr void Set(int a, int r, int g, int b){
		int iAlfa = 256 - (a + (a >> 7));
		
		y	=  (GetY (r, g, b) * iAlfa) >> 18;
		cb	= ((GetCb(r, g, b) * iAlfa) >> 18) ^ 0x80;
		cr	= ((GetCr(r, g, b) * iAlfa) >> 18) ^ 0x80;
		alfa= a;
	}
	
	constexpr void Set(UINT uColor){
		int a = (uColor >> 24);
		int r = (uColor >> 16) & 0xFF;
		int g = (uColor >>  8) & 0xFF;
		int b = (uColor      ) & 0xFF;
		
		return Set(a, r, g, b);
	}
	
	// raby 直設定
	constexpr CPixel(int _cr, int _alfa, int _cb, int _y) : cr(_cr), alfa(_alfa), cb(_cb), y(_y){}
	
	// new & ブレンド
	static CPixel Blend(CPixel yc0, CPixel yc1, UINT uAlfa, UINT uAlfaMax){
		CPixel yc;
		
		UINT uAlfaM = uAlfaMax - uAlfa;
		
		yc.y	= (yc0.y    * uAlfaM + yc1.y    * uAlfa) / uAlfaMax;
		yc.cb	= (yc0.cb   * uAlfaM + yc1.cb   * uAlfa) / uAlfaMax;
		yc.cr	= (yc0.cr   * uAlfaM + yc1.cr   * uAlfa) / uAlfaMax;
		yc.alfa	= (yc0.alfa * uAlfaM + yc1.alfa * uAlfa) / uAlfaMax;
		
		return yc;
	}
	
	// new & アルファブレンディング yc0 に yc1 を上書き
	static CPixel Blend(CPixel yc0, CPixel yc1){
		// yc1 での早期リターンは実施済みの前提
		if(yc0.alfa == kAlfaMax) return yc1;;
		
		CPixel yc;
		
		// yc1.alfa: 0(不透明) .. 0xFF(完全透明)
		// t1: yc1 の透明度を 0..0x100 にスケール
		int t1 = yc1.alfa + (yc1.alfa >> 7);
		
		// y: yc1.y はすでに透明度乗算済み前提
		// 下地 yc0.y のうち yc1 を透過する分 + yc1.y そのまま
		uint32_t y_sum = (yc0.y * t1) / 0x100 + yc1.y;
		yc.y = static_cast<UCHAR>(y_sum > 0xFF ? 0xFF : y_sum);
		
		// cb, cr: 0x80 からの差分に透明度乗算済み前提
		// 下地差分 × yc1透明度(t1) + yc1差分(すでに乗算済み)
		int32_t cb_val = ((int)yc0.cb * t1) / 0x100 - t1 / 2 + (int)yc1.cb;
		yc.cb = static_cast<UCHAR>(cb_val < 0 ? 0 : (cb_val > 0xFF ? 0xFF : cb_val));
		
		int32_t cr_val = ((int)yc0.cr * t1) / 0x100 - t1 / 2 + (int)yc1.cr;
		yc.cr = static_cast<UCHAR>(cr_val < 0 ? 0 : (cr_val > 0xFF ? 0xFF : cr_val));
		
		// 合成後の透明度（0..0xFF）
		yc.alfa = static_cast<UCHAR>((static_cast<uint32_t>(yc0.alfa) * static_cast<uint32_t>(yc1.alfa)) / 0xFF);
		
		return yc;
	}
	
	// フォント用アンチエイリアスカラー生成
	static constexpr int kDensityMax = 64;
	static CPixel Blend(CPixel yc0, int iDensity){
		CPixel yc;
		
		yc.y	= yc0.y	* iDensity / kDensityMax;
		yc.cb	= ((int)yc0.cb - 0x80) * iDensity / kDensityMax + 0x80;
		yc.cr	= ((int)yc0.cr - 0x80) * iDensity / kDensityMax + 0x80;
		yc.alfa	= 0xFF - ((0xFF - yc0.alfa) * iDensity / kDensityMax);
		
		return yc;
	}
	
	// AviUtl 変換
	#ifndef AVS_PLUGIN
		int GetAvuY(){
			return (y << 4) + (y >> 4);
		}
		
		int GetAvuCb(){
			int ib = (int)cb - 0x80;
			return (ib << 4) + (ib >> 4);
		}
		int GetAvuCr(){
			int ir = (int)cr - 0x80;
			return (ir << 4) + (ir >> 4);
		}
	#endif // !AVS_PLUGIN
	
	
	// ITU-R BT.601 / ITU-R BT.709
  private:
	#ifdef AVS_PLUGIN
		// Y[16:235], UV[16:240]
		static constexpr int GetY (int r, int g, int b){return  263 * r + 517 * g + 100 * b + 16 * 1024;}
		static constexpr int GetCb(int r, int g, int b){return -152 * r - 298 * g + 450 * b;}
		static constexpr int GetCr(int r, int g, int b){return  450 * r - 377 * g -  73 * b;}
	#else
		// フルレンジ
		static constexpr int GetY (int r, int g, int b){return  306 * r + 601 * g + 117 * b;}
		static constexpr int GetCb(int r, int g, int b){return -173 * r - 339 * g + 512 * b;}
		static constexpr int GetCr(int r, int g, int b){return  512 * r - 429 * g -  83 * b;}
	#endif
};

//////////////////////////////////////////////////////////////////////////////

											//     AARRGGBB
inline constexpr CPixel color_black			{0x00000000};
inline constexpr CPixel color_white			{0x00FFFFFF};
inline constexpr CPixel color_blue			{0x000000FF};
inline constexpr CPixel color_red			{0x00FF0000};
inline constexpr CPixel color_cyan			{0x0000FFFF};
inline constexpr CPixel color_orange		{0x00FF4000};
inline constexpr CPixel color_transparent	{0xFF000000};
