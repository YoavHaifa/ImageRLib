#include "StdAfx.h"
#include "DataLine.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\XMLDump.h"
//#include "MyImage.h"

CDataLine::CDataLine(CPosition *pPosition, const char *zName, COLORREF color)
: CGraphicElement (pPosition, zName, color)
, mbAscending(false)
{
}
CDataLine::CDataLine(class CMyImage *pImage, CXMLParseNode *pDRXml)
: CGraphicElement (pImage, pDRXml)
, mbAscending(false)
{
	if (pDRXml)
	{
		CXMLParseNode *pNode = pDRXml;
		if (pNode->msName != "DataLine")
			pNode = pDRXml->GetFirstDeep("DataLine");
		if (pNode)
		{
			pNode->GetValue("b_ascending", mbAscending);
			pNode->GetValue("below", msBelow);
		}
	}
}
CDataLine::CDataLine(CDataCoordinates p1, CDataCoordinates p2, const char *zName, COLORREF color)
: CGraphicElement (NULL, zName, color)
, mbAscending(false)
{
	mDataPoints.AddTail(new CDataCoordinates(p1));
	mDataPoints.AddTail(new CDataCoordinates(p2));
}
CDataLine::CDataLine(CDataLine &other)
: CGraphicElement (other)
, mbAscending(false)
{
}
CDataLine::~CDataLine(void)
{
}
void CDataLine::SaveState(CXMLDump & xmlDump)
{
	CXMLDumpScope scope("DataLine",xmlDump);
	CGraphicElement::SaveState(xmlDump);
	if (mbAscending)
		xmlDump.Write("b_ascending",mbAscending);
	if (!msBelow.IsEmpty())
		xmlDump.Write("below",msBelow);
}
bool CDataLine::PointIsAboveLine(CDataCoordinates p)
{
	POSITION pos = GetHeadPos();
	CDataCoordinates *pDC1 = GetNext(pos);
	if (p.fx <= pDC1->fx)
		return false;
	CDataCoordinates *pDC2 = GetNext(pos);

	float dx = pDC2->fx - pDC1->fx;
	if (dx == 0.0f)
		return false;

	float dy = pDC2->fy - pDC1->fy;
	float pointXRelative = (p.fx - pDC1->fx) / dx;
	float linyYAtPoint = pDC1->fy + dy * pointXRelative;
	return p.fy > linyYAtPoint;
}
float CDataLine::GetYOfX(float x)
{
	POSITION pos = GetHeadPos();
	CDataCoordinates *pDC1 = GetNext(pos);
	CDataCoordinates *pDC2 = GetNext(pos);
	float dx = pDC2->fx - pDC1->fx;
	if (dx == 0.0f)
		return 0.0f;

	float dy = pDC2->fy - pDC1->fy;
	float pointXRelative = (x - pDC1->fx) / dx;

	float linyYAtPoint = pDC1->fy + dy * pointXRelative;
	return linyYAtPoint;
}
CString CDataLine::Describe(void)
{
	char zBuf[256];
	POSITION pos = GetHeadPos();
	CDataCoordinates *pDC1 = GetNext(pos);
	CDataCoordinates *pDC2 = GetNext(pos);
	sprintf_s (zBuf, 256, "%s [%.2f %.2f] [%.2f %.2f]", (const char*)msName, pDC1->fx, pDC1->fy, pDC2->fx, pDC2->fy);
	return CString(zBuf);
}
float CDataLine::GetSlope(void)
{
	float slope = 0.0f;
	POSITION pos = GetHeadPos();
	CDataCoordinates *pDC1 = GetNext(pos);
	CDataCoordinates *pDC2 = GetNext(pos);
	float dx = pDC2->fx - pDC1->fx;
	float dy = pDC2->fy - pDC1->fy;
	if (dx != 0.0f)
		slope = dy / dx;
	return slope;
}
