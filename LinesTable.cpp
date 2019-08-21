#include "StdAfx.h"
#include "LinesTable.h"
#include "..\yUtils\XMLParse.h"
#include "GraphicElement.h"

CLinesTable::CLinesTable(CXMLParseNode *pLinesTableNode)
: mnLines(0)
, miFirstLine(0)
, miLastLine(-1)
, mpLines(NULL)
, mnAllocated(0)
, miCurrentLine(0)
{
	if (!pLinesTableNode)
		return;
	
	int nLines;
	pLinesTableNode->GetValue("n_lines",nLines);
	pLinesTableNode->GetValue("i_first_line",miFirstLine);
	pLinesTableNode->GetValue("i_last_line",miLastLine);
	if (nLines < 1)
		return;
	SetNLines(nLines);

	CXMLParseNode *pLineNode = pLinesTableNode->GetDFS("line");
	int iParse = miFirstLine;
	while (pLineNode && iParse < mnLines)
	{
		bool bGet = pLineNode->GetValue("first_x",mpLines[iParse].miFirstPixel);
		bGet &= pLineNode->GetValue("last_x",mpLines[iParse].miLastPixel);
		if (bGet && mpLines[iParse].miLastPixel >= mpLines[iParse].miFirstPixel)
			mpLines[iParse].mbValid = true;

		pLineNode = pLinesTableNode->GetNextDFS("line", &pLineNode);
		iParse++;
	}
}

CLinesTable::~CLinesTable(void)
{
    if (mpLines)
        delete mpLines;
}
void CLinesTable::Clean(void)
{
	if (mpLines && mnLines > 0)
	    memset (mpLines, 0, mnLines*sizeof(mpLines[0]));
}
void CLinesTable::SetNLines(int nLines)
{
    if (mnLines != nLines)
    {
        if (nLines > mnAllocated)
        {
            if (mpLines)
                delete mpLines;
            mpLines = new SLine [nLines];
            mnAllocated = nLines;
        }
        mnLines = nLines;
    }
	Clean();
}
void CLinesTable::AdjustToGE(int nLines, class CGraphicElement *pGE)
{
	SetNLines(nLines);
	miFirstLine = 0;
	miLastLine = -1;

	POSITION pos = pGE->GetHeadPos();
	while (pos)
	{
		CDataCoordinates *pCoo = pGE->GetNext(pos);
		int y = (int)(pCoo->fy + 0.5f);
		if (y >= 0 && y < mnLines)
		{
			short x = (short)(pCoo->fx + 0.5f);
			if (miLastLine < 0)
			{
				miFirstLine = y;
				miLastLine = y;
			}
			else
			{
				if (y < miFirstLine)
					miFirstLine = y;
				else if (y > miLastLine)
					miLastLine = y;
			}
			if (mpLines[y].mbValid)
			{
				if (x < mpLines[y].miFirstPixel)
					mpLines[y].miFirstPixel = x;
				else if (x > mpLines[y].miLastPixel)
					mpLines[y].miLastPixel = x;
			}
			else
			{
				mpLines[y].mbValid = true;
				mpLines[y].miFirstPixel = x;
				mpLines[y].miLastPixel = x;
			}
		}
	}


}
bool CLinesTable::StartLoop(void)
{
    if (miFirstLine > miLastLine)
        return false;
    miCurrentLine = miFirstLine - 1;
    return true;
}
bool CLinesTable::GetNextValidLine(int &onPixels, int *opiFirstPixel, int *poiLine)
{
    miCurrentLine++;
    while (miCurrentLine <= miLastLine && !mpLines[miCurrentLine].mbValid)
        miCurrentLine++;
    if (miCurrentLine <= miLastLine)
    {
        onPixels = mpLines[miCurrentLine].miLastPixel - mpLines[miCurrentLine].miFirstPixel + 1;
        if (opiFirstPixel)
            *opiFirstPixel = mpLines[miCurrentLine].miFirstPixel;
        if (poiLine)
            *poiLine = miCurrentLine;
        return true;
    }
    return false;
}
bool CLinesTable::GetXRange (int &oMinX, int &oMaxX)
{
	if (mnLines < 1)
		return false;
    if (miFirstLine > miLastLine)
        return false;
	oMinX = mpLines[miFirstLine].miFirstPixel;
	oMaxX = mpLines[miFirstLine].miLastPixel;

	for (int iLine = miFirstLine + 1; iLine <= miLastLine; iLine++)
	{
		if (oMinX > mpLines[iLine].miFirstPixel)
			oMinX = mpLines[iLine].miFirstPixel;
		if (oMaxX < mpLines[iLine].miLastPixel)
			oMaxX = mpLines[iLine].miLastPixel;
	}
	return true;
}
bool CLinesTable::GetYRange (int &oMinY, int &oMaxY)
{
	if (mnLines < 1)
		return false;
	oMinY = miFirstLine;
	oMaxY = miLastLine;
	return true;
}
void CLinesTable::Print(const char *zDesc, FILE *pf)
{
	CLogFile log;
	if (!pf)
	{
		static int count = 0;
		count++;
		char zBuf[128];
		sprintf_s(zBuf,sizeof(zBuf),"LineTable_%d", count);
		log.Open(zBuf);
		pf = log.mpf;
	}
	if (!pf)
		return;
	if (zDesc)
		fprintf (pf, "%s\n\n", zDesc);

	fprintf (pf, "mnLines %d\n", mnLines);
	fprintf (pf, "Lines %d - %d\n\n", miFirstLine, miLastLine);

	for (int i = miFirstLine; i <= miLastLine; i++)
	{
		fprintf (pf, "%4d:  %4d - %4d", i, mpLines[i].miFirstPixel, mpLines[i].miLastPixel);
		if (!mpLines[i].mbValid)
			fprintf (pf, "NOT VALID");
		fprintf (pf, "\n");
	}
}
