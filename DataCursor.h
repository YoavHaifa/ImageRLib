#pragma once
#include "GraphicElement.h"

class AFX_EXT_CLASS CDataCursor :
	public CGraphicElement
{
public:
	CDataCursor(CPosition *pPosition, const char *zName, COLORREF color);
	CDataCursor(class CMyImage *pImage, class CXMLParseNode *pDRXml);
	CDataCursor(const char *zName = NULL);
	virtual ~CDataCursor(void);

	void SetPosition(CDataCoordinates coo);
};
