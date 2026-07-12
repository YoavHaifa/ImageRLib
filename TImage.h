#pragma once
#include "..\yUtils\MyWindows.h"
#include "MyImage.h"
#include "DataRoiLineBounds.h"
#include <typeinfo>

template <typename T>
class CTImage : public CMyImage
{
public:
    CTImage(void);
    CTImage(int nLines, int nCols);
    CTImage(const char *zName, int nLines = 0, int nCols = 0);
    ~CTImage(void);

    T *mpData;
	void DebugPrint(FILE *pf);
    void SetCircle(int radius, T value);
    void AddBand(float minRadius, float maxRadius, T value, bool bSet);
    void AddBandAround(float minRadius, float maxRadius, float centerX, float centerY, T value, bool bSet);
    void AddLineSegment(float startX, float startY, float deltaX, float deltaY, int n, T value, bool bSet);
    T * GetLine(int iLine);
    T * GetLineSafe(int iLine);
    T GetValue(int x, int y);
	T FastGetValue(int x, int y) { return mpData[y * mnCols + x]; };
	void SetValue(int x, int y, T value);
	void SetRaster(T *pRaster, int nLines, int nCols);
    virtual unsigned long GetByteSize(void) {return mnPixels * sizeof(T);}
    virtual unsigned long GetRealByteSize(void) 
	{
		if (mnRealPixels)
			return mnRealPixels * sizeof(T);
		return mnPixels * sizeof(T);
	}
	virtual unsigned long GetLineByteSize(void) { return mnCols * sizeof(T); }
	virtual unsigned long GetColByteSize(void) { return mnLines * sizeof(T); }
	virtual void * GetDataStart(void){return mpData;}
    virtual void * GetLineDataStart(int iLine){return GetLine(iLine);}
    T * GetData(void)
    {
        if (!mpData)
            CMyWindows::MessBox("GetData NULL", "SW ERROR");
        return mpData;
    }
    const T * GetData(void) const
    {
        if (!mpData)
            CMyWindows::MessBox("GetData NULL", "SW ERROR");
        return mpData;
    }
    virtual void FillWeighedLine (float *pWLine, int dataLineLen,
        class CFloatCoordinates wantedStart);
    virtual void GetNearestLine (float *pWLine, int dataLineLen, class CFloatCoordinates wantedStart);
	virtual void GetNearestLine (S_RGB *pWLine, int dataLineLen, class CFloatCoordinates wantedStart);
    virtual void Get4LineSegments (float *pLineSegments, int dataLineLen,
        class CCoordinates wantedStart); // For BiCubic Interpolation
    virtual void GetLineSegment (float *pLineSegment, int dataLineLen,
        class CCoordinates &wantedStart); // For BiCubic Interpolation

    virtual float GetFloatValue(int iLine, int iCol)
    {
        if (iLine < 0 || iCol < 0 || iLine >= mnLines || iCol >= mnCols)
            return 0.0f;
        return (float)mpData[iLine * mnCols + iCol];
    }
    virtual double GetAverage(void)
    {
		int n = mnLines * mnCols;
		if (n < 1)
			return 0;
		double sum = 0;
		for (int i = 0; i < n; i++)
			sum += (double)mpData[i];
        return sum / n;
    }
    virtual double GetAverageAbs(void)
    {
		int n = mnLines * mnCols;
		if (n < 1)
			return 0;
		double sum = 0;
		for (int i = 0; i < n; i++)
			sum += abs((double)mpData[i]);
        return sum / n;
    }
	virtual bool AddToFloatVector(float *pVector)
	{
		for (int i = 0; i < mnPixels; i++)
			pVector[i] += (float)mpData[i];
		return true;
	}
	inline bool DivideFloatVector(float * pVector, int n);
    inline T Float2Value(float f);

    float Value2Float(T value)
    {
        return (float)value;
    }
    virtual CString GetValueString(CDataCoordinates coo)
    {
        if (coo.X() < 0 || coo.X() >= mnCols ||  coo.Y() < 0 || coo.Y() >= mnLines)
            return CString();
        char zBuf[128];
        Format (zBuf, 128, mpData[coo.Y() * mnCols + coo.X()]);
        return CString(zBuf);
    }

