#include "StdAfx.h"
#include "Smoother.h"
#include "MyImage.h"
#include "..\yUtils\MyWindows.h"

int CSmoother::umi = 0;

CSmoother::CSmoother(int nLines, int nCols)
: CNamedObject("Smoother")
, mnLines(nLines)
, mnCols(nCols)
, mSmoothFactor(1.0)
, mpAux(NULL)
, mpAuxFloat(NULL)
, mbByRange(false)
, miFrom(0)
, miTill(0)
, mnInRange(0)
, mpfLog(NULL)
, mbDebug(false)
{
	if (mbDebug)
		mpfLog = CMyWindows::FOpenLogFile("Smoother");
}
CSmoother::CSmoother(CMyImage &image)
: CNamedObject("Smoother1")
, mnLines(image.GetNLines())
, mnCols(image.GetNCols())
, mSmoothFactor(1.0)
, mpAux(NULL)
, mpAuxFloat(NULL)
, mbByRange(false)
, miFrom(0)
, miTill(0)
, mnInRange(0)
, mpfLog(NULL)
, mbDebug(false)
{
	if (mbDebug)
		mpfLog = CMyWindows::FOpenLogFile("Smoother");
}
CSmoother::~CSmoother(void)
{
    if (mpAux)
        delete mpAux;
    if (mpAuxFloat)
        delete mpAuxFloat;
}

