#pragma once
#include "MyImage.h"

class CBiCubic
{
public:
	CBiCubic(void);
	~CBiCubic(void);

	static void ZoomRaster(CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
								CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
								const int *pFirst,
								const float *pWeights,
								float *pZoomed,
                                int rasterLineLen,
								float yDelta);

private:
	static void SetCoefs(void);
	static float Interpolate(float dx, float dy);
	static float InterpolateLinear(float dx, float dy);

	static float maCoefs[4][4];
	static float *mapIn[4];
	static void Init(void);
};
