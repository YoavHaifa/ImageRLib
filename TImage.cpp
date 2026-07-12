#include "StdAfx.h"

#define __TIMAGE_CPP__
#include "Timage.h"
#include "..\yUtils\LogFile.h"
#include "..\yUtils\MyMath.h"
#include "DataRoiLineBounds.h"
#include "Rebm.h"
#include "ImDiff.h"
#include "..\yUtils\DynamicTimer.h"

template <typename T>
CTImage<T>::CTImage(const char *zName, int nLines, int nCols)
: CMyImage(zName)
, mpData(NULL)
{
    SetSize (nLines, nCols);
}

template <typename T>
CTImage<T>::CTImage(int nLines, int nCols)
: CMyImage("TImage")
, mpData(NULL)
{
    SetSize (nLines, nCols);
}
template <typename T>
CTImage<T>::CTImage(void)
: CMyImage("TImage")
, mpData(NULL)
{
}

template <typename T>
CTImage<T>::~CTImage(void)
{
    Release();
}
template<typename T>
void CTImage<T>::DebugPrint(FILE *pf)
{
	if (!pf)
		return;
	fprintf(pf,"<CTImage<T>::DebugPrint> %s\n", (const char*)msName);
	CMyImage::DebugPrint(pf);
	if (mpData)
	{
		fprintf(pf, "mpData          %p\n", mpData);
		fprintf(pf, "mp After Data   %p\n", mpData + mnPixels);
		fprintf(pf, "mbDataAllocatedByMe %s\n", mbDataAllocatedByMe ? "Yes" : "No");
	}
	else
		fprintf(pf, "mpData NULL\n");

	fprintf(pf,"\n");
}
template<typename T>
void CTImage<T>::SetCircle(int radius, T value)
{
    int centerX = mnCols / 2;
    int centerY = mnLines / 2;
    int radius_2 = radius * radius;

    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int dy = iLine - centerY;
        int dy2 = dy * dy;
        T *pLine = GetLine(iLine);

        for (int iCol = 0; iCol < mnCols; iCol++)
        {
            int dx = iCol - centerX;
            int dx2 = dx * dx;
            if (dx2 + dy2 > radius_2)
                pLine[iCol] = (T)0;
            else
                pLine[iCol] = value;
        }
    }
}
template<typename T>
void CTImage<T>::AddLineSegment(float startX, float startY, float deltaX, float deltaY, int n, T value, bool bSet)
{
	int xLast = -1;
	int yLast = -1;
	for (int i = 0; i < n; i++)
	{
		int x = (int)(startX + 0.5f);
		int y = (int)(startY + 0.5f);
		if (y >= 0 && y < mnLines && x >= 0 && x < mnCols)
		{
			if (x != xLast || y != yLast)
			{
				T *pLine = GetLine(y);
				if (bSet)
					pLine[x] = value;
				else
					pLine[x] = pLine[x] + value;
				xLast = x;
				yLast = y;
			}
		}
		startX += deltaX;
		startY += deltaY;
	}
}
template<typename T>
void CTImage<T>::AddBand(float minRadius, float maxRadius, T value, bool bSet)
{
    float centerX = mnCols / 2.0f;
    float centerY = mnLines / 2.0f;
	AddBandAround(minRadius, maxRadius, centerX, centerY, value, bSet);
}
template<typename T>
void CTImage<T>::AddBandAround(float minRadius, float maxRadius, float centerX, float centerY, T value, bool bSet)
{
    float minRadius_2 = minRadius * minRadius;
    float maxRadius_2 = maxRadius * maxRadius;

    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        float dy = iLine - centerY;
        float dy2 = dy * dy;
        T *pLine = GetLine(iLine);

		if (bSet)
		{
			for (int iCol = 0; iCol < mnCols; iCol++)
			{
				float dx = iCol - centerX;
				float dx2 = dx * dx;
				float radius_xy2 = dx2 + dy2;
				if (radius_xy2 >= minRadius_2 && radius_xy2 <= maxRadius_2)
					pLine[iCol] = value;
			}
		}
		else // bDelta
		{
			for (int iCol = 0; iCol < mnCols; iCol++)
			{
				float dx = iCol - centerX;
				float dx2 = dx * dx;
				float radius_xy2 = dx2 + dy2;
				if (radius_xy2 >= minRadius_2 && radius_xy2 <= maxRadius_2)
					pLine[iCol] = pLine[iCol] + value;
			}
		}
    }
}
template<typename T>
T * CTImage<T>::GetLine(int iLine)
{
    if (!mpData)
        return NULL;

    return mpData + iLine * mnCols;
}
template<typename T>
T * CTImage<T>::GetLineSafe(int iLine)
{
	if (iLine < 0)
		iLine = 0;
	if (iLine >= mnLines)
		iLine = mnLines - 1;
	return GetLine(iLine);
}