void CSmoother::SetSmoothFactor(float factor)
{
    if (mSmoothFactor != factor)
    {
        mSmoothFactor = factor;
        OnChange();
    }
}
void CSmoother::Smooth(CMyImage& image, CMyImage& srcImage)
{
    return Smooth((unsigned short*)image.GetDataStart(), (unsigned short*)srcImage.GetDataStart());
}
void CSmoother::SmoothFloat(CMyImage& image, CMyImage& srcImage)
{
    return SmoothFloat((float*)image.GetDataStart(), (float*)srcImage.GetDataStart());
}
void CSmoother::Smooth(unsigned short* pDestRaster, const unsigned short* pSrcRaster)
{
    umi++;
    if (mpfLog)
    {
        if (umi > 1)
            fprintf(mpfLog, "\n");
        fprintf(mpfLog, "<Smooth> %d pDestRaster %p pSrcRaster %p mSmoothFactor %f [lines %d cols %d]\n",
            umi, pDestRaster, pSrcRaster, mSmoothFactor, mnLines, mnCols);
    }
    if (mbDebug)
        Dump(pSrcRaster, "Input");
    if (!AllocateTempRaster())
        return;

    const unsigned short* pCurrentRaster = pSrcRaster;
    float restFactor = mSmoothFactor;
    while (restFactor >= 1.0f)
    {
        unsigned short* pTargetRaster;
        if (pCurrentRaster == pDestRaster)
            pTargetRaster = mpAux;
        else
            pTargetRaster = pDestRaster;

        if (mbByRange)
            Smooth1ByRange(pTargetRaster, pCurrentRaster);
        else
            Smooth1(pTargetRaster, pCurrentRaster);

        pCurrentRaster = pTargetRaster;
        restFactor -= 1.0f;
    }
    if (restFactor > 0.0f)
    {
        unsigned short* pTargetRaster;
        if (pCurrentRaster == pDestRaster)
            pTargetRaster = mpAux;
        else
            pTargetRaster = pDestRaster;
        if (mbByRange)
            PartSmoothByRange(pTargetRaster, pCurrentRaster, restFactor);
        else
            PartSmooth(pTargetRaster, pCurrentRaster, restFactor);

        pCurrentRaster = pTargetRaster;
    }
    if (pCurrentRaster != pDestRaster)
    {
        memcpy(pDestRaster, pCurrentRaster, mnLines * mnCols * sizeof(pDestRaster[0]));
        if (mpfLog)
            fprintf(mpfLog, "<memcpy> pDestRaster %p pCurrentRaster %p\n", pDestRaster, pCurrentRaster);
    }
    if (mbDebug)
        Dump(pDestRaster, "Output");
    if (mpfLog)
    {
        fprintf(mpfLog, "<Smooth> End\n");
        fflush(mpfLog);
    }
}
void CSmoother::SmoothFloat(float* pDestRaster, const float* pSrcRaster)
{
    umi++;
    if (mpfLog)
    {
        if (umi > 1)
            fprintf(mpfLog, "\n");
        fprintf(mpfLog, "<Smooth> %d pDestRaster %p pSrcRaster %p mSmoothFactor %f [lines %d cols %d]\n",
            umi, pDestRaster, pSrcRaster, mSmoothFactor, mnLines, mnCols);
    }
    if (mbDebug)
        DumpFloat(pSrcRaster, "Input");
    if (!AllocateTempRasterFloat())
        return;

    const float* pCurrentRaster = pSrcRaster;
    float restFactor = mSmoothFactor;
    while (restFactor >= 1.0f)
    {
        float* pTargetRaster;
        if (pCurrentRaster == pDestRaster)
            pTargetRaster = mpAuxFloat;
        else
            pTargetRaster = pDestRaster;

        if (mbByRange)
            Smooth1ByRangeFloat(pTargetRaster, pCurrentRaster);
        else
            Smooth1Float(pTargetRaster, pCurrentRaster);

        pCurrentRaster = pTargetRaster;
        restFactor -= 1.0f;
    }
    if (restFactor > 0.0f)
    {
        float* pTargetRaster;
        if (pCurrentRaster == pDestRaster)
            pTargetRaster = mpAuxFloat;
        else
            pTargetRaster = pDestRaster;
        if (mbByRange)
            PartSmoothByRangeFloat(pTargetRaster, pCurrentRaster, restFactor);
        else
            PartSmoothFloat(pTargetRaster, pCurrentRaster, restFactor);

        pCurrentRaster = pTargetRaster;
    }
    if (pCurrentRaster != pDestRaster)
    {
        memcpy(pDestRaster, pCurrentRaster, mnLines * mnCols * sizeof(pDestRaster[0]));
        if (mpfLog)
            fprintf(mpfLog, "<memcpy> pDestRaster %p pCurrentRaster %p\n", pDestRaster, pCurrentRaster);
    }
    if (mbDebug)
        DumpFloat(pDestRaster, "Output");
    if (mpfLog)
    {
        fprintf(mpfLog, "<Smooth> End\n");
        fflush(mpfLog);
    }
}
void CSmoother::PartSmooth(unsigned short *pRaster, const unsigned short *pSrcRaster, float factor)
{
    CopyFrame(pRaster, pSrcRaster);

    float envWeight = factor / 9.0f;
    float myWeight = 1.0f - factor;
	if (mpfLog)
	{
		fprintf (mpfLog, "<PartSmooth> pRaster %p pSrcRaster %p factor %f\n", pRaster, pSrcRaster, factor);
		fprintf (mpfLog, "<PartSmooth> envWeight %f myWeight %f\n", envWeight, myWeight);
	}

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        unsigned short *pLine = pRaster + iLine * mnCols;
        const unsigned short *pSrcLine = pSrcRaster + iLine * mnCols;
        const unsigned short *pPrevSrcLine = pSrcLine - mnCols;
        const unsigned short *pNextSrcLine = pSrcLine + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            unsigned short env = pPrevSrcLine[iCol-1] + pPrevSrcLine[iCol] + pPrevSrcLine[iCol+1]
                            + pSrcLine[iCol-1] + pSrcLine[iCol] + pSrcLine[iCol+1]
                            + pNextSrcLine[iCol-1] + pNextSrcLine[iCol] + pNextSrcLine[iCol+1];
            pLine[iCol] = (unsigned short)(env * envWeight + pSrcLine[iCol] * myWeight + 0.5f);
        }
    }
}
void CSmoother::PartSmoothFloat(float* pRaster, const float* pSrcRaster, float factor)
{
    CopyFrameFloat(pRaster, pSrcRaster);

    float envWeight = factor / 9.0f;
    float myWeight = 1.0f - factor;
    if (mpfLog)
    {
        fprintf(mpfLog, "<PartSmooth> pRaster %p pSrcRaster %p factor %f\n", pRaster, pSrcRaster, factor);
        fprintf(mpfLog, "<PartSmooth> envWeight %f myWeight %f\n", envWeight, myWeight);
    }

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        float* pLine = pRaster + iLine * mnCols;
        const float* pSrcLine = pSrcRaster + iLine * mnCols;
        const float* pPrevSrcLine = pSrcLine - mnCols;
        const float* pNextSrcLine = pSrcLine + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            float env = pPrevSrcLine[iCol - 1] + pPrevSrcLine[iCol] + pPrevSrcLine[iCol + 1]
                + pSrcLine[iCol - 1] + pSrcLine[iCol] + pSrcLine[iCol + 1]
                + pNextSrcLine[iCol - 1] + pNextSrcLine[iCol] + pNextSrcLine[iCol + 1];
            pLine[iCol] = env * envWeight + pSrcLine[iCol] * myWeight;
        }
    }
}
void CSmoother::Smooth1(unsigned short* pRaster, const unsigned short* pSrcRaster)
{
    if (mpfLog)
        fprintf(mpfLog, "<Smooth1> pRaster %p pSrcRaster %p\n", pRaster, pSrcRaster);
    CopyFrame(pRaster, pSrcRaster);

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        unsigned short* pLine = pRaster + iLine * mnCols;
        const unsigned short* pSrcLine = pSrcRaster + iLine * mnCols;
        const unsigned short* pPrevSrcLine = pSrcLine - mnCols;
        const unsigned short* pNextSrcLine = pSrcLine + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            pLine[iCol] = (pPrevSrcLine[iCol - 1] + pPrevSrcLine[iCol] + pPrevSrcLine[iCol + 1]
                + pSrcLine[iCol - 1] + pSrcLine[iCol] + pSrcLine[iCol + 1]
                + pNextSrcLine[iCol - 1] + pNextSrcLine[iCol] + pNextSrcLine[iCol + 1])
                / 9;
        }
    }
}
void CSmoother::Smooth1Float(float* pRaster, const float* pSrcRaster)
{
    if (mpfLog)
        fprintf(mpfLog, "<Smooth1> pRaster %p pSrcRaster %p\n", pRaster, pSrcRaster);
    CopyFrameFloat(pRaster, pSrcRaster);

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        float* pLine = pRaster + iLine * mnCols;
        const float* pSrcLine = pSrcRaster + iLine * mnCols;
        const float* pPrevSrcLine = pSrcLine - mnCols;
        const float* pNextSrcLine = pSrcLine + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            pLine[iCol] = (pPrevSrcLine[iCol - 1] + pPrevSrcLine[iCol] + pPrevSrcLine[iCol + 1]
                + pSrcLine[iCol - 1] + pSrcLine[iCol] + pSrcLine[iCol + 1]
                + pNextSrcLine[iCol - 1] + pNextSrcLine[iCol] + pNextSrcLine[iCol + 1])
                / 9;
        }
    }
}
void CSmoother::PartSmoothByRange(unsigned short* pRaster, const unsigned short* pSrcRaster, float factor)
{
    CopyFrame(pRaster, pSrcRaster);

    float envWeight = factor / 9.0f;
    float myWeight = 1.0f - factor;

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        unsigned short* pLine = pRaster + iLine * mnCols;
        mpSrcLine = pSrcRaster + iLine * mnCols;
        mpPrevSrcLine = mpSrcLine - mnCols;
        mpNextSrcLine = mpSrcLine + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            unsigned short env = GetSortedRangeAvg(iCol);
            pLine[iCol] = (unsigned short)(env * envWeight + mpSrcLine[iCol] * myWeight + 0.5f);
        }
    }
}
void CSmoother::PartSmoothByRangeFloat(float* pRaster, const float* pSrcRaster, float factor)
{
    CopyFrameFloat(pRaster, pSrcRaster);

    float envWeight = factor / 9.0f;
    float myWeight = 1.0f - factor;

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        float* pLine = pRaster + iLine * mnCols;
        mpSrcLineFloat = pSrcRaster + iLine * mnCols;
        mpPrevSrcLineFloat = mpSrcLineFloat - mnCols;
        mpNextSrcLineFloat = mpSrcLineFloat + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            float env = GetSortedRangeAvgFloat(iCol);
            pLine[iCol] = env * envWeight + mpSrcLineFloat[iCol] * myWeight;
        }
    }
}
void CSmoother::Smooth1ByRange(unsigned short* pRaster, const unsigned short* pSrcRaster)
{
    CopyFrame(pRaster, pSrcRaster);

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        unsigned short* pLine = pRaster + iLine * mnCols;
        mpSrcLine = pSrcRaster + iLine * mnCols;
        mpPrevSrcLine = mpSrcLine - mnCols;
        mpNextSrcLine = mpSrcLine + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            pLine[iCol] = GetSortedRangeAvg(iCol);
        }
    }
}
void CSmoother::Smooth1ByRangeFloat(float* pRaster, const float* pSrcRaster)
{
    CopyFrameFloat(pRaster, pSrcRaster);

    // Smooth
    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        float* pLine = pRaster + iLine * mnCols;
        mpSrcLineFloat = pSrcRaster + iLine * mnCols;
        mpPrevSrcLineFloat = mpSrcLineFloat - mnCols;
        mpNextSrcLineFloat = mpSrcLineFloat + mnCols;

        for (int iCol = 1; iCol < mnCols - 1; iCol++)
        {
            pLine[iCol] = GetSortedRangeAvgFloat(iCol);
        }
    }
}
void CSmoother::CopyFrame(unsigned short* pRaster, const unsigned short* pSrcRaster)
{
    // Copy first and last line
    int nBytesInLine = mnCols * sizeof(pRaster[0]);
    memcpy(pRaster, pSrcRaster, nBytesInLine);
    int lastLineOffset = (mnLines - 1) * mnCols;
    memcpy(pRaster + lastLineOffset, pSrcRaster + lastLineOffset, nBytesInLine);

    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        unsigned short* pLine = pRaster + iLine * mnCols;
        const unsigned short* pSrcLine = pSrcRaster + iLine * mnCols;
        pLine[0] = pSrcLine[0];
        pLine[mnCols - 1] = pSrcLine[mnCols - 1];
    }
}
void CSmoother::CopyFrameFloat(float* pRaster, const float* pSrcRaster)
{
    // Copy first and last line
    int nBytesInLine = mnCols * sizeof(pRaster[0]);
    memcpy(pRaster, pSrcRaster, nBytesInLine);
    int lastLineOffset = (mnLines - 1) * mnCols;
    memcpy(pRaster + lastLineOffset, pSrcRaster + lastLineOffset, nBytesInLine);

    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        float* pLine = pRaster + iLine * mnCols;
        const float* pSrcLine = pSrcRaster + iLine * mnCols;
        pLine[0] = pSrcLine[0];
        pLine[mnCols - 1] = pSrcLine[mnCols - 1];
    }
}
bool CSmoother::AllocateTempRaster(void)
{
    if (!mpAux)
        mpAux = new unsigned short[mnLines * mnCols];
    if (mpAux)
        return true;
    return false;
}
bool CSmoother::AllocateTempRasterFloat(void)
{
    if (!mpAuxFloat)
        mpAuxFloat = new float[mnLines * mnCols];
    if (mpAuxFloat)
        return true;
    return false;
}

