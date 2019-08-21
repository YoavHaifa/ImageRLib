#pragma once
#include "..\yUtils\RasterStatistics.h"

class AFX_EXT_CLASS CImageStatistics : public CRasterStatistics
{
public:
	CImageStatistics(const char *mzName, FILE *pfLog = NULL, class CMyImage *pImage = NULL);
	~CImageStatistics(void);

	bool ComputeAndPrint(class CMyImage *pImage = NULL);

private:
	virtual float GetFloatValue(int iLine, int iCol);

	bool SetImage(class CMyImage *pImage);

	class CMyImage *mpImage;
};



