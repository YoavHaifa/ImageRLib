#pragma once
#include "dataroi.h"

class AFX_EXT_CLASS CDataRoiFromEBW :
	public CDataRoi
{
public:
	CDataRoiFromEBW(const char *zName, COLORREF color, const char *zfName = NULL);
	virtual ~CDataRoiFromEBW(void);

	virtual bool GetCenter(int &outX, int &outY);
	virtual bool GetSize(int &outSizeX, int &outSizeY);
    virtual void OnChange (void);
	virtual void Print(FILE * pf);

private:
	CString msFileName;
	class CLinesTable *mpLinesTable;

	int mMinX;
	int mMaxX;
	int mMinY;
	int mMaxY;
};
