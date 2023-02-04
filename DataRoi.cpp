#include "StdAfx.h"
#include ".\dataroi.h"
#include "..\yUtils\MyMath.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\XMLDump.h"

unsigned int CDataRoi::umRoiId = 0;

CDataRoi::CDataRoi(CPosition *pPosition, const char *zName, COLORREF color)
: CGraphicElement (pPosition, zName, color)
, mnLines(0)
, mbEllipse(false)
, mbCircle(false)
, mbFixedCenter(false)
, mbUseAdjustedPointForMask(false)
, mRoiId(++umRoiId)
{
	InitPointsVector();
}
CDataRoi::CDataRoi(class CMyImage *pImage, class CXMLParseNode *pDRXml)
: CGraphicElement (pImage, pDRXml)
, mnLines(0)
, mbEllipse(false)
, mbCircle(false)
, mbFixedCenter(false)
, mbUseAdjustedPointForMask(false)
, mRoiId(++umRoiId)
{
	InitPointsVector();

    if (pDRXml)
    {
        CString sClass(pDRXml->GetFirstDeepString("class", ""));
        if (sClass == "CGEllipse")
            mbEllipse = true;

		if (pDRXml->msName != "DataRoi")
			pDRXml = pDRXml->GetDFS("DataRoi");
		if (pDRXml)
		{
			pDRXml->GetValue("b_ellipse", mbEllipse);
			pDRXml->GetValue("b_circle", mbCircle);
			pDRXml->GetValue("b_fixed_center", mbFixedCenter);
		}
    }
}
CDataRoi::CDataRoi(CDataRoi &other)
: CGraphicElement (other)
, mnLines(0)
, mbEllipse(other.mbEllipse)
, mbCircle(other.mbCircle)
, mbFixedCenter(other.mbFixedCenter)
, mbUseAdjustedPointForMask(false)
, mRoiId(++umRoiId)
{
	InitPointsVector();
}
CDataRoi::~CDataRoi(void)
{
}
CString CDataRoi::GetNamePrefix(void)
{
	if (mbCircle)
		return CString(_T("C"));
	if (mbEllipse)
		return CString(_T("E"));
	return CString(_T("R"));
}
void CDataRoi::InitPointsVector(void)
{
    POSITION pos = mDataPoints.GetHeadPosition();
    for (int i = 0; pos && (i < N_POINTS); i++)
    {
        mapDataPoints[i] = mDataPoints.GetNext(pos);
    }
}
bool CDataRoi::OrDataMaskEllipse (CTImage<bool> &mask)
{
    int nCols = mask.GetNCols();
    int nLines = mask.GetNLines();

    int iStartLine = (int)(maDataPointsForStat[1].fy + 0.5f);
    int iEndLine = (int)(maDataPointsForStat[3].fy + 0.5f);
    int iStartPix = (int)(maDataPointsForStat[0].fx + 0.5f);
    int iEndPix = (int)(maDataPointsForStat[2].fx + 0.5f);

    float centerX = (maDataPointsForStat[0].fx + maDataPointsForStat[2].fx) / 2.0f;
    float centerY = (maDataPointsForStat[1].fy + maDataPointsForStat[3].fy) / 2.0f;
    float maxY = (maDataPointsForStat[3].fy - maDataPointsForStat[1].fy) / 2.0f;
    float maxX = (maDataPointsForStat[2].fx - maDataPointsForStat[0].fx) / 2.0f;
    float elliB = 1.0f / (maxY * maxY);
    float elliA = 1.0f / (maxX * maxX);

    CMyMath::Clip(0, iStartLine, nLines-1);
    CMyMath::Clip(iStartLine, iEndLine, nLines);

    CMyMath::Clip(0, iStartPix, nCols-1);
    CMyMath::Clip(iStartPix, iEndPix, nCols);

    for (int iLine = iStartLine; iLine < iEndLine; iLine++)
    {
        float dy = iLine - centerY;
        float bDyDy = dy * dy * elliB;

        bool *pLine = mask.GetLine(iLine);
        for (int iPix = iStartPix; iPix < iEndPix; iPix++)
        {
            float dx = iPix - centerX;
            float aDxDx = elliA * dx * dx;
            if (aDxDx + bDyDy < 1.0f)
                pLine[iPix] = true;
        }
    }
    return true;
}
bool CDataRoi::OrDataMask (CTImage<bool> &mask)
{
	if (mbUseAdjustedPointForMask)
		mbUseAdjustedPointForMask = false; // Do it only on request!
	else
	{
		for (int i = 0; i < N_SEEN_POINTS; i++)
			maDataPointsForStat[i] = *mapDataPoints[i];
	}

    if (mbEllipse)
        return OrDataMaskEllipse(mask);

    int nCols = mask.GetNCols();
    int nLines = mask.GetNLines();

    int iStartLine = (int)(maDataPointsForStat[0].fy + 0.5f);
    int iEndLine = (int)(maDataPointsForStat[2].fy + 0.5f);
    int iStartPix = (int)(maDataPointsForStat[0].fx + 0.5f);
    int iEndPix = (int)(maDataPointsForStat[2].fx + 0.5f);

    CMyMath::Clip(0, iStartLine, nLines-1);
    CMyMath::Clip(iStartLine, iEndLine, nLines);

    CMyMath::Clip(0, iStartPix, nCols-1);
    CMyMath::Clip(iStartPix, iEndPix, nCols);

    for (int iLine = iStartLine; iLine < iEndLine; iLine++)
    {
        bool *pLine = mask.GetLine(iLine);
        for (int iPix = iStartPix; iPix < iEndPix; iPix++)
            pLine[iPix] = true;
    }
    return true;
}
bool CDataRoi::SetDataMask (CTImage<bool> &mask)
{
    mask.Zero();
    return OrDataMask(mask);
}
void CDataRoi::VerifyPoints(void)
{
    if (mDataPoints.IsEmpty())
    {
        for (int i = 0; i < N_POINTS; i++)
        {
            mapDataPoints[i] = new CDataCoordinates;
            mDataPoints.AddTail(mapDataPoints[i]);
        }
    }
}
void CDataRoi::InitEllipseXY(CDataCoordinates center, float radiusDataX, float radiusDataY)
{
	VerifyPoints();
    mapDataPoints[0]->Set(center.fx-radiusDataX, center.fy);
    mapDataPoints[1]->Set(center.fx, center.fy-radiusDataY);
    mapDataPoints[2]->Set(center.fx+radiusDataX, center.fy);
    mapDataPoints[3]->Set(center.fx, center.fy+radiusDataY);
    mapDataPoints[4]->Set(center.fx, center.fy);
    miTextPoint = 1;
    mbEllipse = true;
}
void CDataRoi::InitEllipse(CDataCoordinates center, float radiusDataPixels)
{
	InitEllipseXY(center, radiusDataPixels, radiusDataPixels);
}
void CDataRoi::InitEllipseMm(CDataCoordinates center, float radiusMm, class CMyImage &image)
{
	float radiusX = radiusMm / image.MmPerPixelWidth();
	float radiusY = radiusMm / image.MmPerPixelHeight();
	InitEllipseXY(center, radiusX, radiusY);
}
void CDataRoi::InitRectangle(CDataCoordinates center, float width, float height)
{
	VerifyPoints();
	float width2 = width / 2.0f;
	float height2 = height / 2.0f;
    mapDataPoints[0]->Set(center.fx-width2, center.fy-height2);
    mapDataPoints[1]->Set(center.fx+width2, center.fy-height2);
    mapDataPoints[2]->Set(center.fx+width2, center.fy+height2);
    mapDataPoints[3]->Set(center.fx-width2, center.fy+height2);
    mapDataPoints[4]->Set(center.fx, center.fy);
    mbEllipse = false;
}
void CDataRoi::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope graph("DataRoi",xmlDump);
    
    CGraphicElement::SaveState(xmlDump);

    xmlDump.Write("roi_id", mRoiId);
    xmlDump.Write("b_ellipse", mbEllipse);
    xmlDump.Write("b_circle", mbCircle);
    xmlDump.Write("b_fixed_center", mbFixedCenter);
}
bool CDataRoi::GetCenter(int &outX, int &outY)
{
	if (mDataPoints.GetSize() < 5)
		return false;

	outX = (int)(mapDataPoints[4]->fx + 0.5f);
	outY = (int)(mapDataPoints[4]->fy + 0.5f);
	return true;
}
bool CDataRoi::GetSize(int &outSizeX, int &outSizeY)
{
	if (mDataPoints.GetSize() < 4)
		return false;

	outSizeX = (int)(mapDataPoints[2]->fx - mapDataPoints[0]->fx) / 2;
	outSizeY = (int)(mapDataPoints[3]->fy - mapDataPoints[1]->fy) / 2;
	return true;
}
void CDataRoi::Copy(CDataRoi &other)
{
	mnLines = other.mnLines;
	*this = other;
}
void CDataRoi::Print(FILE * pf)
{
	CLogFile log;
	if (!pf)
	{
		CString sLogName(Name());
		sLogName += "_DataRoi";
		log.Open(sLogName);
		pf = log.mpf;
	}

	if (pf)
		CGraphicElement::Print(pf);
}