void CSmoother::SetRange(int iFrom, int iTill)
{
    if (iFrom < 0 || iFrom > iTill || iTill >= 9)
        return;

    if (!mbByRange || miFrom != iFrom || miTill != iTill)
    {
        mbByRange = true;
        miFrom = iFrom;
        miTill = iTill;
        mnInRange = miTill - miFrom + 1;
        OnChange();
    }
}

void CSmoother::SetNoRange(void)
{
    if (mbByRange)
    {
        mbByRange = false;
        OnChange();
    }
}

unsigned short CSmoother::GetSortedRangeAvg(int iCol)
{
    // Get Values
    maEnv[0] = mpPrevSrcLine[iCol - 1];
    maEnv[1] = mpPrevSrcLine[iCol];
    maEnv[2] = mpPrevSrcLine[iCol + 1];

    maEnv[3] = mpSrcLine[iCol - 1];
    maEnv[4] = mpSrcLine[iCol];
    maEnv[5] = mpSrcLine[iCol + 1];

    maEnv[6] = mpNextSrcLine[iCol - 1];
    maEnv[7] = mpNextSrcLine[iCol];
    maEnv[8] = mpNextSrcLine[iCol + 1];

    // Sort
    for (int i = 7; i >= 0; i--)
        for (int j = 0; j <= i; j++)
        {
            if (maEnv[j] > maEnv[j + 1])
            {
                unsigned short tmp = maEnv[j];
                maEnv[j] = maEnv[j + 1];
                maEnv[j + 1] = tmp;
            }
        }

    // Compute Range Average
    int sum = maEnv[miFrom];
    for (int iRange = miFrom + 1; iRange <= miTill; iRange++)
        sum += maEnv[iRange];

    return (unsigned short)(sum / mnInRange);
}
float CSmoother::GetSortedRangeAvgFloat(int iCol)
{
    // Get Values
    maEnvFloat[0] = mpPrevSrcLineFloat[iCol - 1];
    maEnvFloat[1] = mpPrevSrcLineFloat[iCol];
    maEnvFloat[2] = mpPrevSrcLineFloat[iCol + 1];

    maEnvFloat[3] = mpSrcLineFloat[iCol - 1];
    maEnvFloat[4] = mpSrcLineFloat[iCol];
    maEnvFloat[5] = mpSrcLineFloat[iCol + 1];

    maEnvFloat[6] = mpNextSrcLineFloat[iCol - 1];
    maEnvFloat[7] = mpNextSrcLineFloat[iCol];
    maEnvFloat[8] = mpNextSrcLineFloat[iCol + 1];

    // Sort
    for (int i = 7; i >= 0; i--)
        for (int j = 0; j <= i; j++)
        {
            if (maEnvFloat[j] > maEnvFloat[j + 1])
            {
                float tmp = maEnvFloat[j];
                maEnvFloat[j] = maEnvFloat[j + 1];
                maEnvFloat[j + 1] = tmp;
            }
        }

    // Compute Range Average
    float sum = maEnvFloat[miFrom];
    for (int iRange = miFrom + 1; iRange <= miTill; iRange++)
        sum += maEnvFloat[iRange];

    return sum / mnInRange;
}