template<typename T>
bool CTImage<T>::Allocate(int nPixels)
{
    Release();

    /*__int64 size = nPixels * sizeof(T);
    /*if (size > 0x1000 * 0x1000 * 0x1000)
    {
        char zText[256];
        sprintf_s (zText, 256, "CTImage<T>::Allocate \n Name %s \n Allocation size %I64u may fail", 
            (const char *)msName, size);
        CMyWindows::MessBox(zText, "Warning");
    } */
    mpData = new T[nPixels];
    if (!mpData)
        return false;

    mbDataAllocatedByMe = true;
    memset (mpData, 0, nPixels * sizeof(mpData[0]));
    mnPixels = nPixels;
    return true;
}
template<typename T>
void CTImage<T>::SetRaster(T *pRaster, int nLines, int nCols)
{
    Release();
	mnLines = nLines;
	mnCols = nCols;
	mnPixels = mnLines * mnCols;
	mpData = pRaster;
}
template<typename T>
void CTImage<T>::Release(void)
{
    if (mpData && mbDataAllocatedByMe)
    {
        delete[] mpData;
        mpData = NULL;
        mbDataAllocatedByMe = false;
    }
}
template <typename T>
T CTImage<T>::GetValue(int x, int y)
{
    if (!mpData)
        return (T)0;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x >= mnCols)
        x = mnCols - 1;
    if (y >= mnLines)
        y = mnLines - 1;

    return mpData[y*mnCols+x];
}
template <typename T>
void CTImage<T>::SetValue(int x, int y, T value)
{
	if (!mpData)
		return;

	if (x < 0)
		return;
	if (y < 0)
		return;
	if (x >= mnCols)
		return;
	if (y >= mnLines)
		return;

	mpData[y * mnCols + x] = value;
}
template<typename T>
void CTImage<T>::GetLineSegment (float *pSegment, int dataLineLen, CCoordinates &wantedStart)
{
	int iLine = wantedStart.y;
	if (iLine < 0)
		iLine = 0;
	if (iLine >= mnLines)
		iLine = mnLines - 1;
    T *pLine = mpData + iLine * mnCols;

	int iCol = wantedStart.x;
	int nDone = 0;
	while (iCol < 0 && nDone < dataLineLen)
	{
		pSegment[nDone++] = 0;
		iCol++;
	}
	while (iCol < mnCols && nDone < dataLineLen)
	{
		pSegment[nDone++] = (float)pLine[iCol++];
	}
	while (nDone < dataLineLen)
	{
		pSegment[nDone++] = 0;
	}
}
template<typename T>
void CTImage<T>::Get4LineSegments (float *pSegments, int dataLineLen, CCoordinates wantedStart)
{
	for (int i = 0; i < 4; i++)
	{
		GetLineSegment(pSegments, dataLineLen, wantedStart);
		pSegments += dataLineLen;
		wantedStart.y++;
	}
}
template<typename T>
void CTImage<T>::FillWeighedLine (float *pWLine, int dataLineLen, class CFloatCoordinates wantedStart)
{
    int iStartX = (int)wantedStart.fx;
    int iFirstLine = (int)wantedStart.fy;

	//char zName[128];
	//sprintf_s (zName, 128, "FillWeighedLine_%d", iFirstLine);
	//CLogFile log(zName);

    if (iFirstLine < 0 || iFirstLine > mnLines - 1)
    {
        memset (pWLine, 0, dataLineLen * sizeof(pWLine[0]));
        return;
    }
    float secondW = wantedStart.fy - iFirstLine;
    float firstW = 1.0f - secondW;
	//fprintf (log.mpf, "firstW %f secondW %f\n", firstW, secondW);
    if (iStartX < 0)
    {
        dataLineLen += iStartX; 
        iStartX = 0;
    }
    if (iStartX + dataLineLen > mnCols)
    {
        int extra = iStartX + dataLineLen - mnCols;
        dataLineLen -= extra;
    }
    T *pFirst = mpData + iFirstLine * mnCols + iStartX;
    T *pSecond = pFirst;
	if (iFirstLine < mnLines - 1)
		pSecond += mnCols;
	//for (int i = 0; i < 10; i++)
	//	fprintf (log.mpf, "%12.3f  -  %12.3f\n", (float)pFirst[i], (float)pSecond[i]);
    while (dataLineLen-- > 0)
        *pWLine++ = (float)(*pFirst++) * firstW + (float)(*pSecond++) * secondW;
}
template<>
void CTImage<S_RGB>::GetNearestLine (S_RGB *pWLine, int dataLineLen, class CFloatCoordinates wantedStart);
template<typename T>
void CTImage<T>::GetNearestLine (S_RGB *, int , class CFloatCoordinates )
{
}
template<typename T>
void CTImage<T>::GetNearestLine (float *pWLine, int dataLineLen, CFloatCoordinates wantedStart)
{
    int iStartX = (int)wantedStart.fx;
    int iLine = (int)(wantedStart.fy + 0.5f);
    if (iLine < 0 || iLine > mnLines - 1)
    {
        memset (pWLine, 0, dataLineLen * sizeof(pWLine[0]));
        return;
    }
    if (iStartX < 0)
    {
        dataLineLen += iStartX; 
        iStartX = 0;
    }
    if (iStartX + dataLineLen > mnCols)
    {
        int extra = iStartX + dataLineLen - mnCols;
        dataLineLen -= extra;
    }
    T *pLine = mpData + iLine * mnCols + iStartX;
    while (dataLineLen-- > 0)
        *pWLine++ = (float)(*pLine++);
}
template<typename T>
void CTImage<T>::InitRebmByThreshold(CRebm &rebm, T threshold)
{
	rebm.DeleteAllRuns();
	rebm.OnChange();
	if (!mpData)
		return;

	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		T *pLine = GetLine(iLine);
		for (int iCol = 0; iCol < mnCols; iCol++)
		{
			if (pLine[iCol] >= threshold)
			{
				int iLast = iCol;
				while ((iLast + 1 < mnCols) && pLine[iLast+1] >= threshold)
					iLast++;

				int n = iLast - iCol + 1;
				rebm.AddRun(iCol, n, iLine);
				iCol = iLast + 1;
			}
		}
	}
}
template<typename T>
void CTImage<T>::InitRebmByThreshold(CDataCoordinates & dataCoo, CRebm &rebm, T threshold)
{
	rebm.DeleteAllRuns();
	rebm.OnChange();
	if (!mpData)
		return;

	int iPix = (int)(dataCoo.fx + 0.5f);
	int iLine = (int)(dataCoo.fy + 0.5f);
	T *pLine = GetLine(iLine);

	AddRunInLine(pLine, iLine, iPix, threshold, rebm);

	ExpandRebmInImage (rebm, (float)threshold);
}
template<typename T>
float CTImage<T>::InitRebm(CDataCoordinates & dataCoo, CRebm &rebm)
{
	if (!mpData)
	{
		rebm.DeleteAllRuns();
		rebm.OnChange();
		return 0.0f;
	}

	int iPix = (int)(dataCoo.fx + 0.5f);
	int iLine = (int)(dataCoo.fy + 0.5f);

	T *pLine = GetLine(iLine);
	T threshold = pLine[iPix];
	float floatThreshold = (float)threshold;
	InitRebmByThreshold(dataCoo, rebm, threshold);
	return floatThreshold;
}
template<typename T>
void CTImage<T>::ExpandRebmInImage(class CRebm &rebm, float floatThreshold)
{
	// Check all lines of the source Rebm
	T threshold = Float2Value(floatThreshold);
	CList<CRun*,CRun*> *pRunsToCheck = CRebm::GetRunsToCheck();

	while (!pRunsToCheck->IsEmpty())
	{
		CRun *pSrcRun = pRunsToCheck->GetHead();
		pRunsToCheck->RemoveHead();
		int iLine = pSrcRun->miLine;
		if (iLine > 0)
			ExpandRebmRun(rebm, iLine - 1, pSrcRun, threshold);
		if (iLine + 1 < mnLines)
			ExpandRebmRun(rebm, iLine + 1, pSrcRun, threshold);
	}
}
template<typename T>
void CTImage<T>::FindEdgeNear(CDataCoordinates &coo, FILE *pf)
{
	int x = (int)coo.fx;
	int y = (int)coo.fy;
	float seedValue = GetFloatValue(y, x);

	// Look Before
	int firstX = max (0, x - 40);
	int lastX = min (mnCols - 1, x + 40);
	float maxDelta = 0.0f;
	int iMax = x;

	for (int iX = firstX; iX < lastX; iX++)
	{
		float v = GetFloatValue(y, iX);
		float nv = GetFloatValue(y, iX+1);
		if (pf)
		{
			int iv = (int)v;
			int inv = (int)nv;
			fprintf (pf, "%3d:  %5d   %5d\n", iX, iv, (int)abs(iv - inv));
		}
		if (v <= seedValue && nv <= seedValue)
		{
			float delta = nv - v;
			if (delta < 0.0f)
				delta = - delta;
			if (delta > maxDelta)
			{
				if (v < nv)
					iMax = iX;
				else
					iMax = iX + 1;
				maxDelta = delta;
				if (pf)
					fprintf (pf, "iMax %d, max delta %f\n", iMax, maxDelta);
			}
		}
	}
	coo.fx = (float)iMax;
}
template<typename T>
bool CTImage<T>::ExpandRebm(class CRebm &myRebm, CList<class CRun*,class CRun*> *pRuns, float floatThreshold)
{
	if (!pRuns)
		return false;

	bool bExpanded = false;
	// Check all lines of the source Rebm
	T threshold = Float2Value(floatThreshold);
	while (!pRuns->IsEmpty())
	{
		CRun *pSrcRun = pRuns->GetHead();
		pRuns->RemoveHead();
		bExpanded |= ExpandRebmRun(myRebm, pSrcRun->miLine, pSrcRun, threshold);
	}

	// Check internal expansion
	ExpandRebmInImage(myRebm, floatThreshold);
	return bExpanded;
}
template<typename T>
bool CTImage<T>::ExpandRebmRun (CRebm &myRebm, int iLine, CRun *pSrcRun, T threshold)
{
	int iFirst = pSrcRun->miFirst;
	int iAfter = pSrcRun->miFirst + pSrcRun->mn;

	bool bExpanded = false;
	CRun *pMyRun = myRebm.mpLines[iLine].mpFirst;
	while (iFirst < iAfter)
	{
		// Skip previous runs
		while (pMyRun && (pMyRun->miFirst + pMyRun->mn <= iFirst))
			pMyRun = pMyRun->mpNext;

		if (pMyRun && (pMyRun->miFirst > iFirst)) // Check before my run
		{
			int iAfterBeforeRun = min (iAfter, pMyRun->miFirst - 1);
			bExpanded |= CheckRunInLineSegment(iLine, iFirst, iAfterBeforeRun, threshold, myRebm);
			pMyRun = myRebm.mpLines[iLine].mpFirst;
		}
		else if (pMyRun) // (pMyRun->miFirst < iFirst) --> Skip my run
		{
			iFirst = pMyRun->miFirst + pMyRun->mn + 1;
		}
		else
		{
			bExpanded |= CheckRunInLineSegment(iLine, iFirst, iAfter, threshold, myRebm);
			pMyRun = myRebm.mpLines[iLine].mpFirst;
		}
	}
	return bExpanded;
}
template<typename T>
bool CTImage<T>::CheckRunInLineSegment(int iLine, int &ioIFirst, int iAfter, T thresh, class CRebm &rebm)
{
	T *pLine = GetLine(iLine);
	int iFirst = ioIFirst;
	for (int iPix = iFirst; iPix < iAfter; iPix++)
	{
		if (pLine[iPix] >= thresh)
		{
			AddRunInLine(pLine, iLine, iPix, thresh, rebm);
			ioIFirst = iPix + 1;
			return true;
		}
	}
	ioIFirst = iAfter + 1;
	return false;
}
template<typename T>
void CTImage<T>::AddRunInLine(T *pLine, int iLine, int iSeedPix, T thresh, class CRebm &rebm)
{
	static int count = 0;
	int iFirst = iSeedPix;
	while (iFirst > 0 && pLine[iFirst - 1] >= thresh)
		iFirst--;

	int iLast = iSeedPix;
	while (iLast + 1 < mnCols && pLine[iLast + 1] >= thresh)
		iLast++;

	int n = iLast - iFirst + 1;
	rebm.AddRun(iFirst, n, iLine);
}
template<>
inline bool CTImage<bool>::Float2Value(float f)
{
	return f != 0.0f;
}
template<>
inline S_RGB CTImage<S_RGB>::Float2Value(float f)
{
	int val = (int)(f + 0.5f);
	return (S_RGB)val;
}
template<typename T>
T CTImage<T>::Float2Value(float f)
{
	return (T)f;
}
template<>
inline bool CTImage<bool>::DivideFloatVector(float * /*pVector*/, int /*n*/)
{
	return false;
}
template<>
inline bool CTImage<S_RGB>::DivideFloatVector(float * /*pVector*/, int /*n*/)
{
	return false;
}
template<typename T>
bool CTImage<T>::DivideFloatVector(float * pVector, int n)
{
	for (int i = 0; i < mnPixels; i++)
		mpData[i] = (T)(pVector[i] / n);
	return true;
}
 
