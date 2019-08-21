#include "StdAfx.h"
#include "ImageStatistics.h"

#include "..\yUtils\MyWindows.h"
#include "MyImage.h"

CImageStatistics::CImageStatistics(const char *mzName, FILE *pfLog, CMyImage *pImage)
	: CRasterStatistics(mzName, pfLog)
	, mpImage(NULL)
{
	SetImage(pImage);
}
CImageStatistics::~CImageStatistics(void)
{
}
bool CImageStatistics::SetImage(class CMyImage *pImage)
{
	if (pImage)
	{
		mpImage = pImage;
		mnLines = mpImage->GetNLines();
		mnCols = mpImage->GetNCols();
		mn = mnLines * mnCols;
		if (mn < 1)
		{
			CMyWindows::MessBox("Illegal Image Definition","Print Statistics Failed");
			return false;
		}
	}
	return (mpImage != NULL);
}
bool CImageStatistics::ComputeAndPrint(CMyImage *pImage)
{
	static int ubInFunction = 0;
	if (ubInFunction > 0)
		return false;
	ubInFunction++;

	if (!SetImage(pImage))
	{
		if (ubInFunction > 0)
			ubInFunction--;
		return false;
	}

	bool bOK = ComputeAndPrint();
	if (ubInFunction > 0)
		ubInFunction--;
	return bOK;
}
float CImageStatistics::GetFloatValue(int iLine, int iCol)
{
	return mpImage->GetFloatValue(iLine, iCol);
}