    virtual CString GetTypeString(void)
    {
        return CString (typeid(mpData[0]).name());
    }
    virtual void Zero(void)
    {
        if (mpData)
            memset (mpData, 0, mnPixels * sizeof(mpData[0]));
    }
    virtual void Fill(T value)
    {
        if (mpData)
		{
			int count = mnPixels;
			T *p = mpData;
			while (count--)
				*p++ = value;
		}
    }
    virtual void CopyFrom(T *pData)
    {
        if (mpData)
            memcpy (mpData, pData, mnPixels * sizeof(mpData[0]));
    }
    virtual void CopyRaster(CTImage<T> &other)
    {
		T *pOtherData = other.mpData;
        if (pOtherData)
            CopyFrom (pOtherData);
    }
    virtual double Sum (void)
    {
        double sum = 0;
        if (mpData)
        {
            int count = mnPixels;
            T *p = mpData;
            while (count--)
                sum += *p++;
        }
        return sum;
    }
    virtual double AverageInMask (bool *pMask)
    {
		int n = 0;
        double sum = 0;
        if (mpData)
        {
            int count = mnPixels;
            T *p = mpData;
            while (count--)
			{
				if (*pMask)
				{
	                sum += *p;
					n++;
				}
				p++;
				pMask++;
			}
        }
		if (n < 1)
			return 0;
        return sum / n;
    }
    virtual bool IsAllZero(void)
    {
        if (!mpData)
			return true;

		int count = mnPixels;
		T *p = mpData;
		while (count--)
		{
			T value = *p++;
			if (value != 0)
				return false;
		}
		return true;
    }
    void ApplyThreshold (CTImage<bool> &imageAboveThreshld, T threshold)
    {
        ApplyThresholdToRaster (imageAboveThreshld, threshold, mpData, mnPixels);
    }
    void ApplyThresholdToRaster (CTImage<bool> &imageAboveThreshld, T threshold, T *pData, int count)
    {
        if (!pData || !imageAboveThreshld.mpData)
            return;
        if (mnLines != imageAboveThreshld.mnLines || mnCols != imageAboveThreshld.mnCols)
            return;

        imageAboveThreshld.Zero();

        bool *pResult = imageAboveThreshld.mpData;
        while (count--)
        {
            T data = *pData++;
            if (data >= threshold)
                *pResult = true;
            pResult++;
        }
    }
	virtual int GetYOfValueAtX(int iCol, int value, CDataRoiLineBounds *pBounds)
	{
		int midLine = mnLines / 2;
		if (!mpData)
			return midLine;
		if (iCol < 0 || iCol >= mnCols)
			return midLine;

		int minDiff = INT_MAX;
		int iBest = 0;

		int firstLine = max(1, pBounds->miFirstLine);
		int lastLine = min(mnLines - 1, pBounds->miLastLine);
		for (int iLine = firstLine; iLine <= lastLine; iLine++)
		{
			if (pBounds->mpaLines[iLine].Contains(iCol))
			{
				int lineValue = (int)mpData[iLine * mnCols + iCol];
				if (lineValue == value)
					return iLine;
				else
				{
					int diff = abs(lineValue - value);
					if (diff < minDiff)
					{
						minDiff = diff;
						iBest = iLine;
					}
				}
			}
		}
		return iBest;
	}
	virtual int GetYOfValueAtX(int iCol, int value)
	{
		int midLine = mnLines / 2;
		if (!mpData)
			return midLine;
		if (iCol < 0 || iCol >= mnCols)
			return midLine;

		int first = (int)mpData[iCol];
		int minDiff = abs(first - value);
		int iBest = 0;

		for (int iLine = 1; iLine < mnLines; iLine++)
		{
			int lineValue = (int)mpData[iLine * mnCols + iCol];
			if (lineValue == value)
				return iLine;
			else
			{
				int diff = abs(lineValue - value);
				if (diff < minDiff)
				{
					minDiff = diff;
					iBest = iLine;
				}
			}
		}
		return iBest;
	}
	virtual int GetYOfMaxAtX(int iCol)
	{
		int maxLine = mnLines / 2;
		if (!mpData)
			return maxLine;
		if (iCol < 0 || iCol >= mnCols)
			return maxLine;
		T max = mpData[iCol];
		maxLine = 0; 
		for (int iLine = 1; iLine < mnLines; iLine++)
		{
			T lineValue = mpData[iLine * mnCols + iCol];
			if (lineValue > max)
			{
				maxLine = iLine;
				max = lineValue;
			}
		}
		return maxLine;
	}
    void ApplyRangeToRaster (CTImage<bool> &imageInRange, T min, T max, T *pData, int count)
    {
        if (!pData || !imageInRange.mpData)
            return;
        if (mnLines != imageInRange.mnLines || mnCols != imageInRange.mnCols)
            return;

        imageInRange.Zero();

        bool *pResult = imageInRange.mpData;
        while (count--)
        {
            T data = *pData++;
            if (data >= min && data <= max)
                *pResult = true;
            pResult++;
        }
    }
	bool DumpLowRes(FILE *pf, int nNewCols, int nNewLines)
	{
		if ((mnCols % nNewCols) || (mnLines % nNewLines))
		{
			CMyWindows::MessBox("DumpLowRes - Bad Resolution", "Dump Error");
			return false;
		}
		if ((mnCols <= nNewCols) || (mnLines <= nNewLines))
		{
			CMyWindows::MessBox("DumpLowRes - Bad Resolution - Not Low", "Dump Error");
			return false;
		}

		int nColsToSum = (mnCols + nNewCols - 1) / nNewCols;
		int nLinesToSum = (mnLines + nNewLines - 1) / nNewLines;
		int nSummed = nColsToSum * nLinesToSum;

		T *pLine = new T[nNewCols];
		int *pSumLine = new int[nNewCols];
		T *pInLine = mpData;
		for (int iLine = 0; iLine < nNewLines; iLine++)
		{
			// First input line for bunch
			for (int iCol = 0; iCol < nNewCols; iCol++)
			{
				pSumLine[iCol] = *pInLine++;
				int count = nColsToSum - 1;
				while (count--)
					pSumLine[iCol] += *pInLine++;
			}
			int nLinesToSumCnt = nLinesToSum - 1;
			while (nLinesToSumCnt--)
			{
				for (int iCol = 0; iCol < nNewCols; iCol++)
				{
					int count = nColsToSum;
					while (count--)
						pSumLine[iCol] += *pInLine++;
				}
			}
			for (int iAvg = 0; iAvg < nNewCols; iAvg++)
				pLine[iAvg] = (T)(pSumLine[iAvg] / nSummed);

			fwrite(pLine, sizeof(T), nNewCols, pf);
		}
		
		delete[] pLine;
		delete[] pSumLine;
		return true;
	}
	virtual float InitRebm(class CDataCoordinates & dataCoo, class CRebm &rebm);
	virtual void InitRebmByThreshold(class CRebm &rebm, T threshold);
	virtual void InitRebmByThreshold(class CDataCoordinates & dataCoo, class CRebm &rebm, T threshold);
	virtual bool ExpandRebm(class CRebm &myRebm, CList<class CRun*,class CRun*> *pRuns, float thresholdFloat);
	virtual void FindEdgeNear(class CDataCoordinates &coo, FILE *pf);
	void SetByRebm(class CRebm &rebm, T value);

protected:
	bool ExpandRebmRun (CRebm &myRebm, int iLine, class CRun *pSrcRun, T threshold);
	bool CheckRunInLineSegment(int iLine, int &ioIFirst, int iAfter, T thresh, class CRebm &rebm);
	void AddRunInLine(T *pLine, int iLine, int iSeedPix, T thresh, class CRebm &rebm);
	void ExpandRebmInImage(class CRebm &rebm, float floatThreshold);

