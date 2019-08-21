#pragma once
#include "NamedObject.h"

class AFX_EXT_CLASS CSmoother
    : public CNamedObject
{
public:
    CSmoother(int nLines, int nCols);
    CSmoother(class CMyImage &image);
    virtual ~CSmoother(void);

private:
    int mnLines;
    int mnCols;
    float mSmoothFactor;
    void CopyFrame(unsigned short *pRaster, const unsigned short *pSrcRaster);

    void Smooth1(unsigned short *pRaster, const unsigned short *pSrcRaster);
    void Smooth1ByRange(unsigned short *pRaster, const unsigned short *pSrcRaster);

    void PartSmooth(unsigned short *pRaster, const unsigned short *pSrcRaster, float factor);
    void PartSmoothByRange(unsigned short *pRaster, const unsigned short *pSrcRaster, float factor);

    bool AllocateTempRaster(void);

    static const int N_IN_ENV = 9;
    unsigned short maEnv[N_IN_ENV];
    const unsigned short *mpSrcLine;
    const unsigned short *mpPrevSrcLine;
    const unsigned short *mpNextSrcLine;
    bool mbByRange;
    int miFrom;
    int miTill;
    int mnInRange;
	FILE *mpfLog;
	static int umi;
	bool mbDebug;
    unsigned short *mpAux;
    unsigned short GetSortedRangeAvg(int iCol);

public:
    void SetSmoothFactor(float factor);
	float GetSmoothFactor(void){return mSmoothFactor;}
    void Smooth(unsigned short * pDestRaster, const unsigned short * pSrcRaster);
	void Smooth(class CMyImage &image, class CMyImage &srcImage);
    void SetRange(int iFrom, int iTill);
    void SetNoRange(void);
    void Print(FILE * pf);
	void Dump(const unsigned short * pRaster, const char *zText);
};
