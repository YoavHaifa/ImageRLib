#pragma once
#include "Timage.h"

class AFX_EXT_CLASS CCompareResults
{
public:
	CCompareResults(void);
	~CCompareResults(void);

	void Clear(void);
	void OnNoDiff (CTValuesImage<int> * pDiffImage);
	void InspectDiffImage (CTValuesImage<int> * pDiffImage);
	void AddCase(CCompareResults &caseResults);

	CString GetFinalStatus(const char *zSuccessName, int nFailed);
	CString GetStatus(const char *zSuccessName);

	int NImagesCompared(void){return mnImagesCompared;}
	bool AreSame(void) {return mnImagesDiffer == 0;}

private:
	int mnCases;
	int mnDiffCases;
	int mnImagesCompared;
	int mnImagesDiffer;
	int mnPixelsDiffer;
	int mMaxDiff;
	int mMinDiff;
	double mSumDiff;
	double mSumAbsDiff;
};

