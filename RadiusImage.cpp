//////////////////////////////////////////////////////////////////////
// CRadiusImage Class
//////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "RadiusImage.h"
#include <math.h>

float round( float val)
{
    val += (val >= 0 ? 0.5f : -0.5f);
    return val;
}
float ConvertF2I2F (float val)
{
	int iVal = (int)val;
	return float(iVal);
}

//---------------------------------------------------------------------
//  CRadiusImage::CRadiusImage
//  Compute radius of each pixel
//  In pixel units
//  Relative to reconstruction center
//  As a by-product find minimum and maximum radius values.

CRadiusImage::CRadiusImage(const SFilterBpParameters &/*bpParams*/, 
        const SReconParameters &/*reconParams*/)
: mMin(1000000.0f)
, mMax(0)
{
	mMatrix = 512;
	//float mmPerPixel = 1;

    //do image flip after ImageBalance
	float centerX = 0;
	float centerY = 0;

	mCenterX = (float)(mMatrix - 1) / 2.0f - centerX;
	mCenterY = (float)(mMatrix - 1) / 2.0f - centerY;

	Build();
}
CRadiusImage::CRadiusImage(int matrix, int centerX, int centerY)
: mMin(1000000.0f)
, mMax(0)
, mMatrix (matrix)
{
    float shiftX    = (float)centerX;
    float shiftY    = (float)centerY;
	mCenterX = (float)(mMatrix - 1) / 2.0f - shiftX;
	mCenterY = (float)(mMatrix - 1) / 2.0f - shiftY;
	Build();
}
CRadiusImage::~CRadiusImage(void)
{
}
void CRadiusImage::Build(void)
{

    int len = mMatrix*mMatrix;
    m_vecRadius.resize (len);
    float *pRadius = &m_vecRadius[0];

	int iPix = 0;
	for (int y = 0; y < mMatrix; y++)
	{
		float dy = y - mCenterY;
		float dydy = dy * dy;

		for (int x = 0; x < mMatrix; x++)
		{
			float dx = x - mCenterX;
			float Rad = (float)sqrt (dx * dx + dydy);

			pRadius[iPix++] = Rad;

            if (Rad > mMax)
                mMax = Rad;
            if (Rad < mMin)
                mMin = Rad;
		}
	}
}