//------------------------------------------------------------------------------------------------
//--------- CTValuesImage ------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------

#ifndef _SKIP_VALUE_IMAGE
template<typename T>
CTValuesImage<T>::CTValuesImage(const char *zName, int nLines, int nCols)
: CTImage<T>(zName, nLines, nCols)
{
}

template<typename T>
CTValuesImage<T>::~CTValuesImage(void)
{
}

template<typename T>
bool CTValuesImage<T>::FindMaxDiff(CImDiff *pDiff)
{
    T maxDiff = (T)0;
    int nNew = 0;
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        T *pLine = mpData + iLine * mnCols;

        for (int iCol = 0; iCol < mnCols; iCol++)
        {
            T diff = *pLine++;
            if (diff > maxDiff)
            {
                pDiff->mx = iCol;
                pDiff->my = iLine;
                maxDiff = diff;
                nNew++;
            }
        }
    }
    if (nNew)
    {
        pDiff->mScore = (float)maxDiff;
        return true;
    }
    return false;
}
template<typename T>
bool CTValuesImage<T>::ComputeAbsDiff(CMyImage *pFirstImage, CMyImage *pSecondImage)
{
    CTValuesImage<T> *pTFirst = (CTValuesImage<T> *)pFirstImage;
    CTValuesImage<T> *pTSecond = (CTValuesImage<T> *)pSecondImage;

    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pLine = mpData + lineOffset;
        T *pFirstLine = pTFirst->mpData + lineOffset;
        T *pSecondLine = pTSecond->mpData + lineOffset;

        for (int iCol = 0; iCol < mnCols; iCol++)
        {
            T first = *pFirstLine++;
            T second = *pSecondLine++;

            T diff = first > second ? first - second : second - first;
            *pLine++ = diff;
        }
    }
    return true;
}
template<typename T>
bool CTValuesImage<T>::ComputeHighDiff(CMyImage *pFirstImage, CMyImage *pSecondImage)
{
    CTValuesImage<T> *pTFirst = (CTValuesImage<T> *)pFirstImage;
    CTValuesImage<T> *pTSecond = (CTValuesImage<T> *)pSecondImage;

    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pLine = mpData + lineOffset;
        T *pFirstLine = pTFirst->mpData + lineOffset;
        T *pSecondLine = pTSecond->mpData + lineOffset;

        for (int iCol = 0; iCol < mnCols; iCol++)
        {
            T first = *pFirstLine++;
            T second = *pSecondLine++;

            T diff = first > second ? first - second : 0;
            *pLine++ = diff;
        }
    }
    return true;
}
template<typename T>
double CTValuesImage<T>::ComputeAvgAbsDiff(CMyImage *pSecondImage)
{
	int nPixels = mnLines * mnCols;
	if (nPixels < 1)
		return 0.0;

    CTValuesImage<T> *pTSecond = (CTValuesImage<T> *)pSecondImage;
	double sum = 0;

    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pLine = mpData + lineOffset;
        T *pSecondLine = pTSecond->mpData + lineOffset;

        for (int iCol = 0; iCol < mnCols; iCol++)
        {
            T first = *pLine++;
            T second = *pSecondLine++;
			double diff = first - second;
			if (diff >= 0.0)
				sum += diff;
			else
				sum -= diff;
        }
    }
    return sum / nPixels;
}
template<typename T>
double CTValuesImage<T>::ComputeAvgAbsDiffInRoi(CMyImage *pSecondImage, class CDataRoiLineBounds *pBounds)
{
	if (pBounds->mnArea < 1)
		return 0.0;

    CTValuesImage<T> *pTSecond = (CTValuesImage<T> *)pSecondImage;
	double sum = 0;

	for (int iLine = pBounds->miFirstLine; iLine <= pBounds->miLastLine; iLine++)
    {
		int iFirstCol = pBounds->mpaLines[iLine].miFirstCol;
		int nCols = pBounds->mpaLines[iLine].miLastCol - iFirstCol + 1;
        int lineOffset = iLine * mnCols + iFirstCol;
        T *pLine = mpData + lineOffset;
        T *pSecondLine = pTSecond->mpData + lineOffset;

        while (nCols-- > 0)
        {
            T first = *pLine++;
            T second = *pSecondLine++;
			double diff = first - second;
			if (diff >= 0.0)
				sum += diff;
			else
				sum -= diff;
        }
    }
    return sum / pBounds->mnArea;
}
template<typename T>
bool CTValuesImage<T>::ComputeRange(CMyImage *pImage)
{
    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pLine = mpData + lineOffset;
        T *pOtherLine = pTOther->mpData + lineOffset;
        T *pPrev = (iLine > 0) ? pOtherLine - mnCols : pOtherLine;
        T *pNext = (iLine < mnLines-1) ? pOtherLine + mnCols : pOtherLine;

        *pLine++ = 0;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            T minVal = *pPrev++;
            T maxVal = minVal;
            UpdateMinMax(minVal, maxVal, pPrev, 2);
            UpdateMinMax(minVal, maxVal, pOtherLine, 3);
            UpdateMinMax(minVal, maxVal, pNext, 3);
            pOtherLine++;
            pNext++;

            *pLine++ = maxVal - minVal;
        }
        *pLine = 0;
    }

    return true;
}
/*
template<typename T>
bool CTValuesImage<T>::ComputeRange55(CMyImage *pImage)
{
    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pLine = mpData + lineOffset;
        T *pOtherLine = pTOther->mpData + lineOffset;
        T *pPrev = (iLine > 1) ? pOtherLine - mnCols*2 : pOtherLine;
        T *pNext = (iLine < mnLines-2) ? pOtherLine + mnCols*2 : pOtherLine;

        *pLine++ = 0;
        *pLine++ = 0;

        for (int iCol = 2; iCol < mnCols - 2; iCol++)
        {
            T minVal = *pPrev++;
            T maxVal = minVal;
            UpdateMinMax2(minVal, maxVal, pPrev+1, 2);
            UpdateMinMax2(minVal, maxVal, pOtherLine, 3);
            UpdateMinMax2(minVal, maxVal, pNext, 3);
            pOtherLine++;
            pNext++;

            *pLine++ = maxVal - minVal;
        }
        *pLine++ = 0;
        *pLine = 0;
    }

    return true;
} */
template<typename T>
bool CTValuesImage<T>::ComputeMinMaxRange66(CMyImage *pImage)
{
	int halfLen = mnCols / 2;
	T *pQMin = new T[halfLen*3];
	T *pQMax = new T[halfLen*3];
	T *pQMin3 = new T[halfLen*3];
	T *pQMax3 = new T[halfLen*3];

    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
	GetQuartMinMax(pQMin, pQMax, pTOther->mpData);
	GetLineMin3(pQMin3, pQMin, halfLen);
	GetLineMax3(pQMax3, pQMax, halfLen);
	GetQuartMinMax(pQMin+halfLen, pQMax+halfLen, pTOther->mpData+2*mnCols);
	GetLineMin3(pQMin3+halfLen, pQMin+halfLen, halfLen);
	GetLineMax3(pQMax3+halfLen, pQMax+halfLen, halfLen);

    for (int iLine = 2; iLine < mnLines - 2; iLine += 2)
    {
        int lineOffset = iLine * mnCols;
		if (iLine % 2 == 0)
		{
			int iNextIn3 = ((iLine + 2) / 2) % 3;
			int ofs = iNextIn3*halfLen;
			GetQuartMinMax(pQMin+ofs, pQMax+ofs, pTOther->mpData+lineOffset+2*mnCols);
			GetLineMin3(pQMin3+ofs, pQMin+ofs, halfLen);
			GetLineMax3(pQMax3+ofs, pQMax+ofs, halfLen);
		}
        T *pLine = mpData + lineOffset;
        T *pNextLine = pLine + mnCols;

        for (int iCol = 0; iCol < halfLen; iCol++)
        {
			T minVal = pQMin3[iCol];
			T min2 = pQMin3[iCol+halfLen];
			T min3 = pQMin3[iCol+2*halfLen];
			if (min2 < min3)
			{
				if (min2 < minVal)
					minVal = min2;
			}
			else
			{
				if (min3 < minVal)
					minVal = min3;
			}

			T maxVal = pQMax3[iCol];
			T max2 = pQMax3[iCol+halfLen];
			T max3 = pQMax3[iCol+2*halfLen];
			if (max2 < max3)
			{
				if (max2 > maxVal)
					maxVal = max2;
			}
			else
			{
				if (max3 > maxVal)
					maxVal = max3;
			}

			T range = maxVal - minVal;
            *pLine++ = range;
            *pLine++ = range;
            *pNextLine++ = range;
            *pNextLine++ = range;
        }
    }

	delete pQMin;
	delete pQMax;
	delete pQMin3;
	delete pQMax3;
    return true;
}
#define MYABS(value) ((value >= 0) ? value : -value)

