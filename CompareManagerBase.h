#pragma once

class AFX_EXT_CLASS CCompareManagerBase
{
public:
	CCompareManagerBase(void);
	virtual ~CCompareManagerBase(void);

	class CImageDiffScorerBase * GetCurScorer(void);
    class CImageDiffScorerBase * SelectNextScorer(void);
    class CImageDiffScorerBase * SelectPrevScorer(void);

	virtual bool SelectNextCase(void){return false;}
	virtual bool SelectPrevCase(void){return false;}
	virtual bool SelectNextCaseSelector(void){return false;}
	virtual bool SelectPrevCaseSelector(void){return false;}

	virtual CString GetCaseText(void){return CString(_T(""));}
	virtual CString GetCaseSelectorName(void){return CString(_T(""));}

	virtual bool GetSourceFileName(const CString &/*sfName*/, CString &/*oSourceName*/)
		{return false;}

	virtual bool GetReferenceFileName(const CString &/*sfName*/, CString &/*oReferenceName*/)
		{return false;}

	void SetUseRange(bool bFlag) {mbUseRange = bFlag;}
	void SetUseCTBias(bool bFlag) {mbUseCTBias = bFlag;}
	void SetUseRadius(float radius);
	static void SetDescription(const char *zDescription);

protected:

    CList<class CImageDiffScorerBase *, class CImageDiffScorerBase *> mScorers;
	static float *umpaSum;
	static float *umpaMax;
	static int umnScorers;
	static int umnImages;
	static int umnCases;
	static CString umsDescription;

    POSITION mCurScorerPos; // For leafing through scorers
	int miCurrent;

public:
    bool mbReady;
	bool mbUseRadius;
	float mRadius;
	bool mbUseRange;
	bool mbUseCTBias;
	float mRangeMin;
	float mRangeMax;
	float mBias;
	static int umDebug;
	static void ReleaseStaticBuffers(void);
	bool mbOnlyCheckEquality;
};
