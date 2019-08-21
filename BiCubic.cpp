#include "StdAfx.h"
#include "BiCubic.h"

float CBiCubic::maCoefs[4][4];
float *CBiCubic::mapIn[4];

CBiCubic::CBiCubic(void)
{
}

CBiCubic::~CBiCubic(void)
{
}
void CBiCubic::ZoomRaster(CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
								CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
								const int *pFirst,
								const float *pWeights,
								float *pZoomed,
                                int rasterLineLen,
								float yDelta)
{
	Init();

    int usedInputLen = (int)wantedEnd.fx - (int)wantedStart.fx + 4;
	float *pLineSegments = new float[usedInputLen * 4];

    int zoomedLineLen = zoomedRect.right - zoomedRect.left + 1;
	if (zoomedLineLen < 1)
		return;

    // Interpolate zoomed raster
    for (int iLine = zoomedRect.top; iLine <= zoomedRect.bottom; iLine++)
    {
        const float *pWeightsUse = pWeights + 1;
        const int *pFirstUse = pFirst;

		int iFirstY = (int)wantedStart.fy;
		float dy = wantedStart.fy - iFirstY;
		int iLineFirstX = (int)wantedStart.fx;

		CCoordinates wantedInputStart(iLineFirstX - 1, iFirstY - 1);
		mpSrc->Get4LineSegments(pLineSegments, usedInputLen, wantedInputStart);

        for (int iZoomed = 0; iZoomed < zoomedLineLen; iZoomed++)
        {
            int iFirstX = *pFirstUse++;
            float dx = *pWeightsUse++;
			pWeightsUse++;
			float *pInput = pLineSegments + iFirstX;
			for (int iInLine = 0; iInLine < 4; iInLine++)
			{
				mapIn[iInLine] = pInput;
				pInput += usedInputLen;
			}
            pZoomed[iZoomed] = Interpolate(dx, dy);
        }
        pZoomed += rasterLineLen;
        wantedStart.fy += yDelta;
    }

    // Delete temporary buffers
	delete pLineSegments;
}
void CBiCubic::SetCoefs(void)
{
	maCoefs[0][0] = mapIn[1][1];
	maCoefs[0][1] = -0.5f * mapIn[1][0]                         + 0.5f * mapIn[1][2];
	maCoefs[0][2] =         mapIn[1][0] - 2.5f * mapIn[1][1] + 2.0f * mapIn[1][2] - 0.5f * mapIn[1][3];
	maCoefs[0][3] = -0.5f * mapIn[1][0] + 1.5f * mapIn[1][1] - 1.5f * mapIn[1][2] + 0.5f * mapIn[1][3];

	maCoefs[1][0] = -0.5f  * mapIn[0][1] + 0.5f  * mapIn[2][1];
	maCoefs[1][1] =  0.25f * mapIn[0][0] - 0.25f * mapIn[0][2] - 0.25f * mapIn[2][0] + 0.25f * mapIn[2][2];
	maCoefs[1][2] = -0.5f  * mapIn[0][0] + 1.25f * mapIn[0][1] -         mapIn[0][2] + 0.25f * mapIn[0][3]
				   + 0.5f  * mapIn[2][0] - 1.25f * mapIn[2][1] +         mapIn[2][2] - 0.25f * mapIn[2][3];
	maCoefs[1][3] =  0.25f * mapIn[0][0] - 0.75f * mapIn[0][1] + 0.75f * mapIn[0][2] - 0.25f * mapIn[0][3]
				    -0.25f * mapIn[2][0] + 0.75f * mapIn[2][1] - 0.75f * mapIn[2][2] + 0.25f * mapIn[2][3];

	maCoefs[2][0] =          mapIn[0][1] - 2.5f  * mapIn[1][1] + 2.00f * mapIn[2][1] - 0.50f * mapIn[3][1];

	maCoefs[2][1] = -0.5f  * mapIn[0][0] + 0.50f * mapIn[0][2] + 1.25f * mapIn[1][0] - 1.25f * mapIn[1][2]
				   -         mapIn[2][0] +         mapIn[2][2] + 0.25f * mapIn[3][0] - 0.25f * mapIn[3][2];

	maCoefs[2][2] =          mapIn[0][0] - 2.50f * mapIn[0][1] + 2.00f * mapIn[0][2] - 0.50f * mapIn[0][3]
				   - 2.50f * mapIn[1][0] + 6.25f * mapIn[1][1] - 5.00f * mapIn[1][2] + 1.25f * mapIn[1][3]
				   + 2.00f * mapIn[2][0] - 5.00f * mapIn[2][1] + 4.00f * mapIn[2][2] -         mapIn[2][3]
				   - 0.50f * mapIn[3][0] + 1.25f * mapIn[3][1] -         mapIn[3][2] + 0.25f * mapIn[3][3];

	maCoefs[2][3] = -0.50f * mapIn[0][0] + 1.50f * mapIn[0][1] - 1.50f * mapIn[0][2] + 0.50f * mapIn[0][3]
				   + 1.25f * mapIn[1][0] - 3.75f * mapIn[1][1] + 3.75f * mapIn[1][2] - 1.25f * mapIn[1][3]
				   -         mapIn[2][0] + 3.00f * mapIn[2][1] - 3.00f * mapIn[2][2] +         mapIn[2][3]
				   + 0.25f * mapIn[3][0] - 0.75f * mapIn[3][1] + 0.75f * mapIn[3][2] - 0.25f * mapIn[3][3];

	maCoefs[3][0] = -0.5f  * mapIn[0][1] + 1.5f  * mapIn[1][1] - 1.50f * mapIn[2][1] + 0.50f * mapIn[3][1];

	maCoefs[3][1] = 0.25f  * mapIn[0][0] - 0.25f * mapIn[0][2] - 0.75f * mapIn[1][0] + 0.75f * mapIn[1][2]
				   + 0.75f * mapIn[2][0] - 0.75f * mapIn[2][2] - 0.25f * mapIn[3][0] + 0.25f * mapIn[3][2];

	maCoefs[3][2] = - 0.5f * mapIn[0][0] + 1.25f * mapIn[0][1] - 1.00f * mapIn[0][2] + 0.25f * mapIn[0][3]
				   + 1.50f * mapIn[1][0] - 3.75f * mapIn[1][1] + 3.00f * mapIn[1][2] - 0.75f * mapIn[1][3]
				   - 1.50f * mapIn[2][0] + 3.75f * mapIn[2][1] - 3.00f * mapIn[2][2] + 0.75f * mapIn[2][3]
				   + 0.50f * mapIn[3][0] - 1.25f * mapIn[3][1] +         mapIn[3][2] - 0.25f * mapIn[3][3];

	maCoefs[3][3] =  0.25f * mapIn[0][0] - 0.75f * mapIn[0][1] + 0.75f * mapIn[0][2] - 0.25f * mapIn[0][3]
				   - 0.75f * mapIn[1][0] + 2.25f * mapIn[1][1] - 2.25f * mapIn[1][2] + 0.75f * mapIn[1][3]
				   + 0.75f * mapIn[2][0] - 2.25f * mapIn[2][1] + 2.25f * mapIn[2][2] - 0.75f * mapIn[2][3]
				   - 0.25f * mapIn[3][0] + 0.75f * mapIn[3][1] - 0.75f * mapIn[3][2] + 0.25f * mapIn[3][3];

}
float CBiCubic::Interpolate(float dx, float dy)
{
	SetCoefs();

	float sum = 0;
	float yPower = 1;
	for (int iLine = 0; iLine < 4; iLine++)
	{
		float xPower = 1;
		for (int iCol = 0; iCol < 4; iCol++)
		{
			sum += maCoefs[iLine][iCol] * xPower * yPower;
			xPower *= dx;
		}
		yPower *= dy;
	}
	return sum;
}
float CBiCubic::InterpolateLinear(float dx, float dy)
{
	maCoefs[1][1] = (1 - dx) * (1 - dy);
	maCoefs[1][2] = dx * (1 - dy);
	maCoefs[2][1] = (1 - dx) * dy;
	maCoefs[2][2] = dx * dy;
	// All other coefficients should be Zero!

	float sum = 0;
	for (int iLine = 0; iLine < 4; iLine++)
	{
		for (int iCol = 0; iCol < 4; iCol++)
		{
			sum += mapIn[iLine][iCol] * maCoefs[iLine][iCol];
		}
	}
	return sum;
}
void CBiCubic::Init(void)
{
	for (int iLine = 0; iLine < 4; iLine++)
	{
		for (int iCol = 0; iCol < 4; iCol++)
		{
			maCoefs[iLine][iCol] = 0; // 1.0f / 16.0f;
		}
	}
}
