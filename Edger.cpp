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
//	Design of Edger class - for fast edge computations
//  1)  Compute sum of line-segments in buffer, to save computations
//	2)  Sum of next line segment is computed by +Next -Prev, so that computational
//		complexity is almost independant of environment size
//
//------------------------------------------------------------------------------

// Constructs an Edger for a raster of nLines x nCols. Allocates exactly one
// of the two scratch sum buffers (float or int) depending on bFloat, since
// a given instance only ever processes one pixel type family. Also opens an
// optional debug log ("Edger.log" style file via FOpenLogFile) that a few
// methods below write brief diagnostic info into.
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
}

// Releases whichever scratch buffer was allocated in the constructor, and
// closes the debug log file if one was opened.
//
// NOTE (worth knowing if you touch this): these are `delete`, not
// `delete[]`, even though the buffers were allocated with `new[]` above.
// That's a mismatch (undefined behavior, same class of bug found elsewhere
// in HostSimulator) - flagging it here rather than silently "fixing" it,
// since you said you want comments only, not behavior changes.
CEdger::~CEdger(void)
{
	if (mpSumLinesInt)
		delete[] mpSumLinesInt;
	if (mpSumLinesFloat)
		delete[] mpSumLinesFloat;

	if (mpfLog)
	{
		fprintf (mpfLog, "\n<~CEdger>\n");
		fclose (mpfLog);		
	}
}

// True if this Edger instance was built for exactly this raster size.
// Lets callers detect a stale Edger before reusing it on a different-sized
// raster.
bool CEdger::CheckSize(int nLines, int nCols)
{
	return (nLines == mnLines) && (nCols == mnCols);
}

// Combines a pixel's original value with its local environment sum into the
// final edge-filtered value:
//   result = src * mSrcWeight  -  (sum / nSummed)
// i.e. the weighted pixel minus the average of its surrounding rectangle.
template<typename T, typename S>
T CEdger::ComputeResultValue(T src, S sum, int nSummed)
{
	return (T)(src * mSrcWeight - (float)sum / nSummed);
}

// Explicit template instantiations: ComputeEdge is only ever needed for
// these two concrete (pixel type, sum type) pairs, so both variants are
// explicitly instantiated here so callers in other translation units can
// link against them.
template
void AFX_EXT_CLASS CEdger::ComputeEdge (float *pEdgeRaster, const float *pImageRaster, float *pSumLines, 
						  int nLinesInEnv, int nColsInEnv);

template
void AFX_EXT_CLASS CEdger::ComputeEdge (short *pEdgeRaster, const short *pImageRaster, int *pSumLines, 
						  int nLinesInEnv, int nColsInEnv);

// Top-level driver for the edge computation. Runs a couple of sanity
// checks (odd environment size, environment not bigger than the raster),
// then performs the two-pass algorithm:
//   1) SumLines - build per-line horizontal running sums into pSumLines
//   2) SumCols  - turn those into full 2D rectangle sums per pixel, and
//                 convert each to an edge value via ComputeResultValue
// The static `count` + logging block below simply throttles debug logging
// to the first few calls, to avoid flooding the log file on every frame.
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
	// The environment must be an odd number of lines/cols so that it has
	// a well-defined center pixel (equal number of neighbors on each side).
	if ((nLinesInEnv % 2 == 0) || (nColsInEnv % 2 == 0))
		CMyWindows::MessBox("<CEdger> number of lines/cols in env should be odd", "SW Error");
	// The environment can't be as large as (or larger than) the whole
	// raster height - there'd be no valid rectangle to average.
	if (nLinesInEnv >= mnLines)
	{
		char zBuf[128];
		sprintf_s(zBuf,"<CEdger> number of lines in env %d >= %d raster", nLinesInEnv, mnLines);
		CMyWindows::MessBox(zBuf, "SW Error");
		if (mnLines < 3)
			return;
	}

	// Pass 1: per-line horizontal running sums.
	if (!SumLines(pImageRaster, pSumLines, nColsInEnv))
		return;
	// Pass 2: combine line sums vertically into rectangle sums, and
	// produce the final edge raster.
	SumCols(pImageRaster, pEdgeRaster, pSumLines, nLinesInEnv, nColsInEnv);
}

