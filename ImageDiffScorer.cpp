#include "StdAfx.h"
#include "ImageDiffScorer.h"
#include "CompareManager.h"
#include "ImDiff.h"

int CImageDiffScorer::umDebug = 0;

CImageDiffScorer::CImageDiffScorer(const char *zName)
: CImageDiffScorerBase(zName)
, mbRelative(false)
, mbNewEdge(false)
, mbOldEdge(false)
{
    if (msName == "RelativeScorer")
        mbRelative = true;
    if (msName == "NewEdge")
        mbNewEdge = true;
    if (msName == "OldEdge")
        mbOldEdge = true;
}

CImageDiffScorer::~CImageDiffScorer(void)
{
}
void CImageDiffScorer::SetDebug(int value)
{
	umDebug = value;
}
void CImageDiffScorer::ComparePairRelative(CCompareManager *pCompareManager, int iImage)
{
    CMyImage * pAbsDiff = pCompareManager->GetAbsDiff();
    CMyImage * pRange = pCompareManager->GetRange();
    CMyImage * pAux = pCompareManager->GetAuxImage1();

    pAux->Multiply (pAbsDiff, 100.0f);
    pAux->Divide(pRange);

	if (umDebug & 0x80)
		pRange->Dump("Range66s", iImage);

	if (umDebug & 0x10)
	{
		pAbsDiff->Dump("AbsDiff", iImage);
	    pAux->Dump("RelDiff", iImage);
	}

	CImDiff *pDiff = new CImDiff(pCompareManager->msFirstImage,pCompareManager->msSecondImage);

    if (pAux->FindMaxDiff(pDiff))
    {
        pDiff->miImage = iImage;
        SaveDiffByScore(pDiff);
    }
}
void CImageDiffScorer::ComparePairDiff(CCompareManager * pCompareManager, int iImage)
{
    CMyImage * pAbsDiff = pCompareManager->GetAbsDiff();
    CImDiff *pDiff = new CImDiff(pCompareManager->msFirstImage,pCompareManager->msSecondImage);

    if (pAbsDiff->FindMaxDiff(pDiff))
    {
        pDiff->miImage = iImage;
        SaveDiffByScore(pDiff);
    }
}
void CImageDiffScorer::ComparePairNewEdge(CCompareManager *pCompareManager, int iImage)
{
	// Temp comment out code: Still not fully written
    CMyImage * pRange = pCompareManager->GetRange();
	CMyImage *pEdge1 = pCompareManager->GetFirstEdge();
	CMyImage *pEdge2 = pCompareManager->GetSecondEdge();
    CMyImage * pAux = pCompareManager->GetAuxImage1();
	if (mbNewEdge)
		pAux->ComputeHighDiff(pEdge2, pEdge1);
	else
		pAux->ComputeHighDiff(pEdge1, pEdge2);

    pAux->Multiply (pAux, 100.0f);
    pAux->Divide(pRange);

    CImDiff *pDiff = new CImDiff(pCompareManager->msFirstImage,pCompareManager->msSecondImage);
	if (mbNewEdge && (umDebug & 0x20))
	{
		pEdge1->Dump("Edge1", iImage);
		pEdge2->Dump("Edge2", iImage);
	}
	if (umDebug & 0x40)
		pAux->Dump(msName, iImage);

    if (pAux->FindMaxDiff(pDiff))
    {
        pDiff->miImage = iImage;
        SaveDiffByScore(pDiff);
    }
	else
		delete pDiff;
}
void CImageDiffScorer::CompareImagePair(CCompareManager *pCompareManager, int iImage)
{
    if (mbRelative)
        ComparePairRelative (pCompareManager, iImage);
    else if (mbNewEdge || mbOldEdge)
        ComparePairNewEdge (pCompareManager, iImage);
	else
	    ComparePairDiff (pCompareManager, iImage);
}
