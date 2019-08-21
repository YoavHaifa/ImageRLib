#include "StdAfx.h"
#include "SegmentScorer.h"
#include "CompareManager.h"
#include "ImDiff.h"
#include "Segmentation.h"
#include "Segment.h"

CSegmentScorer::CSegmentScorer(const char *zName)
: CImageDiffScorer(zName)
{
}

CSegmentScorer::~CSegmentScorer(void)
{
}
void CSegmentScorer::CompareImagePair(CCompareManager *pCompareManager, int iImage)
{
	CSegmentation *pSegmentation = pCompareManager->mpSegmentation;
	CSegment *pSegment = pSegmentation->GetMaxSumDiff();
	if (!pSegment)
		return;

    CImDiff *pDiff = new CImDiff(pCompareManager->msFirstImage,pCompareManager->msSecondImage);
	pSegment->SetDiff(pDiff);
    pDiff->miImage = iImage;
	pDiff->mScore = pSegment->mSumDiff;
    
	SaveDiffByScore(pDiff);
}
