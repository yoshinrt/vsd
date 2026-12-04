/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CPixel.h - CPixel structure
	
*****************************************************************************/

#pragma once 

/*** new type ***************************************************************/

#define CPixelBase	CPixel
#include "CPixelBase.h"

/****************************************************************************/

#ifdef AVS_PLUGIN
	typedef UCHAR		PIXEL_t;
	typedef CPixel	CPixelHost;
	
#else // !AVS_PLUGIN
	typedef short	PIXEL_t;
	
	#define CPixelBase	CPixelHost
	#define PIXEL_AVU
	#include "CPixelBase.h"
#endif // !AVS_PLUGIN

//////////////////////////////////////////////////////////////////////////////

											//     AARRGGBB
inline constexpr CPixel color_black			{0x00000000};
inline constexpr CPixel color_white			{0x00FFFFFF};
inline constexpr CPixel color_blue			{0x000000FF};
inline constexpr CPixel color_red			{0x00FF0000};
inline constexpr CPixel color_cyan			{0x0000FFFF};
inline constexpr CPixel color_orange		{0x00FF4000};
inline constexpr CPixel color_transparent	{0xFF000000};
