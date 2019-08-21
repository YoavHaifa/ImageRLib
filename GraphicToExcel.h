#pragma once

#include "TImage.h"

class AFX_EXT_CLASS CGraphicToExcel
{
public:
	CGraphicToExcel(class CGraphicElement *pGE);
	~CGraphicToExcel(void);

	bool Init(void);
	bool mbValid;
	void PrintTitleLine(class CCsvFile &csv);
	void PrintSecondTitleLine(class CCsvFile &csv);
	bool PrintNextLine(class CCsvFile &csv);

private:
    CList<class CGraphicElementOnDRBase*,class CGraphicElementOnDRBase*> mOrderedAppearances;
	void SortAppearances(void);

	void PrintEmptyLine(class CCsvFile &csv);
	void NextPixel(void);
	friend class CGraphicsToExcel;
	class CGraphicElement *mpGE;
	CTImage<bool> *mpMask;
	int mnLines;
	int mnCols;
	int miPos;
	int miLine;
	int miCol;
	bool mbFinished;
	bool *mpMaskRaster;
	int mnPrinted;
public:
	void PrintSummaryLines(class CCsvFile &csv);
};

class AFX_EXT_CLASS CGraphicsToExcel
{
public:
	CGraphicsToExcel(class CGraphicElement *pGE = NULL);
	~CGraphicsToExcel(void);

	void Add(class CGraphicElement *pGE);
	bool Print(void);

private:
    CList<CGraphicToExcel*,CGraphicToExcel*> mGraphics;
	class CGraphicElement *mpFirstGE;
	CGraphicToExcel *mpFirstG2E;
	bool PrepareLogName(void);
	CString msLogName;
};
