#pragma once
#include "NamedObject.h"

class AFX_EXT_CLASS CEdger :
	public CNamedObject
{
public:
	CEdger(int nLines, int nCols, bool bFloat);
	virtual ~CEdger(void);

	template<typename T, typename S>
	void AFX_EXT_CLASS ComputeEdge (T *pEdgeRaster, const T *pImageRaster, S *pSumLines, int nLinesInEnv, int nColsInEnv);
	bool CheckSize(int nLines, int nCols);

private:
	int *mpSumLinesInt;
	float *mpSumLinesFloat;

	int mnLines;
	int mnCols;
	bool mbFloat;
	FILE *mpfLog;

	template<typename T, typename S>
	inline T ComputeResultValue(T src, S sum, int nSummed);


	template<typename T, typename S>
	void SumCols(const T *pImageRaster, T *pEdgeRaster, S *pSumLines, int nLinesInEnv, int nColsInEnv);

	template<typename T, typename S>
	bool SumLines(const T *pImageRaster, S *pSumLines, int nColsInEnv);

	float mSrcWeight;
	//bool Verify(const char * zText);
};
