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
    void CopyFrame(short* pRaster, const short* pSrcRaster);
    void CopyFrameFloat(float* pRaster, const float* pSrcRaster);

    void Smooth1(short* pRaster, const short* pSrcRaster);
    void Smooth1ByRange(short* pRaster, const short* pSrcRaster);
    void Smooth1Float(float* pRaster, const float* pSrcRaster);
    void Smooth1ByRangeFloat(float* pRaster, const float* pSrcRaster);

    void PartSmooth(short* pRaster, const short* pSrcRaster, float factor);
    void PartSmoothByRange(short* pRaster, const short* pSrcRaster, float factor);
    void PartSmoothFloat(float* pRaster, const float* pSrcRaster, float factor);
    void PartSmoothByRangeFloat(float* pRaster, const float* pSrcRaster, float factor);

    bool AllocateTempRaster(void);
    bool AllocateTempRasterFloat(void);

    static const int N_IN_ENV = 9;
    short maEnv[N_IN_ENV];
    const short* mpSrcLine;
    const short* mpPrevSrcLine;
    const short* mpNextSrcLine;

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
    short* mpAux;
    float* mpAuxFloat;
    short GetSortedRangeAvg(int iCol);
    float GetSortedRangeAvgFloat(int iCol);

public:
    void SetSmoothFactor(float factor);
	float GetSmoothFactor(void){return mSmoothFactor;}
    void Smooth(short* pDestRaster, const short* pSrcRaster);
    void SmoothFloat(float* pDestRaster, const float* pSrcRaster);
    void Smooth(class CMyImage& image, class CMyImage& srcImage);
    void SmoothFloat(class CMyImage& image, class CMyImage& srcImage);
    void SetRange(int iFrom, int iTill);
    void SetNoRange(void);
    void Print(FILE * pf);
    void Dump(const short* pRaster, const char* zText);
    void DumpFloat(const float* pRaster, const char* zText);
};
