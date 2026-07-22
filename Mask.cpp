#include "StdAfx.h"
#include "Mask.h"
#include "..\yUtils\MyWindows.h"

CMask::CMask(int nLines, int nCols)
: mnLines(nLines)
, mnCols(nCols)
, mnPixels(nLines * nCols)
, mpMask(NULL)
{
	mpMask = new unsigned char [mnPixels];
}

CMask::~CMask(void)
{
	if (mpMask)
		delete[] mpMask;
}

void CMask::Zero()
{
	memset(mpMask, 0, mnPixels*sizeof(mpMask[0]));
}

// Reports an explicit, always-on error (not just in debug builds) if
// srcMask isn't the same size as *this*, so a mismatch is a visible failure
// rather than silent out-of-bounds reads/writes in release builds.
// Returns true if the sizes match and it's safe to proceed.
bool CMask::CheckSameSize(const CMask &srcMask) const
{
	if (mnLines == srcMask.mnLines && mnCols == srcMask.mnCols)
		return true;

	char zBuf[128];
	sprintf_s(zBuf, "<CMask> size mismatch: this %dx%d vs source %dx%d",
		mnLines, mnCols, srcMask.mnLines, srcMask.mnCols);
	CMyWindows::MessBox(zBuf, "SW Error");
	return false;
}

// Treats any pixel outside the [0, mnLines) x [0, mnCols) raster as
// background (false), so callers don't need to bounds-check before asking
// about a neighbor near the border.
bool CMask::IsForeground(const unsigned char *pMask, int iLine, int iCol) const
{
	if (iLine < 0 || iLine >= mnLines || iCol < 0 || iCol >= mnCols)
		return false;

	return pMask[iLine * mnCols + iCol] != 0;
}

// For every pixel, look at its 3x3 neighborhood in srcMask (itself + 8
// neighbors). If ANY of those 9 pixels is foreground, the corresponding
// pixel in *this* becomes foreground - this is what "grows" foreground
// regions by one pixel in every direction per call.
void CMask::Dilate(const CMask &srcMask)
{
	if (!CheckSameSize(srcMask))
		return;

	const unsigned char *pSrcMask = srcMask.GetMaskRaster();

	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		for (int iCol = 0; iCol < mnCols; iCol++)
		{
			bool bForeground = false;

			for (int dLine = -1; dLine <= 1 && !bForeground; dLine++)
			{
				for (int dCol = -1; dCol <= 1 && !bForeground; dCol++)
				{
					if (IsForeground(pSrcMask, iLine + dLine, iCol + dCol))
						bForeground = true;
				}
			}

			mpMask[iLine * mnCols + iCol] = bForeground ? 1 : 0;
		}
	}
}

// For every pixel, look at its 3x3 neighborhood in srcMask (itself + 8
// neighbors). The corresponding pixel in *this* stays foreground only if
// ALL 9 of those pixels are foreground - this "shrinks" foreground regions
// by one pixel in every direction per call, and removes anything thinner
// than the kernel entirely (e.g. single-pixel-wide specks or lines).
void CMask::Erode(const CMask& srcMask, int kernelSide)
{
	if (!CheckSameSize(srcMask))
		return;

	const unsigned char* pSrcMask = srcMask.GetMaskRaster();

	for (int iLine = 0; iLine < mnLines; iLine++)
	{
		for (int iCol = 0; iCol < mnCols; iCol++)
		{
			bool bForeground = true;

			for (int dLine = -kernelSide; dLine <= kernelSide && bForeground; dLine++)
			{
				for (int dCol = -kernelSide; dCol <= kernelSide && bForeground; dCol++)
				{
					if (!IsForeground(pSrcMask, iLine + dLine, iCol + dCol))
						bForeground = false;
				}
			}

			mpMask[iLine * mnCols + iCol] = bForeground ? 1 : 0;
		}
	}
}
void CMask::FastErode(const CMask& srcMask, int kernelSide)
{
	if (!CheckSameSize(srcMask))
		return;

	Zero();

	const unsigned char* pSrcMask = srcMask.GetMaskRaster();
	int nInSegment = kernelSide * 2 + 1;

	for (int iLine = kernelSide; iLine < mnLines - kernelSide; iLine++)
	{
		for (int iCol = kernelSide; iCol < mnCols - kernelSide; iCol++)
		{
			bool bForeground = true;

			for (int dLine = -kernelSide; dLine <= kernelSide && bForeground; dLine++)
			{
				int iColStart = iCol - kernelSide;
				const unsigned char* pSrcLineSegment = pSrcMask + (iLine + dLine) * mnCols + iColStart;
				for (int iCheck = 0; iCheck < nInSegment ; iCheck++)
				{

					if (!pSrcLineSegment[iCheck])
					{
						bForeground = false;
						break;
					}
				}
			}

			mpMask[iLine * mnCols + iCol] = bForeground ? 1 : 0;
		}
	}
}
