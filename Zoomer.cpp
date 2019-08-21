#include "StdAfx.h"
#include "Zoomer.h"
#include "BiCubic.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\MyRegistry.h"

int CZoomer::umDebug = 0;
bool CZoomer::umbDump = false;
bool CZoomer::umbQuite = false;
bool CZoomer::umbErrorOnFewZoomdLines = false;

CZoomer::CZoomer(void)
{
}

CZoomer::~CZoomer(void)
{
}
void CZoomer::SetQuite(void)
{
	umbQuite = true;
}
template<typename T>
bool CZoomer::Zoom(CTImage<T> &zoomedRaster, // Pointer to raster containing the Zoomed target
								class CMyImage *mpSrc, // Source image
								CZoomPanParams *pParams,
								EZoomMode eMode, T fillValue,
								CRect *opZoomedRect)
{
	if (umbDump)
		mpSrc->Dump();
	CLogFile log;
	if (umDebug)
	{
		ReReadRegistry();
		if (umDebug & 0x2)
		{
			static int count = 0;
			log.OpenIndexed("Zoom", "CZoomer__Zoom", count++);
		}
	}

	int nTargetLines = zoomedRaster.GetNLines();
	int nTargetCols = zoomedRaster.GetNCols();
	CRect zoomedRect(0, 0, nTargetCols - 1, nTargetLines - 1);
    // Find zoom factors
	zoomedRaster.Set1MmPerPixel(pParams->mMmPerPixel);
    float xZoom = mpSrc->mMmPerPixelWidth / pParams->mMmPerPixel;
    float yZoom = mpSrc->mMmPerPixelHeight / pParams->mMmPerPixel;

	float halfScreenCols = nTargetCols / 2.0f;
	float halfScreenLines = nTargetLines / 2.0f;
	CDataCoordinates wantedStart = ComputeDataCoo(-halfScreenCols, -halfScreenLines, pParams, mpSrc); // Coordinate of zoomed start point in src
	CDataCoordinates wantedEnd = ComputeDataCoo(halfScreenCols, halfScreenLines, pParams, mpSrc); // Coordinate of zoomed end point in src
    //if (log)
    //{
    //}
    if (log)
    {
		fprintf (log.mpf, "zoomedRaster nLines %d, nCols %d\n", nTargetLines, nTargetCols);
        fprintf (log.mpf, "mpSrc->mMmPerPixelWidth  %f \n", mpSrc->mMmPerPixelWidth);
        fprintf (log.mpf, "mpSrc->mMmPerPixelHeight %f \n", mpSrc->mMmPerPixelHeight);
        fprintf (log.mpf, "pParams->mMmPerPixel     %f \n", pParams->mMmPerPixel);
        fprintf (log.mpf, "xZoom %f \n", xZoom);
        fprintf (log.mpf, "yZoom %f \n", yZoom);
        fprintf (log.mpf, "\n");
		fprintf (log.mpf, "zoomedRect x [%d - %d]\n", zoomedRect.right, zoomedRect.left);
		fprintf (log.mpf, "zoomedRect y [%d - %d]\n", zoomedRect.top, zoomedRect.bottom);
        fprintf (log.mpf, "DATA wantedStart [%f %f]\n", wantedStart.fx, wantedStart.fy);
        fprintf (log.mpf, "DATA wantedEnd   [%f %f]\n", wantedEnd.fx, wantedEnd.fy);
        fprintf (log.mpf, "\n");
		zoomedRaster.DebugPrint(log.mpf);
    }

    // decide actual area to zoom
    bool bPartial = false;
    if (wantedStart.fx < 0)
    {
        zoomedRect.left += (int)((-wantedStart.fx) * xZoom + 0.5f);
        wantedStart.fx = 0;
        bPartial = true;
    }
    if (wantedStart.fy < 0)
    {
        //if (log)
        //    fprintf (log.mpf, "wantedStart.fy %f\n", wantedStart.fy);
        zoomedRect.top += (int)((-wantedStart.fy) * yZoom + 0.5f);
        wantedStart.fy = 0;
        bPartial = true;
    }

	int nSrcCols = mpSrc->GetNCols();
    if (wantedEnd.fx > nSrcCols - 1)
    {
        float delta = wantedEnd.fx - (nSrcCols - 1);
        zoomedRect.right -= (int)(delta * xZoom + 0.5f);
		if (zoomedRect.right < zoomedRect.left)
			zoomedRect.right = zoomedRect.left;
        wantedEnd.fx = (float)(nSrcCols - 1);
        bPartial = true;
    }

	int nSrcLines = mpSrc->GetNLines();
    if (wantedEnd.fy > nSrcLines - 1)
    {
		if (wantedStart.fy == 0)
		{
			zoomedRect.bottom = zoomedRect.top + (int)((nSrcLines - 1) * yZoom + 0.5f);
		}
		else
		{
	        float delta = wantedEnd.fy - (nSrcLines - 1);
		    zoomedRect.bottom -= (int)(delta * yZoom + 0.5f);
		}
		if (zoomedRect.bottom > (nTargetLines - 1))
			zoomedRect.bottom = (nTargetLines - 1);
		if (zoomedRect.bottom < zoomedRect.top)
			zoomedRect.bottom = zoomedRect.top;
        wantedEnd.fy = (float)(nSrcLines - 1);
        bPartial = true;
    }
    if (zoomedRect.top < 0)
    {
        OnError("final zoomedRect.top < 0");
        return false;
    }

    if (bPartial)
	{
		if (fillValue)
			zoomedRaster.Fill(fillValue);
		else
			zoomedRaster.Zero();
	}

    // Check what is left to zoom, if any
	if (umbErrorOnFewZoomdLines)
	{
		int nZoomedLines = zoomedRect.bottom - zoomedRect.top + 1;
		if (nZoomedLines < 2 && mpSrc->GetNLines() > 1)
		{
			static int unErr = 0;
			if (!unErr++)
				OnError("nZoomedLines < 2");
			return false;
		}
	}
    if (log)
    {
		fprintf(log.mpf,"zoomedRect x [%d - %d]\n", zoomedRect.right, zoomedRect.left);
		fprintf(log.mpf,"zoomedRect y [%d - %d]\n", zoomedRect.top, zoomedRect.bottom);
		fprintf(log.mpf,"\n");
	}

	ZoomByMode(zoomedRaster, mpSrc, wantedStart, wantedEnd, zoomedRect, eMode);

	if (opZoomedRect)
		*opZoomedRect = zoomedRect;

	if (umbDump)
		zoomedRaster.Dump();
	return true;
}
template<>
void CZoomer::ZoomByMode(CTImage<S_RGB> &zoomedRaster, 
								class CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
                                CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
                                EZoomMode /*eMode*/)
{
	ZoomDuplicate(zoomedRaster.GetData(), mpSrc, 
		wantedStart, wantedEnd, zoomedRect, zoomedRaster.GetNCols());
}
template<>
void CZoomer::ZoomByMode(CTImage<float> &zoomedRaster, 
								class CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
                                CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
                                EZoomMode eMode)
{
	switch (eMode)
	{
	case ZOOM_DUP:
		ZoomDuplicate(zoomedRaster.GetData(), mpSrc, 
			wantedStart, wantedEnd, zoomedRect, zoomedRaster.GetNCols());
		break;
	case ZOOM_BICUBIC:
		ZoomInterpolate(zoomedRaster.GetData(), mpSrc, 
			wantedStart, wantedEnd, zoomedRect, zoomedRaster.GetNCols(), true);
		break;
	default:
		ZoomInterpolate(zoomedRaster.GetData(), mpSrc, 
			wantedStart, wantedEnd, zoomedRect, zoomedRaster.GetNCols());
	}
}
CDataCoordinates CZoomer::ComputeDataCoo(float xFromScreenCenter, float yFromScreenCenter, 
		CZoomPanParams *pParams, CMyImage *pImage)
{
    float MmPerPixScreen = pParams->mMmPerPixel;
    float drfx = xFromScreenCenter * MmPerPixScreen / pImage->MmPerPixelWidth();
    float drfy = yFromScreenCenter * MmPerPixScreen / pImage->MmPerPixelHeight();

    float shiftX = pParams->mXShiftMM / pImage->MmPerPixelWidth();
    float shiftY = pParams->mYShiftMM / pImage->MmPerPixelHeight();

    CFloatCoordinates dataCenter;
    dataCenter = pImage->GetCenter();
    float dataCooX = drfx + dataCenter.fx + shiftX;
    float dataCooY = drfy + dataCenter.fy + shiftY;
	return CDataCoordinates(*pImage, dataCooX, dataCooY);
}
void CZoomer::OnError(const char *zDesc)
{
	if (!umbQuite)
		CMyWindows::MessBox(zDesc,"Zoom Error");
}
void CZoomer::BiLinearZoomRaster(CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
								CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
								const int *pFirst,
								const float *pWeights,
								float *pZoomed,
                                int rasterLineLen,
								float yDelta,
								FILE *pfLog)
{
    int zoomedLineLen = zoomedRect.right - zoomedRect.left + 1;
	if (zoomedLineLen < 1)
		return;
	//int zoomLineNIntervals = zoomedLineLen > 1 ? zoomedLineLen - 1 : 1;

    // Initialize Weighed line buffer
    int dataLineLen = (int)(wantedEnd.fx - ((int)wantedStart.fx) + 2);
    float *pWLine = new float[dataLineLen+1];
	pWLine[dataLineLen] = 0; // Pad to avoid margins error
	if (pfLog)
	{
		fprintf(pfLog,"zoomedRect x [%d - %d]\n", zoomedRect.right, zoomedRect.left);
		fprintf(pfLog,"zoomedRect y [%d - %d]\n", zoomedRect.top, zoomedRect.bottom);
		fprintf(pfLog,"<BiLinearZoomRaster> On Entry pZoomed %p rasterLineLen %d\n", pZoomed, rasterLineLen);
	}

    // Interpolate zoomed raster
    for (int iLine = zoomedRect.top; iLine <= zoomedRect.bottom; iLine++)
    {
        mpSrc->FillWeighedLine (pWLine, dataLineLen, wantedStart);

        const float *pWeightsUse = pWeights;
        const int *pFirstUse = pFirst;
        for (int iZoomed = 0; iZoomed < zoomedLineLen; iZoomed++)
        {
            int iFirst = *pFirstUse++;
            float f1 = pWLine[iFirst] * *pWeightsUse++;
            pZoomed[iZoomed] = f1 + pWLine[iFirst+1] * *pWeightsUse++;
        }
        pZoomed += rasterLineLen;
        wantedStart.fy += yDelta;
    }

    // Delete temporary buffers
	if (pfLog)
		fprintf(pfLog,"<BiLinearZoomRaster> On Exit pZoomed %p\n", pZoomed);
    delete pWLine;
}
void CZoomer::ZoomInterpolate(float *pZoomedRaster, CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
                                CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
                                int rasterLineLen,
								bool bCubic)
{
    int zoomedLineLen = zoomedRect.right - zoomedRect.left + 1;
    if (zoomedLineLen < 1)
        return;
    int nZoomedLines = zoomedRect.bottom - zoomedRect.top + 1;
    if (nZoomedLines < 1)
        return;

    float *pZoomed = pZoomedRaster + zoomedRect.top * rasterLineLen + zoomedRect.left;

    // Get pointer to start of zoomed data
    static FILE *upfLog = NULL;
    if (!upfLog && (umDebug & 0x4))
	{
		static int count = 0;
        upfLog = CMyWindows::FOpenLogFile ("Zoom","ZoomInterpolate", count++);
	}

    // Get Zoom Steps
	int zoomInLineNIntervals = zoomedLineLen > 1 ? zoomedLineLen - 1 : 1;
	int zoomLinesNIntervals = nZoomedLines > 1 ? nZoomedLines - 1 : 1;
    float startXPos = wantedStart.fx - (int)wantedStart.fx;
    float xDelta = (wantedEnd.fx - wantedStart.fx) / zoomInLineNIntervals;
    float yDelta = (wantedEnd.fy - wantedStart.fy) / zoomLinesNIntervals;

    if (upfLog)
    {
        fprintf (upfLog, "<CZoomer::ZoomInterpolate>\n");
        fprintf (upfLog, "pZoomedRaster %p\n", pZoomedRaster);
        fprintf (upfLog, "Wanted Start [x %f, y %f] End [x %f, y %f]\n",
            wantedStart.fx, wantedStart.fy, wantedEnd.fx, wantedEnd.fy);
        fprintf (upfLog, "zoomedRect.top %d - %d left %d - %d\n", 
            zoomedRect.top, zoomedRect.bottom, zoomedRect.left, zoomedRect.right);
        fprintf (upfLog, "pZoomed %p\n", pZoomed);
        fprintf (upfLog, "rasterLineLen %d\n", rasterLineLen);
        fprintf (upfLog, "zoomedLineLen %d\n", zoomedLineLen);
        fprintf (upfLog, "nZoomedLines %d\n", nZoomedLines);
        fprintf (upfLog, "\n");
        fprintf (upfLog, "xDelta    %f (= %f / %d)\n", xDelta, (wantedEnd.fx - wantedStart.fx), zoomInLineNIntervals);
        fprintf (upfLog, "yDelta    %f (= %f / %d)\n", yDelta, (wantedEnd.fy - wantedStart.fy), zoomLinesNIntervals);
        fprintf (upfLog, "startXPos %f\n", startXPos);
        fprintf (upfLog, "\n");
        fflush(upfLog);
    }

    int *pFirst = new int [zoomedLineLen];
    float *pWeights = new float [zoomedLineLen*2];
    float xPos = startXPos;
    for (int iZoomed = 0; iZoomed < zoomedLineLen; iZoomed++)
    {
        int iFirst = (int)xPos;
        pFirst[iZoomed] = iFirst;

        float fraction = xPos - (float)iFirst;
        pWeights[iZoomed*2] = 1.0f - fraction;
        pWeights[iZoomed*2+1] = fraction;
        xPos += xDelta;
    }

	if (bCubic)
		CBiCubic::ZoomRaster(mpSrc,
									wantedStart,
									wantedEnd,
									zoomedRect,
									pFirst,
									pWeights,
									pZoomed,
									rasterLineLen,
									yDelta);
	else
		BiLinearZoomRaster(mpSrc,
									wantedStart,
									wantedEnd,
									zoomedRect,
									pFirst,
									pWeights,
									pZoomed,
									rasterLineLen,
									yDelta, upfLog);

	if (upfLog)
	{
        fprintf (upfLog, "---\n");
        fflush(upfLog);
		fclose(upfLog);
		upfLog = NULL;
	}
    delete pWeights;
    delete pFirst;
}
template<typename T>
void CZoomer::ZoomDuplicate(T *pZoomedRaster, CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
                                CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
                                int rasterLineLen)
{
    int zoomedLineLen = zoomedRect.right - zoomedRect.left + 1;
    if (zoomedLineLen < 1)
        return;

    static FILE *upfLog = NULL;
    if (!upfLog && (umDebug & 0x8))
	{
		static int count = 0;
        upfLog = CMyWindows::FOpenLogFile ("Zoom","CMetaData_Duplicate", count++);
	}

    // Get pointer to start of zoomed data
    T *pZoomed = pZoomedRaster + zoomedRect.top * rasterLineLen + zoomedRect.left;
    int nZoomedLines = zoomedRect.bottom - zoomedRect.top + 1;
    if (upfLog)
    {
        //fprintf (upfLog, "\n%s\n", msName);
        fprintf (upfLog, "pZoomedRaster %p\n", pZoomedRaster);
        fprintf (upfLog, "Wanted Start [x %f, y %f] End [x %f, y %f]\n",
            wantedStart.fx, wantedStart.fy, wantedEnd.fx, wantedEnd.fy);
        fprintf (upfLog, "zoomedRect.top %d - %d left %d - %d\n", 
            zoomedRect.top, zoomedRect.bottom, zoomedRect.left, zoomedRect.right);
        fprintf (upfLog, "pZoomed %p\n", pZoomed);
        fprintf (upfLog, "rasterLineLen %d\n", rasterLineLen);
        fprintf (upfLog, "zoomedLineLen %d\n", zoomedLineLen);
        fprintf (upfLog, "nZoomedLines %d\n", nZoomedLines);
        fflush(upfLog);
    }

    // Get Zoom Steps
	int zoomInLineNIntervals = zoomedLineLen > 1 ? zoomedLineLen - 1 : 1;
	int zoomLinesNIntervals = nZoomedLines > 1 ? nZoomedLines - 1 : 1;
    float startXPos = wantedStart.fx - (int)wantedStart.fx;
    float xDelta = (wantedEnd.fx - wantedStart.fx) / zoomInLineNIntervals;
    float yDelta = (wantedEnd.fy - wantedStart.fy) / zoomLinesNIntervals;

    int *pFirst = new int [zoomedLineLen];
    float xPos = startXPos;
    for (int iZoomed = 0; iZoomed < zoomedLineLen; iZoomed++)
    {
        pFirst[iZoomed] = (int)(xPos + 0.5f);
        xPos += xDelta;
    }

    // Initialize Weighed line buffer
    int dataLineLen = (int)(wantedEnd.fx - ((int)wantedStart.fx) + 2);
	if (upfLog)
		fprintf (upfLog, "<CMetaData::ZoomDuplicate> dataLineLen %d\n", dataLineLen);
    T *pSrcLine = new T[dataLineLen+1];
	pSrcLine[dataLineLen] = 0; // Pad extra

    // Interpolate zoomed raster
    for (int iLine = zoomedRect.top; iLine <= zoomedRect.bottom; iLine++)
    {
        mpSrc->GetNearestLine (pSrcLine, dataLineLen, wantedStart);
        int *pFirstUse = pFirst;
        for (int iZoomed = 0; iZoomed < zoomedLineLen; iZoomed++)
        {
            int iFirst = *pFirstUse++;
            pZoomed[iZoomed] = pSrcLine[iFirst];
        }
        pZoomed += rasterLineLen;
        wantedStart.fy += yDelta;
    }

	if (upfLog)
	{
		fflush(upfLog);
		fclose(upfLog);
		upfLog = NULL;
	}
    // Delete temporary buffers
    delete pSrcLine;
    delete pFirst;
}
void CZoomer::ReadRegistry(CMyRegistry &myReg)
{
	myReg.Get("b_zoom_debug", umDebug);
	myReg.Get("b_zoom_dump", umbDump);
}
void CZoomer::ReReadRegistry(void)
{
	CMyRegistry myReg;
	ReadRegistry(myReg);
}