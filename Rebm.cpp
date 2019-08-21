#include "StdAfx.h"
#include "Rebm.h"
#include "..\yUtils\LogFile.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\MyWindows.h"
#include "TImage.h"

CList<CRun*,CRun*> CRebm::umRunsToCheck;

//===================================================================

void CRun::Print (FILE *pf)
{
	fprintf (pf, "  [%d - %d]", miFirst, miFirst + mn - 1);
}

//===================================================================

CRun * CLineRuns::AddRun(int iFirst, int n, int iLine)
{
	bool bDeb = false;
	if (iFirst == 152 && n == 16)
		bDeb = true;

	CRun *pNewRun= new CRun(iFirst, n, iLine);
	if (!mpFirst)
	{
		mpFirst = pNewRun;
		mpLast = pNewRun;
	}
	else 
	{
		if (bDeb)
			bDeb = false;

		CRun **ppCheck = &mpFirst;
		while (iFirst > (*ppCheck)->miFirst)
		{
			if ((*ppCheck)->mpNext)
				ppCheck = &((*ppCheck)->mpNext);
			else
			{
				(*ppCheck)->mpNext = pNewRun;
				mpLast = pNewRun;
				break;
			}
		}
		if (iFirst < (*ppCheck)->miFirst)
		{
			pNewRun->mpNext = *ppCheck;
			(*ppCheck) = pNewRun;
		}
	}
	return pNewRun;
}
void CLineRuns::UpdateXRange(int & xMin, int & xMax)
{
	if (!mpFirst)
		return;

	if (mpFirst->miFirst < xMin)
		xMin = mpFirst->miFirst;

	int iAfter = mpLast->miFirst + mpLast->mn - 1;
	if (iAfter > xMax)
		xMax = iAfter;
}
bool CLineRuns::CheckRunFrom(int iCheck, int &n) // Return true id iCheck is in run
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		if (iCheck < pRun->miFirst)
		{
			n = pRun->miFirst - iCheck;
			return false;
		}
		if (iCheck < pRun->miFirst + pRun->mn)
		{
			n = pRun->miFirst + pRun->mn - iCheck;
			return true;
		}
		pRun = pRun->mpNext;
	}
	n = 0;
	return false;
}
void CLineRuns::Set(bool *pLine)
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		memset(pLine + pRun->miFirst, true, pRun->mn * sizeof(bool));
		pRun = pRun->mpNext;
	}
}
void CLineRuns::SetRebmLine(unsigned int *pLine, unsigned int value)
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		int iAfter = pRun->miFirst + pRun->mn;
		for (int iCol = pRun->miFirst; iCol <= iAfter; iCol++)
			pLine[iCol] = value;
		pRun = pRun->mpNext;
	}
}
void CLineRuns::SetRebmLine(short *pLine, short value)
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		int iAfter = pRun->miFirst + pRun->mn;
		for (int iCol = pRun->miFirst; iCol <= iAfter; iCol++)
			pLine[iCol] = value;
		pRun = pRun->mpNext;
	}
}
/*template <typename T>
void CLineRuns::SetRebmLine(T *pLine, T value)
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		int iAfter = pRun->miFirst + pRun->mn;
		for (int iCol = pRun->miFirst; iCol <= iAfter; iCol++)
			pLine[iCol] = value;
		pRun = pRun->mpNext;
	}
} */
//void CLineRuns::SetRebmLine<unsigned int>(unsigned int *pLine, unsigned int value);

void CLineRuns::SetEdges(bool *pLine, CLineRuns *pPrev, CLineRuns *pNext)
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		int iCheck = pRun->miFirst;
		int nCheck = pRun->mn;
		pLine[iCheck] = true;
		pLine[iCheck + nCheck - 1] = true;
		iCheck++;
		nCheck -= 2;
		while (nCheck > 0)
		{
			int nPrev = 0;
			int nNext = 0;
			bool bInPrev = pPrev->CheckRunFrom(iCheck, nPrev);
			bool bInNext = pNext->CheckRunFrom(iCheck, nNext);
			if (bInPrev && bInNext)
			{
				int nIn = min(nPrev, nNext);
				iCheck += nIn;
				nCheck -= nIn;
			}
			else
			{
				int nEdge = 0;
				if (!bInPrev)
				{
					if (nPrev)
					{
						if (!bInNext)
						{
							if (nNext)
								nEdge = min(max(nPrev,nNext),nCheck);
							else
								nEdge = nCheck;
						}
						else
							nEdge = min(nPrev,nCheck);
					}
					else
						nEdge = nCheck;
				}
				else // (!bInNext)
				{
					if (nNext)
						nEdge = min(nNext,nCheck);
					else
						nEdge = nCheck;
				}
				if (nEdge)
				{
					memset(pLine + iCheck, true, nEdge * sizeof(bool));
					iCheck += nEdge;
					nCheck -= nEdge;
				}
				else
				{
					CMyWindows::MessBox("n edge is 0", "CLineRuns::SetEdges ERROR");
					break;
				}
			}
		}
		pRun = pRun->mpNext;
	}
}
void CLineRuns::DeleteAllRuns()
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		CRun *pRunToDelete = pRun;
		pRun = pRun->mpNext;
		delete pRunToDelete;
	}
	mpFirst = NULL;
	mpLast = NULL;
}
void CLineRuns::Print (FILE *pf)
{
	CRun *pRun = mpFirst;
	while (pRun)
	{
		pRun->Print(pf);
		pRun = pRun->mpNext;
	}
}
//===================================================================