// Pass 2 of the algorithm. For each column, walks down the raster
// accumulating pSumLines values (each already a horizontal line-sum from
// SumLines) over a vertical window of nLinesInEnv lines, using the
// "add new line entering the window, subtract old line leaving it" trick
// so the cost per pixel doesn't depend on the environment size. The
// resulting rectangle sum is converted into an edge value for pEdgeRaster
// via ComputeResultValue.
//
// Near the top/bottom of the raster the window can't be centered (not
// enough lines above/below yet), so nLinesSummed/nColsSummed are adjusted
// and the loop is split into four stages per column:
//   1) first line              - window still growing from the top edge
//   2) lines with more env     - window keeps growing until full size
//   3) lines with full env     - steady-state, full nLinesInEnv window
//   4) lines with less env     - window shrinking near the bottom edge
// The same left/right clipping is handled per-column via nColsSummed,
// which was already adjusted for edge columns back in SumLines.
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
		// How many columns actually contributed to this column's
		// horizontal sum (fewer near the left/right raster edges).
		int nColsSummed = nColsInEnv;
		if (iCol < nColsOnEachSide)
			nColsSummed = iCol + nColsOnEachSide + 1;
		else if (iCol + nColsOnEachSide >= mnCols)
			nColsSummed = (mnCols - iCol) + nColsOnEachSide;

		S *pAddSum = pSumLines + iCol;   // walks forward, adding lines into the window
		S *pSubSum = pAddSum;            // trails behind, subtracting lines that leave the window
		T *pEdge = pEdgeRaster + iCol;
		const T *pSrcLine = pImageRaster + iCol;

		// --- Stage 1: first line of the column ---
		// Window starts centered at line 0 but clipped to the top edge,
		// so it only grows downward (no lines above to include yet).
		int nLinesSummed = nLinesOnEachSide + 1;
		S sum = *pAddSum;
		int iAddLine = 1;
		for (; iAddLine <= nLinesOnEachSide; iAddLine++)
		{
			pAddSum += mnCols;
			sum += *pAddSum;
		}
		*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);

		// --- Stage 2: lines where the window is still growing ---
		// (top edge no longer clips the window's start, but it hasn't
		// reached full nLinesInEnv width yet)
		for (; iAddLine < nLinesInEnv && iAddLine < mnLines; iAddLine++)
		{
			pAddSum += mnCols;
			pEdge += mnCols;
			pSrcLine += mnCols;
			sum += *pAddSum;
			nLinesSummed++;
			*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);
		}

		// --- Stage 3: steady state, full-size sliding window ---
		// Each step adds the new line entering the window and removes
		// the oldest line leaving it - constant-time update regardless
		// of nLinesInEnv.
		for (; iAddLine < mnLines; iAddLine++)
		{
			pAddSum += mnCols;
			pEdge += mnCols;
			pSrcLine += mnCols;
			sum += *pAddSum - *pSubSum;
			pSubSum += mnCols;
			*pEdge = ComputeResultValue(*pSrcLine, sum, nColsSummed * nLinesSummed);
		}

		// --- Stage 4: window shrinking near the bottom edge ---
		// No more lines to add (raster end reached), so only subtract
		// the trailing lines as the window shrinks.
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

// Pass 1 of the algorithm. For each raster line independently, computes a
// running horizontal sum over a window of nColsInEnv pixels and writes one
// sum per pixel into pSumLines (same layout as pImageRaster). Uses the same
// "add new / subtract old" sliding-window trick as SumCols, just along a
// single row instead of down a column.
//
// The four stages per line mirror those in SumCols, but horizontally:
//   1) first pixel        - window starts growing from the left edge
//   2) growing segments    - window keeps growing until full size
//   3) middle              - steady-state, full nColsInEnv window
//   4) shorter at the end  - window shrinking near the right edge
// Always returns true; the bool return type exists for symmetry with the
// rest of the API / to allow a future failure path.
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

		// --- Stage 1: first pixel in the line ---
		// Window clipped to the left edge, so it only grows rightward.
		S sum = pSrcLine[0];
		int iAdd = 1;
		for (; iAdd <= nColsOnEachSide; iAdd++)
			sum += pSrcLine[iAdd];
		pSumLine[0] = sum;

		// --- Stage 2: window still growing towards full size ---
		int iSum = 1;
		for (; iAdd < nColsInEnv; iAdd++)
		{
			sum += pSrcLine[iAdd];
			pSumLine[iSum++] = sum;
		}

		// --- Stage 3: steady state, full-size sliding window ---
		// Each step adds the pixel entering the window on the right and
		// removes the one leaving it on the left.
		for (; iAdd < mnCols; iAdd++)
		{
			sum -= pSrcLine[iAdd - nColsInEnv];
			sum += pSrcLine[iAdd];
			pSumLine[iSum++] = sum;
		}

		// --- Stage 4: window shrinking near the right edge ---
		// No more pixels to add (end of line reached), only subtract
		// the trailing ones as the window shrinks.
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
