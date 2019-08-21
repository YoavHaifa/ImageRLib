#include "StdAfx.h"
#include "CompareManagerBase.h"
#include "ImageDiffScorerBase.h"

int CCompareManagerBase::umDebug = 0x0f;
float * CCompareManagerBase::umpaSum = NULL;
float * CCompareManagerBase::umpaMax = NULL;
int CCompareManagerBase::umnScorers = 0;
int CCompareManagerBase::umnImages = 0;
int CCompareManagerBase::umnCases = 0;
CString CCompareManagerBase::umsDescription(_T(""));

CCompareManagerBase::CCompareManagerBase(void)
: mbReady(false)
, mbUseRadius(false)
, mbUseRange(true)
, mbUseCTBias(true)
, mRangeMin(-50)
, mRangeMax(+150)
, mBias(0)
, mCurScorerPos(NULL)
, miCurrent(0)
, mRadius(0)
, mbOnlyCheckEquality(false)
{
}

CCompareManagerBase::~CCompareManagerBase(void)
{
}
void CCompareManagerBase::ReleaseStaticBuffers(void)
{
	if (umpaSum)
	{
		delete umpaSum;
		umpaSum = NULL;
	}
	if (umpaMax)
	{
		delete umpaMax;
		umpaMax = NULL;
	}
	umnScorers = 0;
	umnImages = 0;
	umnCases = 0;
}
void CCompareManagerBase::SetUseRadius(float radius)
{
	if (radius > 0)
	{
		mbUseRadius = true;
		mRadius = radius;
	}
	else
	{
		mbUseRadius = false;
		mRadius = 0;
	}
}
void CCompareManagerBase::SetDescription(const char *zDescription)
{
	umsDescription = zDescription;
}
CImageDiffScorerBase * CCompareManagerBase::GetCurScorer(void)
{
    return mScorers.GetAt(mCurScorerPos);
}

CImageDiffScorerBase * CCompareManagerBase::SelectNextScorer(void)
{
    POSITION savedPos = mCurScorerPos;
    mScorers.GetNext(mCurScorerPos);
    if (mCurScorerPos)
		miCurrent++;
	else
        mCurScorerPos = savedPos;
    return mScorers.GetAt(mCurScorerPos);
}
CImageDiffScorerBase * CCompareManagerBase::SelectPrevScorer(void)
{
    POSITION savedPos = mCurScorerPos;
    mScorers.GetPrev(mCurScorerPos);
    if (mCurScorerPos)
		miCurrent--;
	else
        mCurScorerPos = savedPos;
    return mScorers.GetAt(mCurScorerPos);
}