CRebm::CRebm(int nLines, int nCols)
: CDependant("Rebm")
, mnLines(nLines)
, mnCols(nCols)
, mnRuns(0)
, miFirstLine(nLines)
, miLastLine(-1)
, mnLinesAllocated(0)
, mpLines(NULL)
, mpRunsToPrev(NULL)
, mpRunsToNext(NULL)
{
	allocate(mnLines);
}

CRebm::~CRebm(void)
{
	DeleteAllRuns();

	if (mpLines)
		delete mpLines;
}
void CRebm::DeleteAllRuns()
{
	if (!mpLines)
		return;

	for (int iLine = miFirstLine; iLine <= miLastLine; iLine++)
		mpLines[iLine].DeleteAllRuns();

	miFirstLine = mnLines;
	miLastLine = -1;
	mnRuns = 0;
}
bool CRebm::allocate(int nLines)
{
	if (mnLines <= mnLinesAllocated)
		return true;
	if (mpLines)
		delete mpLines;
	mpLines = new CLineRuns[nLines];
	if (!mpLines)
		return false;

	mnLinesAllocated = nLines;
	memset(mpLines, 0, sizeof(mpLines[0]) * mnLinesAllocated);
	return true;
}
void CRebm::AddRun(int iFirst, int n, int iLine)
{
	if (!mpLines || (iLine >= mnLinesAllocated))
		return;

	if (iLine < miFirstLine)
		miFirstLine = iLine;
	if (iLine > miLastLine)
		miLastLine = iLine;

	if (iFirst < 0)
	{
		n = n + iFirst;
		if (n < 1)
			return;
		iFirst = 0;
	}
	if (iFirst >= mnCols)
		return;
	int iLast = iFirst + n - 1;
	if (iLast >= mnCols)
		n = mnCols - iFirst;

	static bool bDeb = false;
	if (iLine == 75)
		bDeb = true;
	else
		bDeb = false;

	CRun *pNewRun = mpLines[iLine].AddRun(iFirst, n, iLine);
	umRunsToCheck.AddTail(pNewRun);
	if (mpRunsToNext)
		mpRunsToNext->AddTail(pNewRun);
	if (mpRunsToPrev)
		mpRunsToPrev->AddTail(pNewRun);
	mnRuns++;
}
void CRebm::InitRectangle(int left, int top, int right, int bottom)
{
	DeleteAllRuns();

	int n = right - left + 1;
	for (int iLine = top; iLine <= bottom; iLine++)
	{
		AddRun(left, n, iLine);
	}
}
void CRebm::SetEdges (CBoolImagePointer boolImPtr)
{
	CTImage<bool> *pEdges = boolImPtr.mpImage;
	if (!pEdges)
		return;
	pEdges->Zero();
	if (miFirstLine > miLastLine)
		return;

	mpLines[miFirstLine].Set(pEdges->GetLine(miFirstLine));
	for (int iLine = miFirstLine+1; iLine < miLastLine; iLine++)
	{
		mpLines[iLine].SetEdges(pEdges->GetLine(iLine), &mpLines[iLine-1], &mpLines[iLine+1]);
	}
	mpLines[miLastLine].Set(pEdges->GetLine(miLastLine));
	pEdges->Dump();
	pEdges->OnChange();
}
void CRebm::SetFull (CBoolImagePointer boolImPtr)
{
	CTImage<bool> *pFull = boolImPtr.mpImage;
	if (!pFull)
		return;
	pFull->Zero();
	for (int iLine = miFirstLine; iLine <= miLastLine; iLine++)
		mpLines[iLine].Set(pFull->GetLine(iLine));
	//pFull->Dump();
	pFull->OnChange();
}
bool CRebm::GetRect (CRect &rect)
{
	if (miFirstLine > miLastLine)
		return false;
	rect.top = miFirstLine;
	rect.bottom = miLastLine;
	int xMin, xMax;
	xMin = mpLines[miFirstLine].mpFirst->miFirst;
	xMax = mpLines[miFirstLine].mpLast->miFirst + mpLines[miFirstLine].mpLast->mn - 1;
	for (int iLine = miFirstLine + 1; iLine <= miLastLine; iLine++)
		mpLines[iLine].UpdateXRange(xMin, xMax);
	rect.left = xMin;
	rect.right = xMax;
	return true;
}
void CRebm::Print(bool bIndexed, const char *zDesc)
{
	static int count = 0;
	count++;
	char zBuf[64];
	if (bIndexed)
		sprintf_s(zBuf, 64, "Rebm_%d", count);
	else
		sprintf_s(zBuf, 64, "Rebm");
	CLogFile file(zBuf);
	if (!file)
		return;

	if (zDesc)
		fprintf (file.mpf, "%s\n\n", zDesc);

	fprintf (file.mpf, "<CRebm::Print> lines %d - %d\n", miFirstLine, miLastLine);

	for (int iLine = miFirstLine; iLine <= miLastLine; iLine++)
	{
		fprintf (file.mpf, "%3d: ", iLine);
		mpLines[iLine].Print(file.mpf);
		fprintf (file.mpf, "\n");
	}
}
void CRebm::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope graph("CRebm",xmlDump);
	xmlDump.Write("miFirstLine",miFirstLine);
	xmlDump.Write("miLastLine",miLastLine);
}
CList<CRun*,CRun*> *CRebm::GetRunsToCheck(void)
{
	return &umRunsToCheck;
}
