#pragma once
#include "NamedObject.h"
#include "DataCoordinates.h"
#include "TImage.h"
#include "ZoomPanParams.h"

class AFX_EXT_CLASS CZoomer :
	public CNamedObject
{
public:
	CZoomer(void);
	virtual ~CZoomer(void);

//private:
	static int umDebug;
	static bool umbDump;
	static bool umbQuite;
	static bool umbErrorOnFewZoomdLines;

	template<typename T>
    static bool Zoom(CTImage<T> &zoomedRaster, // Pointer to raster containing the Zoomed target
								class CMyImage *pSrc, // Source image
								class CZoomPanParams *pParams,
								EZoomMode eMode = ZOOM_BILINEAR, 
								T fillValue = 0, 
								CRect *opZoomedRect = NULL);
	
	static void SetQuite(void);
	static void ReadRegistry(class CMyRegistry &myReg);

private:
	static void ReReadRegistry(void);
	static CDataCoordinates ComputeDataCoo(float xFromScreenCenter, float yFromScreenCenter, 
		class CZoomPanParams *pParams, class CMyImage *pImage);

	static void OnError(const char *zDesc);

	template<typename T>
    static void ZoomByMode(CTImage<T> &zoomedRaster, 
								class CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
                                CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
                                EZoomMode eMode);

    static void ZoomInterpolate(float *pZoomedRaster, // Pointer to raster containing the Zoomed target
								class CMyImage *mpSrc, // Source image
								CDataCoordinates &wantedStart, // Coordinate of zoomed start point in src
                                CDataCoordinates &wantedEnd, // Coordinate of zoomed end point in src
                                CRect &zoomedRect, // Zoom target in zoomed raster
                                int rasterLineLen,
								bool bCubic = false); // Length of zoomed raster

	template<typename T>
    static void ZoomDuplicate(T *pZoomedRaster, 
								class CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
                                CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
                                int rasterLineLen);

	static void BiLinearZoomRaster(CMyImage *mpSrc,
								CDataCoordinates &wantedStart,
								CDataCoordinates &wantedEnd,
                                CRect &zoomedRect,
								const int *pFirst,
								const float *pWeights,
								float *pZoomed,
                                int rasterLineLen,
								float yDelta, FILE *pfLog = NULL);

};
template
bool AFX_EXT_CLASS CZoomer::Zoom(CTImage<float> &zoomedRaster, // Pointer to raster containing the Zoomed target
								class CMyImage *mpSrc, // Source image
								CZoomPanParams *pParams,
								EZoomMode eMode, float fillValue,
								CRect *opZoomedRect);
template
bool AFX_EXT_CLASS CZoomer::Zoom(CTImage<S_RGB> &zoomedRaster, // Pointer to raster containing the Zoomed target
								class CMyImage *mpSrc, // Source image
								CZoomPanParams *pParams,
								EZoomMode eMode, S_RGB fillValue,
								CRect *opZoomedRect);