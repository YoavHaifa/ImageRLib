#pragma once
#include "TSharedImage.h"

class AFX_EXT_CLASS CBitVolume :
    public CTSharedImage<unsigned int>
{
public:
    CBitVolume(const char *zName);
    virtual ~CBitVolume(void);
    void SetImageSize(int nLines, int nCols);
    virtual bool SetVolumeSize(int nLines, int nCols, int first, int last, int step);
    int ComputeNWordsPerLine(int nCols);
    int mnBitsPerLine;
    bool Update(int iImage, bool * pDef);
    bool mbReverseOrder;
    virtual bool SetBedPos(float first, float second);
	void SetReverseOrder(bool bFlag){mbReverseOrder = bFlag;}
	FILE *mpfLog;
public:
	void OnEndWrite(void);
};