    virtual bool Allocate(int nPixels);
    virtual void Release(void);
};

#ifndef _SKIP_VALUE_IMAGE
template <typename T>
class CTValuesImage : public CTImage<T>
{
public:
	using CTImage<T>::mnLines;
	using CTImage<T>::mnCols;
	using CTImage<T>::mnPixels;
	using CTImage<T>::mpData;
	using CTImage<T>::GetLine;

	CTValuesImage(const char *zName, int nLines = 0, int nCols = 0);
    ~CTValuesImage(void);
    virtual bool FindMaxDiff(CImDiff *pDiff);
    virtual bool ComputeAbsDiff(CMyImage *pFirstImage, CMyImage *pSecondImage);
    virtual bool ComputeHighDiff(CMyImage *pFirstImage, CMyImage *pSecondImage);
    virtual double ComputeAvgAbsDiff(CMyImage *pSecondImage);
	virtual double ComputeAvgAbsDiffInRoi(CMyImage *pSecondImage, class CDataRoiLineBounds *pBounds);
    virtual bool ComputeRange(CMyImage *pImage);
    //virtual bool ComputeRange55(CMyImage *pImage);
    virtual bool ComputeMinMaxRange66(CMyImage *pImage);
    virtual bool ComputeEdge(CMyImage *pImage);
	virtual bool MaxAverageDirected3(CMyImage*);
    virtual bool Multiply(float fValue);
    virtual bool Multiply(CMyImage *pImage, float fValue);
    virtual bool Divide(CMyImage *pImage);
    virtual bool Subtract(CMyImage *pImage);
	virtual void Clip(int minValue, int maxValue);
	virtual void Clip(float minValue, float maxValue);
	virtual void MaskRadius(float *pRadiusRaster, float radius);
	bool FindPointWithMaxAmplitude(CPoint &oPoint);
	bool FindFreePointWithMaxAmplitude(unsigned short *pMap, CPoint &oPoint);

