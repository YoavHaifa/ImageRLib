#pragma once
#include "GraphicElement.h"

class AFX_EXT_CLASS CDataLine :
	public CGraphicElement
{
public:
	CDataLine(class CPosition *pPosition, const char *zName, COLORREF color);
    CDataLine(class CMyImage *pImage, class CXMLParseNode *pDRXml);
	CDataLine(CDataCoordinates p1, CDataCoordinates p2, const char *zName, COLORREF color);
    CDataLine(CDataLine &other);
	virtual ~CDataLine(void);

	bool PointIsAboveLine(CDataCoordinates p);
	float GetYOfX(float x);
	CString Describe(void);
	bool mbAscending;
	CString msBelow;
    virtual void SaveState(class CXMLDump & xmlDump);

	friend class CDESeparationGraph;
	friend class CSeparationGraph;

	float GetSlope(void);
};
