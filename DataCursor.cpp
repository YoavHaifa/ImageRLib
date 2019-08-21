#include "StdAfx.h"
#include "DataCursor.h"

CDataCursor::CDataCursor(CPosition *pPosition, const char *zName, COLORREF color)
: CGraphicElement(pPosition, zName, color)
{
}
CDataCursor::CDataCursor(class CMyImage *pImage, class CXMLParseNode *pDRXml)
: CGraphicElement(pImage, pDRXml)
{
}
CDataCursor::CDataCursor(const char *zName)
: CGraphicElement(NULL,zName ? zName : "Cursor")
{
}

CDataCursor::~CDataCursor(void)
{
}

void CDataCursor::SetPosition(CDataCoordinates coo)
{
	if (mDataPoints.IsEmpty())
	{
		mDataPoints.AddTail(new CDataCoordinates(coo));
	}
	else
	{
		CDataCoordinates *pCoo = mDataPoints.GetHead();
		if (pCoo)
		{
			pCoo->fx = coo.fx;
			pCoo->fy = coo.fy;
		}
	}
}
