#pragma once
#include "TImage.h"

class AFX_EXT_CLASS CRingLevelInfo
{
public:
	CRingLevelInfo(class CMetaDataBase *pData);
	~CRingLevelInfo(void);

private:
	typedef struct SRange
	{
		int iFrom;
		int iTill;
	} SRange;

	CString msImagesPath;
	CString msImageName;
	CTImage<float> *mpImage;
	int mnCols;
	int mnLines;
	class CMetaDataBase *mpData;
	SRange *mpRange;
	class CPosition *mpPosition;
	float *mpSum;

public:
	bool IsValid(void);
	CString GetText(void);
	CString GetTextInRange(int iFrom, int iTill, bool bSum = false);
	void ComputeSum(void);
	int miLastRadius;
};
