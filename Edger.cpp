#include "StdAfx.h"
#include "Edger.h"
#include "..\yUtils\MyWindows.h"

//------------------------------------------------------------------------------
//	Mathematical Definition of Edger Algorithm
//	Outline
//  1) Compute environment of each pixel as average in N*M rectangle
//  2) Edge value is Pixel - environment
//	3) Final value is weighting Pixel and Edge values
//	Technical Details
//	1) Near edges of raster, environment is smaller
//  2) 
//------------------------------------------------------------------------------
//	Design of Edger calss - for fast edge computations
//  1)  Compute sum of line-segments in buffer, to save computations
//	2)  Sum of next line segment is computed by +Next -Prev, so that computational
//		complexity is almost independant of environment size
//
//------------------------------------------------------------------------------

CEdger::CEdger(int nLines, int nCols, bool bFloat)
: CNamedObject("Edger")
, mnLines(nLines)
, mnCols(nCols)
, mbFloat(bFloat)
, mpSumLinesInt(NULL)
, mpSumLinesFloat(NULL)
, mpfLog(NULL)
, mSrcWeight(1.05f)
{
	mpfLog = CMyWindows::FOpenLogFile("Edger");

	if (mbFloat)
		mpSumLinesFloat = new float [nLines * nCols];
	else
		mpSumLinesInt = new int [nLines * nCols];

	if (mpfLog)
	{
		fprintf (mpfLog, "nLines      %d\n", nLines);
		fprintf (mpfLog, "nCols       %d\n", nCols);
		fprintf (mpfLog, "\n");
		fflush (mpfLog);
	}
	//Verify("CEdger::CEdger");
}

CEdger::~CEdger(void)
{
	if (mpSumLinesInt)
		delete mpSumLinesInt;
	if (mpSumLinesFloat)
		delete mpSumLinesFloat;

	if (mpfLog)
	{
		fprintf (mpfLog, "\n<~CEdger>\n");
		fclose (mpfLog);		
	}
}
bool CEdger::CheckSize(int nLines, int nCols)
{
	return (nLines == mnLines) && (nCols == mnCols);
}
template<typename T, typename S>
T CEdger::ComputeResultValue(T src, S sum, int nSummed)
{
	return (T)(src * mSrcWeight - (float)sum / nSummed);
}

template
void AFX_EXT_CLASS CEdger::ComputeEdge (float *pEdgeRaster, const float *pImageRaster, float *pSumLines, 
						  int nLinesInEnv, int nColsInEnv);

template
void AFX_EXT_CLASS CEdger::ComputeEdge (short *pEdgeRaster, const short *pImageRaster, int *pSumLines, 
						  int nLinesInEnv, int nColsInEnv);

