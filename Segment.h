#pragma once
#include "Timage.h"
#include "atltypes.h"

class AFX_EXT_CLASS CSegment
{
public:
	CSegment(class CSegmentation * pSegmentation);
	~CSegment(void);

	static void StartNewSegmentation(void);

	template <typename T>
	bool Compute(CTValuesImage<T> * pImage, CPoint seed);

	void SetDiff(class CImDiff *pDiff);

private:
	class CSegmentation *mpSegmentation;
	CPoint mSeed;
	float mSeedValue;
	CRect mRoi;

	template <typename T>
	bool Wave(T *pImageRaster, int iWave);

	template <typename T>
	void TryMapSteps(T *pImageRaster, int iLine, int iCol, int nSteps);

	template <typename T>
 	bool AddPoint(T *pImageRaster, int iLine, int iCol);

	float mThreshold;
	bool mbHigh;
	int mnLines;
	int mnCols;
	unsigned short *mpMap;
	int mnIn;
	unsigned short mId;
	static unsigned short umIDGenerator;

	static FILE *umpfLog;
public:
	float mSumDiff;
};