void CSmoother::Print(FILE * pf)
{
    if (!pf)
        return;

    fprintf (pf, "<CSmoother::Print> mSmoothFactor %.3f (miUpdate %d)\n",
        mSmoothFactor, miUpdate);
    if (mbByRange)
        fprintf (pf, "Smooth by range [%d - %d]\n", miFrom, miTill);
}
void CSmoother::Dump(const unsigned short* pRaster, const char* zText)
{
    static int cnt = 0;
    char zName[256];
    sprintf_s(zName, "%s\\smoother_%03d_%03d_factor%d_%s_matrix%d.short.TImage",
        (const char*)CMyImage::GetDumpDir(), umi, ++cnt, (int)(mSmoothFactor * 100.0f + 0.5f), zText, mnLines);
    FILE* pf = MyFOpen(zName, "wb");
    if (!pf)
        return;

    fwrite(pRaster, sizeof(unsigned short), mnLines * mnCols, pf);
    fclose(pf);
}
void CSmoother::DumpFloat(const float* pRaster, const char* zText)
{
    static int cnt = 0;
    char zName[256];
    sprintf_s(zName, "%s\\smoother_%03d_%03d_factor%d_%s_matrix%d.float.TImage",
        (const char*)CMyImage::GetDumpDir(), umi, ++cnt, (int)(mSmoothFactor * 100.0f + 0.5f), zText, mnLines);
    FILE* pf = MyFOpen(zName, "wb");
    if (!pf)
        return;

    fwrite(pRaster, sizeof(pRaster[0]), mnLines * mnCols, pf);
    fclose(pf);
}