template<>
bool CTValuesImage<unsigned int>::ComputeEdge(CMyImage *pImage);

template<typename T>
bool CTValuesImage<T>::ComputeEdge(CMyImage *pImage)
{
	static CEventTracer EvTracer ("ComputeEdge_abs");
	CDynamicTimer DynTimer (&EvTracer);

    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pLine = mpData + lineOffset;
        T *pOtherLine = pTOther->mpData + lineOffset;
        T *pPrev = (iLine > 0) ? pOtherLine - mnCols : pOtherLine;
        T *pNext = (iLine < mnLines-1) ? pOtherLine + mnCols : pOtherLine;

        *pLine++ = 0;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
			T maxEdge = (T)abs(pOtherLine[2] - *pOtherLine)*3; // Horizontal Derivation

			T vertDeriv = (T)abs(pPrev[1] - pNext[1])*3;
			if (vertDeriv > maxEdge)
				maxEdge = vertDeriv;

			T ascendDeriv = (T)abs(pPrev[2] - pNext[0])*2;
			if (ascendDeriv > maxEdge)
				maxEdge = ascendDeriv;

			T descendDeriv = (T)abs(pPrev[0] - pNext[2])*2;
			if (descendDeriv > maxEdge)
				maxEdge = descendDeriv;

            pOtherLine++;
            pNext++;
			pPrev++;

            *pLine++ = maxEdge;
        }
        *pLine = 0;
    }
    return true;
}
template<typename T>
bool CTValuesImage<T>::MaxAverageDirected3(CMyImage *pImage)
{
	static CEventTracer EvTracer ("MaxAverageDirected3f");
	CDynamicTimer DynTimer (&EvTracer);

    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        T *pResultLine = mpData + lineOffset;
        T *pOtherLine = pTOther->mpData + lineOffset;
        T *pPrev = (iLine > 0) ? pOtherLine - mnCols : pOtherLine;
        T *pNext = (iLine < mnLines-1) ? pOtherLine + mnCols : pOtherLine;

        *pResultLine++ = CMyMath::Avg3(pPrev[0], pOtherLine[0], pNext[0]);

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
			T curVal = pOtherLine[1];
			//T maxDir = CMyMath::Avg3(pOtherLine[0], curVal, pOtherLine[2]); // Horizontal Derivation
			T maxDir = pOtherLine[0] + pOtherLine[2]; // Horizontal Derivation

			T vert = pPrev[1] + pNext[1];
			if (vert > maxDir)
				maxDir = vert;

			T ascend = pPrev[2] + pNext[0];
			if (ascend > maxDir)
				maxDir = ascend;

			T descend = pPrev[0] + pNext[2];
			if (descend > maxDir)
				maxDir = descend;

            pOtherLine++;
            pNext++;
			pPrev++;

            *pResultLine++ = (maxDir + curVal + 2) / 3;
        }
        *pResultLine = CMyMath::Avg3(pPrev[1], pOtherLine[1], pNext[1]);
    }
    return true;
}
template<typename T>
bool CTValuesImage<T>::Multiply(float fValue)
{
    T mult = (T)fValue;
    int count = mnPixels;
    T *p = mpData;
    while (count--)
    {
        *p = (T)((*p) * mult);
        p++;
    }
    return true;
}
template<typename T>
bool CTValuesImage<T>::Multiply(CMyImage *pImage, float fValue)
{
    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    T mult = (T)fValue;
    int count = mnPixels;
    T *p = mpData;
    T *pOther = pTOther->mpData;

    while (count--)
    {
        *p++ = *pOther++ * mult;
    }
    return true;
}
template<typename T>
bool CTValuesImage<T>::Divide(CMyImage *pImage)
{
    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    int count = mnPixels;
    T *p = mpData;
    T *pOther = pTOther->mpData;

    while (count--)
    {
        T divider = *pOther++;
        if (divider == (T)0)
            *p++ = 0;
        else
            *p++ = (T)((*p) / divider);
    }
    return true;
}
template<typename T>
bool CTValuesImage<T>::Subtract(CMyImage *pImage)
{
    CTValuesImage<T> *pTOther = (CTValuesImage<T> *)pImage;
    int count = mnPixels;
    T *p = mpData;
    T *pOther = pTOther->mpData;

    while (count--)
    {
        T other = *pOther++;
        *p++ = ((*p) - other);
    }
    return true;
}
template<typename T>
void CTValuesImage<T>::Clip(int minValue, int maxValue)
{
	if (!mpData)
		return;
	int count = mnPixels;
	T minT = (T)minValue;
	T maxT = (T)maxValue;
	T* pPixels = mpData;
	while (count--)
	{
		T value = *pPixels;
		if (value < minT)
			*pPixels = minT;
		if (value > maxT)
			*pPixels = maxT;
		pPixels++;
	}
}
template<typename T>
void CTValuesImage<T>::Clip(float minValue, float maxValue)
{
	if (!mpData)
		return;
	int count = mnPixels;
	T minT = (T)minValue;
	T maxT = (T)maxValue;
	T* pPixels = mpData;
	while (count--)
	{
		T value = *pPixels;
		if (value < minT)
			*pPixels = minT;
		if (value > maxT)
			*pPixels = maxT;
		pPixels++;
	}
}
template<typename T>
void CTValuesImage<T>::MaskRadius(float *pRadiusRaster, float radius)
{
    if (!mpData)
		return;
	int count = mnPixels;
	T *pPixels = mpData;
	while (count--)
	{
		float curRad = *pRadiusRaster++;
		if (curRad > radius)
			*pPixels = 0;
		pPixels++;
	}
}
template<typename T>
void CTImage<T>::SetByRebm(class CRebm &rebm, T value)
{
	int iLast = rebm.GetLastLine();
	for (int iLine = rebm.GetFirstLine(); iLine <= iLast; iLine++)
	{
		T *pLine = GetLine(iLine);
		rebm.mpLines[iLine].SetRebmLine(pLine, value);
	}
}
template<typename T>
bool CTValuesImage<T>::FindPointWithMaxAmplitude(CPoint &oPoint)
{
	bool bFound = false;
	T maxAmplitude = 0;
	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		T *pLine = GetLine(iLine);
		for (int iCol = 0; iCol < mnCols; iCol++)
		{
			T value = pLine[iCol];
			if ((value > maxAmplitude) || (value < -maxAmplitude))
			{
				bFound = true;
				oPoint.x = iCol;
				oPoint.y = iLine;
				maxAmplitude = abs(value);
			}
		}
	}
	return bFound;
}
template<typename T>
bool CTValuesImage<T>::FindFreePointWithMaxAmplitude(unsigned short *pMap, CPoint &oPoint)
{
	bool bFound = false;
	T maxAmplitude = 0;
	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		T *pLine = GetLine(iLine);
		unsigned short *pMapLine = pMap + iLine * mnCols;

		for (int iCol = 0; iCol < mnCols; iCol++)
		{
			if (pMapLine[iCol] == 0)
			{
				T value = pLine[iCol];
				if ((value > maxAmplitude) || (value < -maxAmplitude))
				{
					bFound = true;
					oPoint.x = iCol;
					oPoint.y = iLine;
					maxAmplitude = abs(value);
				}
			}
		}
	}
	return bFound;
}

#endif // ifndef _SKIP_VALUE_IMAGE