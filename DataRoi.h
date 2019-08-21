#pragma once
#include "GraphicElement.h"
#include "TImage.h"

class AFX_EXT_CLASS CDataRoi :
    public CGraphicElement
{
public:
    CDataRoi(CPosition *pPosition, const char *zName, COLORREF color);
    CDataRoi(class CMyImage *pImage, class CXMLParseNode *pDRXml);
    CDataRoi(CDataRoi &other);
    virtual ~CDataRoi(void);

    bool SetDataMask (CTImage<bool> &mask);
    bool OrDataMask (CTImage<bool> &mask);
	virtual CString GetNamePrefix(void);

protected:
    bool OrDataMaskEllipse (CTImage<bool> &mask);

	int mnLines;
    bool mbEllipse;
    bool mbCircle;
    bool mbFixedCenter;
    static const int N_SEEN_POINTS = 4;
    static const int N_POINTS = 5;
    class CDataCoordinates *mapDataPoints[N_POINTS];
	bool mbUseAdjustedPointForMask;
	CDataCoordinates maDataPointsForStat[N_SEEN_POINTS];
	void InitPointsVector(void);
	void VerifyPoints(void);
	static unsigned int umRoiId;
	unsigned int mRoiId;
	virtual unsigned int GetPrintId(void){return mRoiId;}

public:
	void InitEllipseXY(CDataCoordinates center, float radiusDataX, float radiusDataY);
    void InitEllipse(CDataCoordinates center, float radiusDataPixels);
    void InitEllipseMm(CDataCoordinates center, float radiusMm, class CMyImage &image);
    virtual void SaveState(class CXMLDump & xmlDump);
    void SetCircle(void) {mbCircle = true;}
    void SetFixedCenter(void) {mbFixedCenter = true;}
	bool IsEllipse(void){return mbEllipse;}
    void InitRectangle(CDataCoordinates center, float width, float height);
	virtual bool GetCenter(int &outX, int &outY);
	virtual bool GetSize(int &outSizeX, int &outSizeY);
	virtual void Copy(CDataRoi &other);
	virtual void Print(FILE * pf);
	virtual bool IsRoi(void){return true;}

};
