#include "StdAfx.h"
#include "Mipper.h"
#include "DataRoiLineBounds.h"

CMipper::CMipper(int nImageLines, int nImagePixels)
: mnImageLines(nImageLines)
, mnImagePixels(nImagePixels)
, mpDebugRaster(NULL)
{
}
CMipper::~CMipper(void)
{
}
void CMipper::ProjectImage(unsigned short * pImage, unsigned short * pMipLine)
{
    for (int iImLine = 0; iImLine < mnImageLines; iImLine++)
    {
        for (int iPix = 0; iPix < mnImagePixels; iPix++)
        {
            unsigned short value = *pImage++;
            if (value > pMipLine[iPix])
                pMipLine[iPix] = value;
        }
    }
}
void CMipper::ProjectImageInRoi(unsigned short * pImage, unsigned short * pMipLine, 
								CDataRoiLineBounds *pBounds)
{
    for (int iImLine = pBounds->miFirstLine; iImLine <= pBounds->miLastLine; iImLine++)
    {
		int iFirstCol = pBounds->mpaLines[iImLine].miFirstCol;
		int nCols = pBounds->mpaLines[iImLine].miLastCol - iFirstCol + 1;

		unsigned short * pImageLine = pImage + iImLine * mnImagePixels + iFirstCol;
		unsigned short * pMipLineSegment = pMipLine + iFirstCol;
		int iCol = iFirstCol;

        while (nCols--)
        {
            unsigned short value = *pImageLine++;
            if (value > *pMipLineSegment)
                *pMipLineSegment = value;
			pMipLineSegment++;
			if (mpDebugRaster)
				mpDebugRaster[iImLine*mnImagePixels+iCol] = value;
			iCol++;
        }
    }
}
