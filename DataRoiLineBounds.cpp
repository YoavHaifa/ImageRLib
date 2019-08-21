#include "StdAfx.h"
#include "DataRoiLineBounds.h"
#include "DataRoi.h"
#include "TImage.h"

CDataRoiLineBounds::CDataRoiLineBounds(void)
: CDependant("DataRoiLineBounds")
, mpaLines(NULL)
, miFirstLine(0)
, miLastLine(0)
, mnLines(0)
, mnCols(0)
, mnArea(0)
{
}

CDataRoiLineBounds::~CDataRoiLineBounds(void)
{
}
void CDataRoiLineBounds::Init(int nLines, int nCols, bool * pMask)
{
	if (!ShouldUpdate())
		return;

	DoInit(nLines, nCols, pMask);
}
void CDataRoiLineBounds::DoInit(int nLines, int nCols, bool * pMask)
{
	if (mpaLines)
	{
		if (nLines != mnLines)
		{
			delete mpaLines;
			mpaLines = NULL;
		}
	}
	mnLines = nLines;
	mnCols = nCols;

	mnArea = 0;
    miFirstLine = nLines;
	miLastLine = 0;

	if (!mpaLines)
	    mpaLines = new SLineInfo[mnLines];
    memset (mpaLines, 0, mnLines * sizeof(mpaLines[0]));

    // Find first and last line
    for (int iLine = 0; iLine < mnLines; iLine++)
    {
        bool *pLine = pMask + iLine * mnCols;
        int nInLine = 0;
        for (int iCol = 0; iCol < mnCols; iCol++)
        {
            if (pLine[iCol])
            {
                if (iLine < miFirstLine)
                    miFirstLine = iLine;
                miLastLine = iLine;
                if (!nInLine++)
                    mpaLines[iLine].miFirstCol = iCol;
                mpaLines[iLine].miLastCol = iCol;
                mnArea++;
            }
        }
    }
	OnChange();
}
void CDataRoiLineBounds::Init(int nLines, int nCols, class CDataRoi &roi)
{
	if (!ShouldUpdate())
		return;

	CTImage<bool> dataMask ("RoiMaskForBounds");
	dataMask.SetSize(nLines, nCols);
	roi.SetDataMask(dataMask);
	Init(nLines, nCols, dataMask.GetData());
}
void CDataRoiLineBounds::Init(CMyImage &image, CDataRoi &roi)
{
	Init(image.GetNLines(), image.GetNCols(), roi);
}
void CDataRoiLineBounds::Print(FILE *pf)
{
	if (!pf)
		return;

	CNamedObject::Print(pf);
	fprintf (pf, "<CDataRoiLineBounds::Print> mnArea %d lines [%d - %d]\n", 
		mnArea, miFirstLine, miLastLine);

	int iMid = (miFirstLine + miLastLine) / 2;
	for (int iLine = miFirstLine; iLine <= miLastLine; iLine++)
	{
		if ((iLine < miFirstLine + 3) || (iLine == iMid) || (iLine > miLastLine - 3))
			fprintf (pf, "%3d:  [%3d - %3d]\n", iLine, mpaLines[iLine].miFirstCol, mpaLines[iLine].miLastCol);
	}
}