    void UpdateMinMax(T &minVal, T &maxVal, T *pLine, int n)
    {
        while (n--)
        {
            T value = *pLine++;
            if (value < minVal)
                minVal = value;
            else if (value > maxVal)
                maxVal = value;
        }
    }
    void UpdateMinMax2(T &minVal, T &maxVal, T *pLine, int n)
    {
        while (n--)
        {
            T value = *pLine;
			pLine += 2;
            if (value < minVal)
                minVal = value;
            else if (value > maxVal)
                maxVal = value;
        }
    }
	void GetLineMin3(T *pMin3, T *pLine, int len)
	{
		*pMin3++ = min(pLine[0], pLine[1]);
		for (int iCol = 1; iCol < len - 1; iCol++)
		{
			T m = pLine[iCol - 1];
			T m1 = pLine[iCol];
			T m2 = pLine[iCol+1];
			if (m1 < m2)
			{
				if (m1 < m)
					m = m1;
			}
			else
			{
				if (m2 < m)
					m = m2;
			}
			*pMin3++ = m;
		}
		*pMin3++ = min(pLine[len-2], pLine[len-1]);
    }
	void GetLineMax3(T *pMax3, T *pLine, int len)
	{
		*pMax3++ = max(pLine[0], pLine[1]);
		for (int iCol = 1; iCol < len - 1; iCol++)
		{
			T m = pLine[iCol - 1];
			T m1 = pLine[iCol];
			T m2 = pLine[iCol+1];
			if (m1 > m2)
			{
				if (m1 > m)
					m = m1;
			}
			else
			{
				if (m2 > m)
					m = m2;
			}
			*pMax3++ = m;
		}
		*pMax3++ = max(pLine[len-2], pLine[len-1]);
    }
	void GetQuartMinMax(T *pQMin, T *pQMax, T *pImageLine)
	{
		T *pNextLine = pImageLine + mnCols;
		int half = mnCols / 2;
		for (int i = 0; i < half; i++)
		{
			T lowVal = *pImageLine++;
			T highVal = *pImageLine++;
			if (lowVal > highVal)
			{
				T tmp = lowVal;
				lowVal = highVal;
				highVal = tmp;
			}
			T try1 = *pNextLine++;
			T try2 = *pNextLine++;
			if (try1 < try2)
			{
				if (try1 < lowVal)
					lowVal = try1;
				if (try2 > highVal)
					highVal = try2;
			}
			else
			{
				if (try2 < lowVal)
					lowVal = try2;
				if (try1 > highVal)
					highVal = try1;
			}
			*pQMin++ = lowVal;
			*pQMax++ = highVal;
		}
	}
	template <typename S>
    void ComputeDiff(CTValuesImage<S> *pFirstImage, CTValuesImage<S> *pSecondImage)
	{
		for (int iLine = 0; iLine < mnLines; iLine++)
		{
			int lineOffset = iLine * mnCols;
			T *pLine = mpData + lineOffset;
			S *pFirstLine = pFirstImage->mpData + lineOffset;
			S *pSecondLine = pSecondImage->mpData + lineOffset;

			for (int iCol = 0; iCol < mnCols; iCol++)
			{
				*pLine++ = *pFirstLine++ - *pSecondLine++;
			}
		}
	}
};
#endif // ifndef _SKIP_VALUE_IMAGE

template<>
void AFX_EXT_CLASS CTImage<S_RGB>::GetNearestLine (S_RGB *pWLine, int dataLineLen, class CFloatCoordinates wantedStart);

//void CTImage<S_RGB>::GetNearestLine (S_RGB *pWLine, int dataLineLen, class CFloatCoordinates wantedStart);

class CBoolImagePointer
{
public:
	CBoolImagePointer(CTImage<bool> *pImage)
		: mpImage(pImage)
	{
	}
	CTImage<bool> *mpImage;
};

#ifndef __TIMAGE_CPP__
#include "TImage.cpp"
#endif
