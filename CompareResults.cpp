#include "StdAfx.h"
#include "CompareResults.h"


CCompareResults::CCompareResults(void)
	: mnCases(0)
	, mnDiffCases(0)
	, mnImagesCompared(0)
	, mnImagesDiffer(0)
	, mnPixelsDiffer(0)
	, mMaxDiff(0)
	, mMinDiff(0)
	, mSumDiff(0)
	, mSumAbsDiff(0)
{
}

CCompareResults::~CCompareResults(void)
{
}

void CCompareResults::Clear(void)
{
	mnCases = 0;
	mnDiffCases = 0;
	mnImagesCompared = 0;
	mnImagesDiffer = 0;
	mnPixelsDiffer = 0;
	mMaxDiff = 0;
	mMinDiff = 0;
	mSumDiff = 0;
	mSumAbsDiff = 0;
}
void CCompareResults::AddCase(CCompareResults &caseResults)
{
	mnCases++;
	if (caseResults.mnImagesDiffer > 0)
		mnDiffCases++;
	mnImagesCompared += caseResults.mnImagesCompared;
	mnImagesDiffer += caseResults.mnImagesDiffer;
	mnPixelsDiffer += caseResults.mnPixelsDiffer;
	if (caseResults.mMaxDiff > mMaxDiff)
		mMaxDiff = caseResults.mMaxDiff;
	if (caseResults.mMinDiff < mMinDiff)
		mMinDiff = caseResults.mMinDiff;
	mSumDiff += caseResults.mSumDiff;
	mSumAbsDiff  += caseResults.mSumAbsDiff;
}
void CCompareResults::InspectDiffImage(CTValuesImage<int> * pDiffImage)
{
	mnImagesCompared++;
	if (pDiffImage->IsAllZero())
	{
		return;
	}

	mnImagesDiffer++;

	int *pDiff = (int *)pDiffImage->GetDataStart();
	int nPixels = pDiffImage->GetNPixels();

	for (int i = 0; i < nPixels; i++)
	{
		if (pDiff[i])
		{
			int diff = pDiff[i];
			if (mnPixelsDiffer == 0)
			{
				mMinDiff = diff;
				mMaxDiff = diff;
			}
			else if(diff < mMinDiff)
				mMinDiff = diff;
			else if (diff > mMaxDiff)
				mMaxDiff = diff;
			mnPixelsDiffer++;
			mSumDiff += diff;
			mSumAbsDiff += abs(diff);
		}
	}

}
void CCompareResults::OnNoDiff (CTValuesImage<int> * /*pDiffImage*/)
{
	mnImagesCompared++;
}

CString CCompareResults::GetFinalStatus(const char *zSuccessName, int nFailed)
{
	char zBuf[512];
	CString sFinalStatus;

	if (mnImagesCompared < 1)
	{
		sFinalStatus = "No Images Compared!";
	}
	else if (mnImagesDiffer < 1)
	{
		sprintf_s(zBuf,sizeof(zBuf), "All %d Images ", mnImagesCompared);
		sFinalStatus = zBuf;
		if (mnCases > 0)
		{
			sprintf_s(zBuf,sizeof(zBuf), "in %d cases ", mnCases);
			sFinalStatus += zBuf;
		}
		sFinalStatus += zSuccessName;
	}
	else
	{
		sprintf_s(zBuf,sizeof(zBuf), "%d / %d Images ", mnImagesDiffer, mnImagesCompared);
		sFinalStatus = zBuf;

		if (mnCases > 0)
		{
			sprintf_s(zBuf,sizeof(zBuf), "in %d / %d cases ", mnDiffCases, mnCases);
			sFinalStatus += zBuf;
		}
		sprintf_s(zBuf,sizeof(zBuf), "Differ (nDiffPixels %d, range [%d - %d])", mnPixelsDiffer, mMinDiff, mMaxDiff);
		sFinalStatus += zBuf;
	}

	if (nFailed > 0)
	{
		sprintf_s(zBuf,sizeof(zBuf), " (%d cases failed compare)", nFailed);
		sFinalStatus += zBuf;
	}

	return sFinalStatus;
}

CString CCompareResults::GetStatus(const char *zSuccessName)
{
	char zBuf[512];
	if (mnImagesCompared < 1)
		sprintf_s(zBuf,sizeof(zBuf), "No Images Compared!");
	else if (mnImagesDiffer < 1)
		sprintf_s(zBuf,sizeof(zBuf), "All %d Images %s", 
								mnImagesCompared, zSuccessName);
	else
	{
		sprintf_s(zBuf,sizeof(zBuf), "%d / %d Images Differ (nDiffPixels %d, range [%d - %d])", 
				mnImagesDiffer, mnImagesCompared, 
				mnPixelsDiffer, mMinDiff, mMaxDiff);
	}

	return CString(_T(zBuf));
}
