#include "StdAfx.h"
#include "ZoomPanParams.h"
#include "MetaDataBase.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\MyMath.h"

float CZoomPanParams::MOUSE_PAN_FACTOR = 1.00f;
float CZoomPanParams::MOUSE_PAN_MAX = 5.0f;
EZoomMode CZoomPanParams::umeDefaultMode = ZOOM_BILINEAR;
int CZoomPanParams::MAX_ZOOM_FACTOR = 10;
float CZoomPanParams::MIN_ZOOM_FACTOR = 0.001f;

// Accumulative initialization factor
float CZoomPanParams::umInitialZoomFactor = 0;
float CZoomPanParams::umInitialScreenZoomFactor = 1.00f;
float CZoomPanParams::umInitialMmPerPix = 1.00f;
CZoomPanParams *CZoomPanParams::umpCommonZoom = NULL;
bool CZoomPanParams::umbInitializing = true;

CZoomPanParams::CZoomPanParams(const char *zName)
: CDependant (zName)
, mXShiftMM(0)
, mYShiftMM(0)
, mMmPerPixel(1.0f)
, mbEnableZoom(true)
, meZoomMode(umeDefaultMode)
, mbMmPerPixelInitialized(false)
{
}
CZoomPanParams::CZoomPanParams(CZoomPanParams &other)
: CDependant (other)
, mXShiftMM(other.mXShiftMM)
, mYShiftMM(other.mYShiftMM)
, mMmPerPixel(other.mMmPerPixel)
, mbEnableZoom(other.mbEnableZoom)
, meZoomMode(umeDefaultMode)
, mbMmPerPixelInitialized(other.mbMmPerPixelInitialized)
{
}
CZoomPanParams::CZoomPanParams(CXMLParseNode *pZoomXml)
: CDependant (pZoomXml)
, mXShiftMM(0)
, mYShiftMM(0)
, mMmPerPixel(1.0f)
, mbEnableZoom(true)
, meZoomMode(umeDefaultMode)
, mbMmPerPixelInitialized(false)
{
    pZoomXml->GetValue("enable_zoom", mbEnableZoom);
	bool bBiCubic;
    if (pZoomXml->GetValue("bicubic", bBiCubic))
		if (bBiCubic)
			meZoomMode = ZOOM_BICUBIC;
	bool bDuplicate;
    if (pZoomXml->GetValue("duplicate", bDuplicate))
		if (bDuplicate)
			meZoomMode = ZOOM_DUP;
    pZoomXml->GetValue("MmPerPixel", mMmPerPixel);
    pZoomXml->GetValue("XShiftMM", mXShiftMM);
    pZoomXml->GetValue("YShiftMM", mYShiftMM);
	mbMmPerPixelInitialized = true;
}
CZoomPanParams::~CZoomPanParams(void)
{
}
CZoomPanParams &CZoomPanParams::operator = (const CZoomPanParams &other)
{
    mXShiftMM = other.mXShiftMM;
    mYShiftMM = other.mYShiftMM;
    mMmPerPixel = other.mMmPerPixel;
    mbEnableZoom = other.mbEnableZoom;
    meZoomMode = other.meZoomMode;
	mbMmPerPixelInitialized = other.mbMmPerPixelInitialized;
	return *this;
}
void CZoomPanParams::SetDuplicateAsDefault(void)
{
	umeDefaultMode = ZOOM_DUP;
}
float CZoomPanParams::GetZoomFactor(CMetaDataBase * pData)
{
    if (!pData)
        return 1.0f / mMmPerPixel;
    return pData->MmPerPixelWidth() / mMmPerPixel;
}
void CZoomPanParams::SetZoomFactor(CMetaDataBase * pData, float factor)
{
    if (factor < 0.01)
        return;

    if (!pData)
        mMmPerPixel = 1.0f / factor;
    else
	{
        mMmPerPixel = pData->MmPerPixelWidth() / factor;
		mbMmPerPixelInitialized = true;
	}
	if (umbInitializing)
		umInitialMmPerPix = mMmPerPixel;
    OnChange();
}
void CZoomPanParams::SetMode(EZoomMode eZoomMode)
{
    if (meZoomMode == eZoomMode)
        return;

    meZoomMode = eZoomMode;
    OnChange();
}
void CZoomPanParams::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope graph("zoom_params",xmlDump);
    
    CNamedObject::SaveState(xmlDump);
    if (mDumpCount)
        return;

    xmlDump.Write("enable_zoom", mbEnableZoom);
	if (meZoomMode == ZOOM_DUP)
	    xmlDump.Write("duplicate", true);
	else if (meZoomMode == ZOOM_BICUBIC)
	    xmlDump.Write("bicubic", true);
    xmlDump.Write("MmPerPixel", mMmPerPixel);
    xmlDump.Write("XShiftMM", mXShiftMM);
    xmlDump.Write("YShiftMM", mYShiftMM);
}
bool CZoomPanParams::UpdateShift(CSize size, CMetaDataBase *pData)
{
    float xZoom = pData->MmPerPixelWidth() / mMmPerPixel;
    float yZoom = pData->MmPerPixelHeight() / mMmPerPixel;

    float deltaX = (size.cx * MOUSE_PAN_FACTOR) / xZoom;
    float deltaY = (size.cy * MOUSE_PAN_FACTOR) / yZoom;

	CMyMath::Clip(-MOUSE_PAN_MAX, deltaX, MOUSE_PAN_MAX);
	CMyMath::Clip(-MOUSE_PAN_MAX, deltaY, MOUSE_PAN_MAX);

    float newXShift = mXShiftMM - deltaX;
    float newYShift = mYShiftMM - deltaY;
    float dataXMM = pData->GetWidthMM();
    float dataYMM = pData->GetHeightMM();
    if (dataYMM < 0.0f)
        dataYMM = -dataYMM;

	CMyMath::Clip(- dataXMM / 2, newXShift, dataXMM / 2);
	CMyMath::Clip(- dataYMM / 2, newYShift, dataYMM / 2);

    float diffX = abs(newXShift - mXShiftMM);
    float diffY = abs(newYShift - mYShiftMM);
    if (diffX + diffY < 0.001)
        return false;

    mXShiftMM = newXShift;
    mYShiftMM = newYShift;
    OnChange();
    return true;
}
void CZoomPanParams::MultiplyZoomFactor(float multiplier)
{
	MultiplyMmPerPixel(1.0f / multiplier);
}
void CZoomPanParams::MultiplyMmPerPixel(float multiplier, CMetaDataBase *pData)
{
	CMyMath::Clip(1, MAX_ZOOM_FACTOR, 100);

    mMmPerPixel *= multiplier;
	mbMmPerPixelInitialized = true;

	if (pData)
	{
		float mmPerPixWidth = pData->MmPerPixelWidth();
		float mmPerPixHeight = pData->MmPerPixelHeight();
		float maxMmPerPixel = max(mmPerPixWidth, mmPerPixHeight) * MAX_ZOOM_FACTOR;
		float minMmPerPixel = min(mmPerPixWidth, mmPerPixHeight) / MAX_ZOOM_FACTOR;
		CMyMath::Clip(minMmPerPixel, mMmPerPixel, maxMmPerPixel);
	}
    OnChange();
}
void CZoomPanParams::SetZoomAndShift(float mmPerPix, float shiftX, float shiftY)
{
	mMmPerPixel = mmPerPix;
	mXShiftMM = shiftX;
	mYShiftMM = shiftY;
	if (umbInitializing)
		umInitialMmPerPix = mMmPerPixel;
	mbMmPerPixelInitialized = true;
    OnChange();
}
void CZoomPanParams::SetZoomFactorAndShift(float zoom, float shiftX, float shiftY)
{
	if (zoom < 0.01f)
		return;

	mMmPerPixel = 1 / zoom;
	mXShiftMM = shiftX;
	mYShiftMM = shiftY;
	if (umbInitializing)
		umInitialMmPerPix = mMmPerPixel;
	mbMmPerPixelInitialized = true;
    OnChange();
}
void CZoomPanParams::SetShift(float shiftX, float shiftY)
{
	mXShiftMM = shiftX;
	mYShiftMM = shiftY;
    OnChange();
}
void CZoomPanParams::SetMmPerPixel(float value, bool bInitialized)
{
	mMmPerPixel = value;
	if (umbInitializing)
		umInitialMmPerPix = mMmPerPixel;
	if (bInitialized)
		mbMmPerPixelInitialized = true;
    OnChange();
}
void CZoomPanParams::SetInitialScreenZoomFactor(float factor)
{
	umInitialScreenZoomFactor = factor;
}
float CZoomPanParams::GetInitialZoom(float *poZoom)
{
	if (umInitialZoomFactor <= MIN_ZOOM_FACTOR)
		return 0;
	if (poZoom)
		*poZoom = umInitialZoomFactor;
	return umInitialZoomFactor;
}
void CZoomPanParams::SetInitialZoom(float zoomFactor)
{
	if (umbInitializing)
		umInitialZoomFactor = zoomFactor;
}
void CZoomPanParams::SetCommonZoom(CZoomPanParams *pCommonZoom)
{
	if (!umpCommonZoom)
		umpCommonZoom = pCommonZoom;
}
CZoomPanParams *CZoomPanParams::GetCommonZoom(void)
{
	return umpCommonZoom;
}
void CZoomPanParams::OnStartFirstPaint(void)
{
	if (!umbInitializing)
		return;
	umbInitializing = false;

	if (umpCommonZoom)
	{
		float selectedFactor = umInitialScreenZoomFactor;
		if (umInitialZoomFactor >= MIN_ZOOM_FACTOR)
			selectedFactor = umInitialZoomFactor;

		if (selectedFactor != 1.0f)
		{
			umpCommonZoom->SetMmPerPixel(umInitialMmPerPix / selectedFactor);
		}
	}
}
