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
    void CopyFrame(unsigned short* pRaster, const unsigned short* pSrcRaster);
    void CopyFrameFloat(float* pRaster, const float* pSrcRaster);

    void Smooth1(unsigned short* pRaster, const unsigned short* pSrcRaster);
    void Smooth1ByRange(unsigned short* pRaster, const unsigned short* pSrcRaster);
    void Smooth1Float(float* pRaster, const float* pSrcRaster);
    void Smooth1ByRangeFloat(float* pRaster, const float* pSrcRaster);

    void PartSmooth(unsigned short* pRaster, const unsigned short* pSrcRaster, float factor);
    void PartSmoothByRange(unsigned short* pRaster, const unsigned short* pSrcRaster, float factor);
    void PartSmoothFloat(float* pRaster, const float* pSrcRaster, float factor);
    void PartSmoothByRangeFloat(float* pRaster, const float* pSrcRaster, float factor);

    bool AllocateTempRaster(void);
    bool AllocateTempRasterFloat(void);

    static const int N_IN_ENV = 9;
    unsigned short maEnv[N_IN_ENV];
    const unsigned short* mpSrcLine;
    const unsigned short* mpPrevSrcLine;
    const unsigned short* mpNextSrcLine;

    float maEnvFloat[N_IN_ENV];
    const float* mpSrcLineFloat;
    const float* mpPrevSrcLineFloat;
    const float* mpNextSrcLineFloat;

    bool mbByRange;
    int miFrom;
    int miTill;
    int mnInRange;
	FILE *mpfLog;
	static int umi;
	bool mbDebug;
    unsigned short* mpAux;
    float* mpAuxFloat;
    unsigned short GetSortedRangeAvg(int iCol);
    float GetSortedRangeAvgFloat(int iCol);

public:
    void SetSmoothFactor(float factor);
	float GetSmoothFactor(void){return mSmoothFactor;}
    void Smooth(unsigned short* pDestRaster, const unsigned short* pSrcRaster);
    void SmoothFloat(float* pDestRaster, const float* pSrcRaster);
    void Smooth(class CMyImage& image, class CMyImage& srcImage);
    void SmoothFloat(class CMyImage& image, class CMyImage& srcImage);
    void SetRange(int iFrom, int iTill);
    void SetNoRange(void);
    void Print(FILE * pf);
    void Dump(const unsigned short* pRaster, const char* zText);
    void DumpFloat(const float* pRaster, const char* zText);
};
