/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdFont.h - CVsdFont class header
	
*****************************************************************************/

#pragma once
#include "util.h"

/*** new type ***************************************************************/

class CFontGlyph {
  public:
	std::vector<BYTE>	buf;
	short	iW, iH;
	short	iOrgY;
	short	iCellIncX;
	
	CFontGlyph(){
		iCellIncX	= -1;
	}
};

class CVsdFont {
  public:
	CVsdFont(const char *u8szFontName, int iSize, UINT uAttr = 0);
	CVsdFont(LPCWSTR wszFontName, int iSize, UINT uAttr = 0);
	CVsdFont(const std::string& u8strFontName, int iSize, UINT uAttr = 0);
	/* !js_constructor
		.constructor<const std::string&, int, UINT>()
	*/
	
	~CVsdFont();
	
	void Dispose(void);	// !js_func
	
	static BOOL ExistFont(WCHAR c){
		return FONT_CHAR_FIRST <= c;
	}
	BOOL IsOutline(void){return m_uAttr & ATTR_OUTLINE;}
	BOOL IsFixed(void){return m_uAttr & ATTR_FIXED;}
	BOOL IsNoAntialias(void){return m_uAttr & ATTR_NOANTIALIAS;}
	
	CFontGlyph& FontGlyph(WCHAR c){
		auto itr = m_FontGlyph.find(c);
		if(itr != m_FontGlyph.end()){
			return *(itr->second);
		}
		
		// 見つからなかったので，作成
		return CreateFontGlyph(c);
	}
	
	static const UINT ATTR_BOLD			= 1 << 0;
	static const UINT ATTR_ITALIC		= 1 << 1;
	static const UINT ATTR_OUTLINE		= 1 << 2;
	static const UINT ATTR_FIXED		= 1 << 3;
	static const UINT ATTR_NOANTIALIAS	= 1 << 4;
	
	int GetWidth(void){return m_iFontW;}
	int GetHeight(void){return m_iFontH;}	// !js_var:Height
	
	int GetW_Space(void){return m_iFontW_Space;}
	
	int GetTextWidth(LPCWSTR wszMsg){	// !js_func
		if(!wszMsg) return 0;
		
		if(m_uAttr & ATTR_FIXED){
			return (int)wcslen(wszMsg) * GetWidth();
		}
		
		int iWidth = 0;
		for(int i = 0; wszMsg[i]; ++i){
			iWidth += ExistFont(wszMsg[i]) ? FontGlyph(wszMsg[i]).iCellIncX : m_iFontW_Space;
		}
		return iWidth;
	}
	
  private:
	void CreateFont(const wchar_t *wszFontName, int iSize, UINT uAttr);
	void CreateFont(void);
	
	CFontGlyph& CreateFontGlyph(WCHAR c);
	
	static const int FONT_CHAR_FIRST = '!';
	
	std::map<WCHAR, std::unique_ptr<CFontGlyph>> m_FontGlyph;
	LOGFONT	m_LogFont;
	
	HDC		m_hdc = nullptr;
	HFONT	m_hFont = nullptr;
	HFONT	m_hFontOld = nullptr;
	LONG	m_tmAscent = 0;
	
	int	m_iFontW, m_iFontH, m_iFontW_Space;
	
	UINT	m_uAttr;
	
	static const MAT2	mat;
	
#ifdef DEBUG
	static inline int m_iObjCnt = 0;
#endif
};
