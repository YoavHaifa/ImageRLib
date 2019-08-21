#pragma once
#include "TImage.h"

class AFX_EXT_CLASS CWindowAutoFocus
{
public:
	CWindowAutoFocus(void);
	~CWindowAutoFocus(void);

	template<typename T>
	bool AFX_EXT_CLASS RecommendAutoFocus(CTImage<T> * pRaster, CRect rect,
										  T &oCenter, T &oWidth, float *poRatioNotZero);

	static bool umbDebug;
	static float umAutoFocusSharpnessFactor;
	static float GetSharpnessFactor(void);
	static void SetSharpnessFactor(float factor);
	static void SetDebug(void);
};