template<typename T, typename S>
void AFX_EXT_CLASS CEdger::ComputeEdge (T *pEdgeRaster, const T *pImageRaster, S *pSumLines, int nLinesInEnv, int nColsInEnv)
{
	//if (!Verify("CEdger::ComputeEdge"))
	//	return;
	static int count = 0;
	count++;
	if (mpfLog && count < 10)
	{
		fprintf (mpfLog, "<ComputeEdge>\n");
		fprintf (mpfLog, "nLinesInEnv %d / %d\n", nLinesInEnv, mnLines);
		fprintf (mpfLog, "nColsInEnv  %d / %d\n", nColsInEnv, mnCols);
		fprintf (mpfLog, "\n");
		fflush (mpfLog);
	}
	if ((nLinesInEnv % 2 == 0) || (nColsInEnv % 2 == 0))
		CMyWindows::MessBox("<CEdger> number of lines/cols in env should be odd", "SW Error");
	if (nLinesInEnv >= mnLines)
	{
		char zBuf[128];
		sprintf_s(zBuf,"<CEdger> number of lines in env %d >= %d raster", nLinesInEnv, mnLines);
		CMyWindows::MessBox(zBuf, "SW Error");
		if (mnLines < 3)
			return;
	}

	if (!SumLines(pImageRaster, pSumLines, nColsInEnv))
		return;
	SumCols(pImageRaster, pEdgeRaster, pSumLines, nLinesInEnv, nColsInEnv);
}
template<typename T, typename S>
void CEdger::SumCols(const T *pImageRaster, T *pEdgeRaster, S *pSumLines, int nLinesInEnv, int nColsInEnv)
{
	if (mpfLog)
	{
		fprintf (mpfLog, "\n<SumCols> pEdgeRaster %p\n", pEdgeRaster);
		fflush(mpfLog);
	}
	int nColsOnEachSide = nColsInEnv / 2;
	int nLinesOnEachSide = nLinesInEnv / 2;
	for (int iCol = 0; iCol < mnCols; iCol++)
	{
		if (mpfLog)
		{
			fprintf (mpfLog, "iCol %d\n", iCol);
			fflush(mpfLog);
		}
		int nColsSummed = nColsInEnv;
		if (iCol < nColsOnEachSide)
			nColsSummed = iCol + nColsOnEachSide + 1;
		else if (iCol + nColsOnEachSide >= mnCols)
			nColsSummed = (mnCols - iCol) + nColsOnEachSide;

		S *pAddSum = pSumLines + iCol;
		S *pSubSum = pAddSum;
		T *pEdge = pEdgeRaster + iCol;
		const T *pSrcLine = pImageRaster + iCol;

		// Compute first line
		int nLinesSummed = nLinesOnEachSide + 1;
		S sum = *pAddSum;
		int iAddLine = 1;
		for (; iAddLine <= nLinesOnEachSide; iAddLine++)
		{
			pAddSum += mnCols;
			sum += *pAddSum;
		}
		*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);

		// Compute lines with more environment
		for (; iAddLine < nLinesInEnv && iAddLine < mnLines; iAddLine++)
		{
			pAddSum += mnCols;
			pEdge += mnCols;
			pSrcLine += mnCols;
			sum += *pAddSum;
			nLinesSummed++;
			*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);
		}

		// Compute lines with full environment
		for (; iAddLine < mnLines; iAddLine++)
		{
			pAddSum += mnCols;
			pEdge += mnCols;
			pSrcLine += mnCols;
			sum += *pAddSum - *pSubSum;
			pSubSum += mnCols;
			*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);
		}

		// Compute lines with less environment
		int iResult = mnLines - nLinesOnEachSide;
		for (; iResult < mnLines; iResult++)
		{
			pEdge += mnCols;
			pSrcLine += mnCols;
			sum -= *pSubSum;
			pSubSum += mnCols;
			nLinesSummed--;
			*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);
		}
	}
}
template<typename T, typename S>
bool CEdger::SumLines(const T *pImageRaster, S *pSumLines, int nColsInEnv)
{
	//if (!Verify("CEdger::SumLines"))
	//	return false;

	// Compute partial sums for all lines
	int nColsOnEachSide = nColsInEnv / 2;
	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		int offset = iLine * mnCols;
		const T *pSrcLine = pImageRaster + offset;
		S *pSumLine = pSumLines + offset;

		// Sum for first pixel
		S sum = pSrcLine[0];
		int iAdd = 1;
		for (; iAdd <= nColsOnEachSide; iAdd++)
			sum += pSrcLine[iAdd];
		pSumLine[0] = sum;

		// Sum first variable length segments
		int iSum = 1;
		for (; iAdd < nColsInEnv; iAdd++)
		{
			sum += pSrcLine[iAdd];
			pSumLine[iSum++] = sum;
		}

		// Sum Middle
		for (; iAdd < mnCols; iAdd++)
		{
			sum -= pSrcLine[iAdd - nColsInEnv];
			sum += pSrcLine[iAdd];
			pSumLine[iSum++] = sum;
		}

		// Shorter sums at end
		for (; iSum < mnCols; iAdd++)
		{
			sum -= pSrcLine[iAdd - nColsInEnv];
			pSumLine[iSum++] = sum;
		}
	}
	return true;
}
/*
bool CEdger::Verify(const char * zText)
{
	static int count = 0;
	count++;
	static FILE *upf = NULL;
	if (!upf)
		upf = CMyWindows::FOpenLogFile("Edger_Verify");
	if (upf)
	{
		fprintf (upf, "%3d: %p %p  %s\n", count, this, mpfLog, zText);
		fflush(upf);
	}
	size_t n = (size_t)mpfLog;
	if (mnLines < 3 || mnCols < 11 || (n > 0 && n < 0x10000))
	{
		char zBuf[128];
		sprintf_s(zBuf, "<%s> Edger is corrupt (nLines %d nCols %d)", zText, mnLines, mnCols);
		if (upf)
		{
			fprintf (upf, "<ERROR> %s\n", zBuf);
			fflush(upf);
		}
		CMyWindows::MessBox(zBuf, "SW Error");
		return false;
	}
	return true;
}
*/