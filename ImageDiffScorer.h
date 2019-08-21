#pragma once
#include "ImageDiffScorerBase.h"

class AFX_EXT_CLASS CImageDiffScorer :
    public CImageDiffScorerBase
{
public:
    CImageDiffScorer(const char *zName);
    virtual ~CImageDiffScorer(void);
    virtual void CompareImagePair(class CCompareManager *pCompareManager, int iImage);

	static void SetDebug(int value);

private:
	static int umDebug;

    void ComparePairDiff(CCompareManager *pCompareManager, int iImage);
    void ComparePairRelative(CCompareManager *pCompareManager, int iImage);
    void ComparePairNewEdge(CCompareManager *pCompareManager, int iImage);
    bool mbRelative;
    bool mbNewEdge;
    bool mbOldEdge;
};
