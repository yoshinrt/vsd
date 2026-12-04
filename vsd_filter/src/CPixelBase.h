/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CPixelBase.h - PIXEL_YC / CPixel structure
	
*****************************************************************************/

/*** new type ***************************************************************/

class CPixelBase {
  public:
	#ifdef PIXEL_AVU
		short	y;		//	画素(輝度)データ (0 ～ 4096)
		short	cb;		//	画素(色差(青))データ (-2048 ～ 2048)
		short	cr;		//	画素(色差(赤))データ (-2048 ～ 2048)
						//	画素データは範囲外に出ていることがあります
						//	また範囲内に収めなくてもかまいません
		USHORT	alfa;	// 0-256
		
		constexpr void Set(int a, int r, int g, int b){
			int iAlfa = 256 - (a + (a >> 7));
			
			y	= (GetY (r, g, b) * iAlfa) >> 14;
			cb	= (GetCb(r, g, b) * iAlfa) >> 14;
			cr	= (GetCr(r, g, b) * iAlfa) >> 14;
			alfa= a + (a >> 7);
		}
		
		constexpr CPixelBase(CPixel yc){
			int iy = yc.y;
			int ib = (char)(yc.cb ^ 0x80);
			int ir = (char)(yc.cr ^ 0x80);
			int ia = yc.alfa;
			
			y		= (iy << 4) + (iy >> 4);
			cb		= (ib << 4) + (ib >> 4);
			cr		= (ir << 4) + (ir >> 4);
			alfa	= ia + (ia >> 7);
		}
		
		static constexpr int kAlfaMax = 256;
	#else
		// yuv 個別指定
		UCHAR	y;
		UCHAR	cb;		// -128～127 ではなくて 0～255
		UCHAR	alfa;	// 0:不透明  0xFF:完全透明
		UCHAR	cr;		// -128～127 ではなくて 0～255
		
		uint32_t& ycbcr(){return *reinterpret_cast<uint32_t *>(this);}
		
		constexpr void Set(int a, int r, int g, int b){
			int iAlfa = 256 - (a + (a >> 7));
			
			y	=  (GetY (r, g, b) * iAlfa) >> 18;
			cb	= ((GetCb(r, g, b) * iAlfa) >> 18) ^ 0x80;
			cr	= ((GetCr(r, g, b) * iAlfa) >> 18) ^ 0x80;
			alfa= a;
		}
		
		static constexpr int kAlfaMax = 255;
	#endif
	
	constexpr CPixelBase(){Set(0xFF000000);}
	constexpr CPixelBase(UINT uColor){Set(uColor);}
	
	constexpr void Set(UINT uColor){
		int a = (uColor >> 24);
		int r = (uColor >> 16) & 0xFF;
		int g = (uColor >>  8) & 0xFF;
		int b = (uColor) & 0xFF;
		
		return Set(a, r, g, b);
	}
	
	// raby 直設定
	constexpr CPixelBase(int _cr, int _alfa, int _cb, int _y) : cr(_cr), alfa(_alfa), cb(_cb), y(_y){}
	
	// new & ブレンド
	constexpr CPixelBase(CPixelBase yc0, CPixelBase yc1, UINT uAlfa, UINT uAlfaMax){
		UINT uAlfaM = uAlfaMax - uAlfa;
		
		y	= (yc0.y  * uAlfaM + yc1.y  * uAlfa) / uAlfaMax;
		cb	= (yc0.cb * uAlfaM + yc1.cb * uAlfa) / uAlfaMax;
		cr	= (yc0.cr * uAlfaM + yc1.cr * uAlfa) / uAlfaMax;
		alfa= (yc0.alfa * uAlfaM + yc1.alfa * uAlfa) / uAlfaMax;
	}
	
	// new & アルファブレンディング yc0 に yc1 を上書き
	constexpr CPixelBase(CPixelBase yc0, CPixelBase yc1){
		// yc1 での早期リターンは実施済みの前提
		if(yc0.alfa == kAlfaMax){
			*this = yc1;
			return;
		}
		
		// yc1.alfa: 0(不透明) .. 0xFF(完全透明)
		// t1: yc1 の透明度を 0..0x100 にスケール
		#ifdef PIXEL_AVU
			int t1 = yc1.alfa;
		#else
			int t1 = yc1.alfa + (yc1.alfa >> 7);
		#endif
		
		// y: yc1.y はすでに透明度乗算済み前提
		// 下地 yc0.y のうち yc1 を透過する分 + yc1.y そのまま
		uint32_t y_sum = (yc0.y * t1) / 0x100 + yc1.y;
		y = static_cast<UCHAR>(y_sum > 0xFF ? 0xFF : y_sum);
		
		// cb, cr: 0x80 からの差分に透明度乗算済み前提
		// 下地差分 × yc1透明度(t1) + yc1差分(すでに乗算済み)
		int32_t cb_val = ((int)yc0.cb * t1) / 0x100 - t1 / 2 + (int)yc1.cb;
		cb = static_cast<UCHAR>(cb_val < 0 ? 0 : (cb_val > 0xFF ? 0xFF : cb_val));
		
		int32_t cr_val = ((int)yc0.cr * t1) / 0x100 - t1 / 2 + (int)yc1.cr;
		cr = static_cast<UCHAR>(cr_val < 0 ? 0 : (cr_val > 0xFF ? 0xFF : cr_val));
		
		// 合成後の透明度（0..0xFF）
		alfa = static_cast<UCHAR>((static_cast<uint32_t>(yc0.alfa) * static_cast<uint32_t>(yc1.alfa)) / 0xFF);
	}
	
	// フォント用アンチエイリアスカラー生成
	static constexpr int kDensityMax = 64;
	constexpr CPixelBase(CPixelBase yc, int iDensity){
		y	= yc.y	* iDensity / kDensityMax;
		cb	= ((int)yc.cb - 0x80) * iDensity / kDensityMax + 0x80;
		cr	= ((int)yc.cr - 0x80) * iDensity / kDensityMax + 0x80;
		alfa= 0xFF - ((0xFF - yc.alfa) * iDensity / kDensityMax);
	}
	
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

#undef PIXEL_AVU
#undef CPixelBase
