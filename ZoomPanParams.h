#pragma once
#include "Dependant.h"
#include "MyImage.h"

class AFX_EXT_CLASS CZoomPanParams :
    public CDependant
{
public:
    CZoomPanParams(const char *zName);
    CZoomPanParams(CZoomPanParams &other);
    CZoomPanParams(class CXMLParseNode *pZoomXml);
    ~CZoomPanParams(void);

	CZoomPanParams &operator = (const CZoomPanParams &other);

	friend class CZoomParamsDlg;
	friend class CZoomer;

	float XShiftMM(void)const {return mXShiftMM;}
	float YShiftMM(void)const {return mYShiftMM;}
	float MmPerPixel(void)const {return mMmPerPixel;}

private:
    float mXShiftMM;
    float mYShiftMM;
    float mMmPerPixel;
	bool mbMmPerPixelInitialized;
    bool mbEnableZoom;
    EZoomMode meZoomMode;

public:
	bool IsInitialized(void){return mbMmPerPixelInitialized;}
    void Enable(void){ mbEnableZoom = true; }
    void Disable(void){ mbEnableZoom = false; }
    bool IsEnabled(void){return mbEnableZoom;}
    bool IsDisabled(void){return !mbEnableZoom;}
	bool IsDuplicate(void){return meZoomMode == ZOOM_DUP;}
	bool IsBiCubic(void){return meZoomMode == ZOOM_BICUBIC;}
	EZoomMode GetMode(void){return meZoomMode;}
	void SetMode(EZoomMode eZoomMode);
	void SetZoomAndShift(float mmPerPix, float shiftX, float shiftY);
	void SetZoomFactorAndShift(float zoom, float shiftX, float shiftY);
	void SetMmPerPixel(float value, bool bInitialized = false);
	void SetShift(float shiftX, float shiftY);

    float GetZoomFactor(class CMetaDataBase * pData);
    void SetZoomFactor(class CMetaDataBase * pData, float factor);
    void SaveState(class CXMLDump & xmlDump);
    bool UpdateShift(CSize size, CMetaDataBase *pData);
	static void SetDuplicateAsDefault(void);
	void MultiplyMmPerPixel(float multiplier, class CMetaDataBase *pData = NULL);
	void MultiplyZoomFactor(float multiplier);
	static int MAX_ZOOM_FACTOR;
	static float MIN_ZOOM_FACTOR;

	static void SetInitialScreenZoomFactor(float factor);
	static void SetInitialZoom(float zoomFactor);
	static float GetInitialZoom(float *poZoom = NULL);
	static void SetCommonZoom(CZoomPanParams *pCommonZoom);
	static CZoomPanParams *GetCommonZoom(void);
	static void OnStartFirstPaint(void);

private:

    static float MOUSE_PAN_FACTOR;
    static float MOUSE_PAN_MAX;

	static EZoomMode umeDefaultMode;

	// Accumulative initialization factor
	static float umInitialZoomFactor;
	static float umInitialScreenZoomFactor;
	static float umInitialMmPerPix;
	static CZoomPanParams *umpCommonZoom;
	static bool umbInitializing;
};
