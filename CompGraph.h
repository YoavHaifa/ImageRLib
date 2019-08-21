#pragma once
#include "GraphicElement.h"

class AFX_EXT_CLASS CCompGraph :
	public CGraphicElement
{
public:
	CCompGraph(const char *zName = NULL, COLORREF color = 0xffffff);
	virtual ~CCompGraph(void);

	void Display(class CCompVector &vector, class CImageRIF *pViewer);
	bool SetMarker(CGraphicElement &marker, int iPos,int len = 10);
	void DisplayPoint(const class CCompVector &vector, int i, class CImageRIF *pViewer);
	void RemovePoint(int i, class CImageRIF *pViewer);

	int mXOffset;
	int mYOffset;
	float mXFactor;
	float mYFactor;
	int miStartFrom;
	float itox(int i);
	float itoy(const class CCompVector &vector, int i);
};
