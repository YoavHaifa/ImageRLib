#include "StdAfx.h"
#include "Segment.h"
#include "Segmentation.h"
#include "ImDiff.h"

unsigned short CSegment::umIDGenerator = 0;
FILE *CSegment::umpfLog = NULL;

CSegment::CSegment(class CSegmentation * pSegmentation)
: mpSegmentation(pSegmentation)
, mSeed(0)
, mSeedValue(0)
, mThreshold(0)
, mbHigh(false)
, mnLines(0)
, mnCols(0)
, mpMap(NULL)
, mnIn(0)
, mId(++umIDGenerator)
, mSumDiff(0)
{
	mnLines = mpSegmentation->GetNLines();
	mnCols = mpSegmentation->GetNCols();

	mpMap = mpSegmentation->GetMapRaster();
}

CSegment::~CSegment(void)
{
}
void CSegment::StartNewSegmentation(void)
{
	umIDGenerator = 0;
}
template <typename T>
bool CSegment::Compute(CTValuesImage<T> * pImage, CPoint seed)
{
	mSumDiff = 0;
	mnIn = 0;
	mSeed = seed;
	mSeedValue = pImage->GetFloatValue(seed.y,seed.x);
	mbHigh = mSeedValue > 0;
	if (mbHigh)
	{
		mThreshold = 1;
	}
	else
	{
		mThreshold = -11;
	}

	T * pRaster = pImage->GetData();
	AddPoint(pRaster, mSeed.y, mSeed.x);

	int iWave = 0;
	while (Wave(pRaster, ++iWave) && (iWave < 10))
		;
	return true;
}
template bool CSegment::Compute(CTValuesImage<int> * pImage, CPoint seed);

template <typename T>
bool CSegment::Wave(T *pImageRaster, int iWave)
{
	int nAtStart = mnIn;
	if (umpfLog)
		fprintf(umpfLog,"Forward Wave %d\n", iWave);
	// Forward Wave
	for (int iLine = 1; iLine < mnLines-1; iLine++)
	{
		int lineOffset = iLine * mnCols;
		unsigned short *pMapLine = mpMap + lineOffset;

		for (int iCol = 1; iCol < mnCols - 1; iCol++)
		{
			if (iLine == mSeed.y && iCol == mSeed.x)
			{
				static int cnt = 0;
				cnt++;
			}
			if (pMapLine[iCol] == mId)
			{
				//if (umpfLog)
				//	fprintf(umpfLog, "Check iLine %2d iCol %2d value %4d\n", 
				//	iLine, iCol, mapValue);
				TryMapSteps(pImageRaster, iLine, iCol + 1, 1);
				TryMapSteps(pImageRaster, (iLine + 1), iCol - 1, 3);
			}
		}
	}

	//Backward Wave
	if (umpfLog)
		fprintf(umpfLog,"Backward Wave %d\n", iWave);
	for (int iLine = mnLines - 2; iLine > 0; iLine--)
	{
		int lineOffset = iLine * mnCols;
		unsigned short *pMapLine = mpMap + lineOffset;

		for (int iCol = mnCols - 2; iCol > 0;  iCol--)
		{
			if (pMapLine[iCol] == mId)
			{
				//if (umpfLog)
				//	fprintf(umpfLog, "Check iLine %2d iCol %2d value %4d\n", 
				//	iLine, iCol, mapValue);
				TryMapSteps(pImageRaster, iLine, iCol - 1, 1);
				TryMapSteps(pImageRaster, (iLine - 1), iCol - 1, 3);
			}
		}
	}

	//if (umpfLog)
	//{
	//	if (nChanged)
	//		fprintf (umpfLog, "Wave %2d:  nChanged %3d\n", iWave, nChanged);
	//	else
	//		fprintf (umpfLog, "Wave %2d:  FINISHED\n", iWave);
	//}
	return mnIn > nAtStart;
}
template <typename T>
void CSegment::TryMapSteps(T *pImageRaster, int iLine, int iCol, int nSteps)
{
	T *pImage = pImageRaster + iLine * mnCols + iCol;

	while (nSteps-- > 0)
	{
		T imageValue = *pImage++;
		if (mbHigh)
		{
			if (imageValue >= mThreshold)
				AddPoint(pImageRaster, iLine, iCol);
		}
		else
		{
			if (imageValue <= mThreshold)
				AddPoint(pImageRaster, iLine, iCol);
		}
		iCol++;
	}
}
template <typename T>
bool CSegment::AddPoint(T *pImageRaster, int iLine, int iCol)
{
	int offset = iLine * mnCols + iCol;
	if (mpMap[offset] > 0)
		return false;

	mpMap[offset] = mId;
	mnIn++;
	mSumDiff += (float)abs(pImageRaster[offset]);

	if (mnIn == 1)
	{
		mRoi.top = iLine;
		mRoi.bottom = iLine;
		mRoi.left = iCol;
		mRoi.right = iCol;
	}
	else
	{
		if (iLine < mRoi.top)
			mRoi.top = iLine;
		else if (iLine > mRoi.bottom)
			mRoi.bottom = iLine;

		if (iCol < mRoi.left)
			mRoi.left = iCol;
		else if (iCol > mRoi.right)
			mRoi.right = iCol;
	}
	return true;
}
void CSegment::SetDiff(class CImDiff *pDiff)
{
	pDiff->mx = mSeed.x;
	pDiff->my = mSeed.y;
}

