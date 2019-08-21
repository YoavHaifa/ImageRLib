#pragma once
#include "Dependant.h"

class AFX_EXT_CLASS CDataRoiLineBounds :
    public CDependant
{
public:
	CDataRoiLineBounds(void);
public:
	virtual ~CDataRoiLineBounds(void);

    typedef struct SLineInfo
    {
        int miFirstCol;
        int miLastCol;
		bool Contains(int iCol)
		{
			return (iCol >= miFirstCol && iCol <= miLastCol);
		}
    } SLineInfo;

    int miFirstLine;
    int miLastLine;
    SLineInfo *mpaLines;

private:
	void DoInit(int nLines, int nCols, bool * pMask);

public:
	void Init(int nLines, int nCols, bool * pMask);
	void Init(class CMyImage &image, class CDataRoi &roi);
	void Init(int nLines, int nCols, class CDataRoi &roi);
public:
	int mnLines;
public:
	int mnCols;
public:
	int mnArea;
	void Print(FILE *pf);
};
