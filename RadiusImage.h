#pragma once

//  CRadiusImage
//  Constructor computes a vector at the length of the reconstructed image
//  For each image pixel, keep the distance of that pixel's center from the
//  image's reconstruction center (in pixel units).
//  This "Radius" is used for building the partition of the image to 'rings'.

//#include "CirsAlignedVector.h"
#include <vector>

class AFX_EXT_CLASS CRadiusImage
{
public:
	CRadiusImage(const struct SFilterBpParameters &bpParams, const struct SReconParameters &reconParams);
    CRadiusImage(int matrix, int centerX, int centerY);
    ~CRadiusImage(void);

    float *GetPRadius (void) {return &m_vecRadius[0];}

    float mMin;
    float mMax;

	int mMatrix;
	float mCenterX;
	float mCenterY;


private:
	void Build(void);
    std::vector<float> m_vecRadius;
    //CirsAlignedVector<float>::vector_type m_vecRadius;
};

