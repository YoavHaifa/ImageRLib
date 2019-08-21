#pragma once
#include "Dependant.h"
#include "DataCoordinates.h"
#include "TImage.h"

class AFX_EXT_CLASS CDataVolume :
	public CDependant
{
public:
	CDataVolume(class CMetaDataBase *pData, const char *zName);
	virtual ~CDataVolume(void);

	void Init(class CDataCursor *pCursor);
	class CRebm *GetRebm(int iRelativeIndex);
	class CRebm &GetRebmRef(int iRelativeIndex);

private:
	class CMetaDataBase *mpData;
	class CRebm **mapRebms;
	int mnLayers;
	CDataCoordinates mSeed;
	int miSeedSlice;
	float mThreshold;
	CMyImage *mpPage;
	FILE *mpfLog;

public:
	int mnCols;
	int mnLines;
	bool mbComputing;
	int miFirstSlice;
	int miLastSlice;
	void ClearAll(void);
	bool ExpandWave(bool bForward);
};
