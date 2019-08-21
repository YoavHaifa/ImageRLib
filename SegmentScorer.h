#pragma once
#include "imagediffscorer.h"

class AFX_EXT_CLASS CSegmentScorer :
	public CImageDiffScorer
{
public:
	CSegmentScorer(const char *zName);
	virtual ~CSegmentScorer(void);
    virtual void CompareImagePair(class CCompareManager *pCompareManager, int iImage);
};
