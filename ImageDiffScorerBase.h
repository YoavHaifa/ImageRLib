#pragma once
#include "NamedObject.h"
#include "MyImage.h"

class AFX_EXT_CLASS CImageDiffScorerBase :
    public CNamedObject
{
public:
    CImageDiffScorerBase(const char *zName);
    virtual ~CImageDiffScorerBase(void);

    virtual void CompareImagePair(class CCompareManager *pCompareManager, int iImage) = 0;

	virtual void StartScoring(void);
	virtual void EndScoring(void){}
	int GetSize(void){return (int)mDiffs.GetSize();}
	int GetICurrent(void){return miCurDiff;}
	bool IsEmpty(void){return mDiffs.IsEmpty() != 0;}
	float GetSum(void){return mSumPerCase;}
	float GetMax(void){return mMaxPerCase;}

protected:
    CList<class CImDiff *, class CImDiff *> mDiffs;
    POSITION mCurDiff;
	int miCurDiff;
	float mSumPerCase;
	float mMaxPerCase;

	void EmptyList(void);

public:
    void Print(FILE * pf);
    void PrintExcelTable(const char *zDirName);
    void PrintExcelTable(FILE *pf);
    void PrintSummaryLineToExcel(const char *zDirName, bool bAppend);

    class CImDiff *GetCurImDiff(void);
    bool SelectNextDiff(void);
    bool SelectPrevDiff(void);
    void SaveDiffByScore(class CImDiff * pDiff);
	CList<class CImDiff *, class CImDiff *> *GetDiffsList(void){return &mDiffs;}
	bool mbShouldBeDeleted;
};

class AFX_EXT_CLASS CImageDiffResults :
    public CImageDiffScorerBase
{
public:
    CImageDiffResults(const char *zExcelFileName);
    virtual ~CImageDiffResults(void);

	virtual void CompareImagePair(class CCompareManager * /*pCompareManager*/, int /*iImage*/){}

	void Sort(void);
	CString msExcelFileName;
};
