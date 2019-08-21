#include "StdAfx.h"

#define __TIMAGE_CPP__
#include "TImage.h"
#include "..\yUtils\DynamicTimer.h"
#include "DataCoordinates.h"

bool CTValuesImage<unsigned int>::ComputeEdge(CMyImage *pImage)
{
	static CEventTracer EvTracer ("ComputeEdge_abs_uint");
	CDynamicTimer DynTimer (&EvTracer);

    CTValuesImage<unsigned int> *pTOther = (CTValuesImage<unsigned int> *)pImage;
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        int lineOffset = iLine * mnCols;
        unsigned int *pLine = mpData + lineOffset;
        unsigned int *pOtherLine = pTOther->mpData + lineOffset;
        unsigned int *pPrev = (iLine > 0) ? pOtherLine - mnCols : pOtherLine;
        unsigned int *pNext = (iLine < mnLines-1) ? pOtherLine + mnCols : pOtherLine;

        *pLine++ = 0;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
			int diff = pOtherLine[2] - *pOtherLine;
			int maxEdge = abs(diff)*3; // Horizontal Derivation

			diff = pPrev[1] - pNext[1];
			int vertDeriv = abs(diff)*3;
			if (vertDeriv > maxEdge)
				maxEdge = vertDeriv;

			diff = pPrev[2] - pNext[0];
			int ascendDeriv = abs(diff)*2;
			if (ascendDeriv > maxEdge)
				maxEdge = ascendDeriv;

			diff = pPrev[0] - pNext[2];
			int descendDeriv = abs(diff)*2;
			if (descendDeriv > maxEdge)
				maxEdge = descendDeriv;

            pOtherLine++;
            pNext++;
			pPrev++;

            *pLine++ = (unsigned int)maxEdge;
        }
        *pLine = 0;
    }
    return true;
}

void CTImage<S_RGB>::GetNearestLine (S_RGB *pWLine, int dataLineLen, class CFloatCoordinates wantedStart)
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
        *pWLine++ = *pLine++;
}

