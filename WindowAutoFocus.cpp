#include "StdAfx.h"
#include "WindowAutoFocus.h"

bool CWindowAutoFocus::umbDebug = false;
float CWindowAutoFocus::umAutoFocusSharpnessFactor = 2.0;

CWindowAutoFocus::CWindowAutoFocus(void)
{
}
CWindowAutoFocus::~CWindowAutoFocus(void)
{
}
void CWindowAutoFocus::SetDebug(void)
{
	umbDebug = true;
}
float CWindowAutoFocus::GetSharpnessFactor(void)
{
	return umAutoFocusSharpnessFactor;
}
void CWindowAutoFocus::SetSharpnessFactor(float factor)
{
	umAutoFocusSharpnessFactor = factor;
}

template bool AFX_EXT_CLASS CWindowAutoFocus::RecommendAutoFocus(CTImage<float> * pRaster, 
										  CRect rect,
										  float &oCenter, float &oWidth, float *poRatioNotZero);

template bool AFX_EXT_CLASS CWindowAutoFocus::RecommendAutoFocus(CTImage<short> * pRaster, 
										  CRect rect,
										  short &oCenter, short &oWidth, float *poRatioNotZero);

template<typename T>
bool AFX_EXT_CLASS CWindowAutoFocus::RecommendAutoFocus(CTImage<T> * pRaster, CRect rect,
										  T &oCenter, T &oWidth, float *poRatioNotZero)
{
    if (!pRaster)
        return false;

    //static int count = 0;
    //pRaster->Dump("AutoFocus", ++count);
    CLogFile log;
    if (umbDebug)
        log.Open(pRaster->msName + "_SetAutoFocus");
    // Find Min and Max
    T min = pRaster->GetValue (rect.left, rect.top);
    T max = min;
    int n = 0;

	int yStep = 2;
	if (rect.bottom - rect.top > 100)
		yStep = 10;
	int xStep = 2;
	if (rect.right - rect.left > 100)
		xStep = 10;

    for (int y = rect.top; y < rect.bottom; y += yStep)
    {
        for (int x = rect.left; x < rect.right; x += xStep)
        {
            T value = pRaster->GetValue (x,y);
            if (value < min)
                min = value;
            else if (value > max)
                max = value;
            n++;
        }
    }

    if (log)
        fprintf (log.mpf, "n %d min %f max %f\n", n, (float)min, (float)max);

    if (max == min) // Is there any data?
    {
		float absVal = abs((float)min);
        oWidth = 10;
		if (absVal > 0)
		{
			if (absVal < 0.0001f)
				oWidth = (T)0.001f;
			else if (absVal < 0.001f)
				oWidth = (T)0.01f;
			else if (absVal < 0.1f)
				oWidth = 1;
			else if (absVal >= 1000)
				oWidth = 100;
		}
        oCenter = min;
        return true;
    }

    // Compute histogram
    T span = max - min;
    const int N_HIST = 64;
    float dHist = (float)span / N_HIST;
    int aHist [N_HIST];
    for (int i = 0; i < N_HIST; i++)
        aHist[i] = 0;

    for (int y = rect.top; y < rect.bottom; y += yStep)
    {
        for (int x = rect.left; x < rect.right; x += xStep)
        {
            T value = pRaster->GetValue (x,y);
			if (!_isnan(value))
			{
				int iHist = (int)(((float)(value - min) / span) * (N_HIST - 1) + 0.5f);
				aHist[iHist]++;
			}
        }
    }

    int nZero = aHist[0];
    int nNotZero = n - aHist[0];
    if (log)
        for (int i = 0; i < N_HIST; i++)
            fprintf (log.mpf, "aHist[%2d] %d\n", i, aHist[i]);

    // Smooth histogram
    int avHist [N_HIST];
    avHist[0] = aHist[0];
    avHist[1] = (aHist[1] * 2 + aHist[2] + 2) / 3;
    avHist[N_HIST - 1] = aHist[N_HIST - 1];
    for (int iAv = 2; iAv < N_HIST - 1; iAv++)
        avHist[iAv] = (aHist[iAv - 1] + aHist[iAv] + aHist[iAv + 1] + 2) / 3;

    aHist[1] = (avHist[1] * 2 + avHist[2] + 2) / 3;
    for (int iAv = 2; iAv < N_HIST - 1; iAv++)
        aHist[iAv] = (avHist[iAv - 1] + avHist[iAv] + avHist[iAv + 1] + 2) / 3;

    if (log)
    {
        fprintf (log.mpf, "\n After Smooth, nZero %d nNotZero %d\n", nZero, nNotZero);
        for (int i = 0; i < N_HIST; i++)
            fprintf (log.mpf, "aHist[%2d] %5d --> %5d\n", i, aHist[i], avHist[i]);
    }

    // find center of histogram
    int sum = 0;
    int iHalf = N_HIST / 2;
    int nHalf = nZero + nNotZero / 2;
    if (log)
        fprintf (log.mpf, "\n Look for half non zero %d\n", nHalf);
    for (int iAccum = 0; iAccum < N_HIST; iAccum++)
    {
        sum += aHist[iAccum];
        if (log)
            fprintf (log.mpf, "iAccum %3d  sum %5d\n", iAccum, sum);
        if (sum > nHalf)
        {
            iHalf = iAccum;
            break;
        }
    }
        
    if (log)
    {
        fprintf (log.mpf, "\nnNotZero %d / %d\n", nNotZero, n);    
        fprintf (log.mpf, "iHalf %d\n", iHalf);    
    }

    // Look for local summit
    while (iHalf > 0 && iHalf < N_HIST - 1)
    {
        int nPrev = aHist[iHalf - 1];
        int nNext = aHist[iHalf + 1];
        if (nPrev > nNext)
        {
            if (nPrev > aHist[iHalf])
                iHalf--;
            else
                break;
        }
        else
        {
            if (nNext > aHist[iHalf])
                iHalf++;
            else
                break;
        }
    }
                
    oCenter = (T)(min + dHist * (iHalf + 0.5));
        
    // Decide width
    int nCutHist = aHist[iHalf] / 4;
    int nWidth = 1;
    while (iHalf - nWidth > 0 && iHalf + nWidth < N_HIST - 1)
    {
        if (aHist[iHalf - nWidth] > nCutHist || aHist[iHalf + nWidth] > nCutHist)
            nWidth++;
        else
            break;
    }
    oWidth = (T)(dHist * nWidth * umAutoFocusSharpnessFactor);
    if (log)
    {
        fprintf (log.mpf, "oCenter %f\n", (float)oCenter);    
        fprintf (log.mpf, "oWidth %f\n", (float)oWidth);
    }
	if (poRatioNotZero)
		*poRatioNotZero = (float)nNotZero / n;
    return true;
}


