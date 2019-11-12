#include "StdAfx.h"
#include "RingLevelInfo.h"
#include "MetaDataBase.h"
#include "Position.h"

CRingLevelInfo::CRingLevelInfo(CMetaDataBase *pData)
: msImagesPath(_T(""))
, msImageName(_T(""))
, mpImage(NULL)
, mnCols(0)
, mnLines(0)
, mpData(pData)
, mpRange(NULL)
, mpSum(NULL)
, mpPosition(pData->GetPosition())
, miLastRadius(0)
{
	CFileName fName(pData->Name());
	msImagesPath = fName.Path();

	CString sRliPath (msImagesPath + "\\MyParams");
	if (CFileName::Exist(sRliPath))
	{
		CString sPattern(sRliPath + "\\IB_RLI*.img");
		msImageName = CMyWindows::GetFirstFileName(sPattern);
		if (!msImageName.IsEmpty())
		{
			if (CMyWindows::GetValueFromString(msImageName, "_width", mnCols))
			{
				unsigned int length = (unsigned int)CMyWindows::GetFileLength(msImageName);

				if (mnCols > 0 && !mnLines)
				{
					unsigned int lineLen = mnCols * sizeof(float);
					if (length > 0 && lineLen)
					{
						miLastRadius = mnCols / 2 - 1;
						mnLines = (int) ((length + lineLen - 1) / lineLen);
						mpImage = new CTImage<float> ("RLI_Imahe", mnLines, mnCols);
						mpImage->ReadFromFile(msImageName);
						//mpImage->Dump();

						ComputeSum();
					}
				}
			}
		}
	}

}
CRingLevelInfo::~CRingLevelInfo(void)
{
	if (mpSum)
		delete mpSum;
}
bool CRingLevelInfo::IsValid(void)
{
	return (mnLines > 0) && (mpImage!= NULL);
}
CString CRingLevelInfo::GetText()
{
	return GetTextInRange(0, miLastRadius);
}
CString CRingLevelInfo::GetTextInRange(int iFrom,int iTill, bool bSum)
{
	if (!mpImage)
		return CString("NO_RLI");

	if (iFrom < 0)
		iFrom = 0;
	if (iTill > miLastRadius)
		iTill = miLastRadius;
	bool bShowRange = (iFrom > 0 || iTill < miLastRadius);

	float *pLine = NULL;
	if (bSum)
		pLine = mpSum;
	else
	{
		int iImage = mpPosition->GetCurrentRelative();
		pLine = mpImage->GetLine(iImage);
	}

	if (!pLine)
		return CString("NO_RLI for image");

	int n = iTill - iFrom + 1;
	float sum = 0.0f;
	float maxVal = 0;
	int iMax = -1;
	bool bNaxIsNeg = false;

	for (int iRadius = iFrom; iRadius <= iTill; iRadius++)
	{
		int iInLine = iRadius * 2;
		if (pLine[iInLine] < 0)
		{
			float neg = -pLine[iInLine];
			sum += neg;
			if (neg > maxVal)
			{
				maxVal = neg;
				iMax = iRadius;
				bNaxIsNeg = true;
			}
		}
		if (pLine[iInLine+1] > 0)
		{
			float pos = pLine[iInLine+1];
			sum += pos;
			if (pos > maxVal)
			{
				maxVal = pos;
				iMax = iRadius;
				bNaxIsNeg = false;
			}
		}
	}
	float avg = sum / n;
	char zBuf[128];
	sprintf_s(zBuf,128,"IB %s Avg %.3f", bSum ? "SUM" : "RLI", avg);
	CString sText(zBuf);
	if (iMax >= 0)
	{
		sprintf_s(zBuf,128," max %.3f at %d", bNaxIsNeg ? - maxVal : maxVal, iMax);
		sText += zBuf;
	}
	if (bShowRange)
	{
		sprintf_s(zBuf,128," (%d - %d)", iFrom, iTill);
		sText += zBuf;
	}
	return sText;
}

void CRingLevelInfo::ComputeSum(void)
{
	if (mnLines < 1)
		return;

	if (!mpSum)
		mpSum = new float[mnCols];

	for (int iCol = 0; iCol < mnCols; iCol++)
		mpSum[iCol] = 0;

	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		float *pLine = mpImage->GetLine(iLine);
		for (int iRadius = 0; iRadius <= miLastRadius; iRadius++)
		{
			int iIn = iRadius * 2;
			if (pLine[iIn] < 0.0f)
				mpSum[iIn] += pLine[iIn];
			if (pLine[iIn+1] > 0.0f)
				mpSum[iIn+1] += pLine[iIn+1];
		}
	}

	for (int iCol = 0; iCol < mnCols; iCol++)
		mpSum[iCol] /= mnLines;
}
