#include "StdAfx.h"
#include "CompGraph.h"
#include "ImageRIF.h"
#include "..\yUtils\CompVector.h"
#include "DataCursor.h"

CCompGraph::CCompGraph(const char *zName, COLORREF color)
: CGraphicElement(NULL, zName, color)
, mXOffset(20)
, mYOffset(20)
, mXFactor(10.0f)
, mYFactor(0.25f)
, miStartFrom(0)
{
}

CCompGraph::~CCompGraph(void)
{
}
void CCompGraph::Display(CCompVector &vector, CImageRIF *pViewer)
{
	int n = vector.Length() - miStartFrom;
	if (n < 2)
		return;

	VerifySize(n);

	for (int i = 0; i < n; i++)
	{
		float x = itox(i);
		float y = itoy(vector, i);
		CDataCoordinates *pPoint = GetDataCoo(i);
		pPoint->Set(x, y);
	}
	pViewer->DisplayGraphic(this);
}

bool CCompGraph::SetMarker(CGraphicElement &marker, int iPos,int len)
{
	if (iPos < 0 || iPos >= mDataPoints.GetSize())
		return false;

	CDataCoordinates *pPoint = GetDataCoo(iPos);
	CDataCoordinates *pFirst = marker.GetDataCoo(0);
	CDataCoordinates *pSec = marker.GetDataCoo(1);
	pFirst->Set(pPoint->fx, pPoint->fy - len);
	pSec->Set(pPoint->fx, pPoint->fy + len);
	return true;
}
void CCompGraph::DisplayPoint(const CCompVector &vector, int i, CImageRIF *pViewer)
{
	char zName[128];
	sprintf_s(zName,sizeof(zName),"_P%2d", i+1);

	CDataCursor cursor(NULL, msName + zName, mColor);
	cursor.SetDataName(msDataName);

	CDataCoordinates coo(itox(i), itoy(vector, i));
	cursor.SetPosition(coo);
	pViewer->DisplayGraphic(&cursor);
}
void CCompGraph::RemovePoint(int i, class CImageRIF *pViewer)
{
	char zName[128];
	sprintf_s(zName,sizeof(zName),"_P%2d", i+1);
	CString sName(msName + zName);
	pViewer->RemoveGraphics(sName);
}
float CCompGraph::itox(int i)
{
	return mXOffset + i * mXFactor;
}

float CCompGraph::itoy(const CCompVector &vector, int i)
{
	return 512 - mYOffset - vector.Get(i + miStartFrom) * mYFactor;
}
