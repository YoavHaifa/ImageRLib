#pragma once
#include "Dependant.h"
#include "DataCoordinates.h"
#include "Position.h"
#include "TImage.h"
#include "afxtempl.h"

class AFX_EXT_CLASS CGraphicElementOnDRBase :
    public CDependant
{
public:
    CGraphicElementOnDRBase(const char *zName);
    ~CGraphicElementOnDRBase(void);
	int miDisp;
	virtual void PrintExcelHeader(FILE *pf);
	virtual void PrintCsvHeader(class CCsvFile &csv);
	virtual void PrintValue2Excel(FILE *pf, int iLine, int iCol);
	virtual void PrintValue2Csv(class CCsvFile &csv, int iLine, int iCol);
	virtual CMetaDataBase *GetData(void);
	virtual void SaveStateForGE(class CXMLDump & /* xmlDump */){}
	virtual bool GetStatOrDataDependantText(CString &);
};

class AFX_EXT_CLASS CGraphicElement : public CDependant
{
public:
    CGraphicElement(CPosition *pPosition = NULL, const char *zName = NULL, COLORREF color = 0xffffff);
    CGraphicElement(class CMyImage *pImage, class CXMLParseNode *pDRXml);
    CGraphicElement(CGraphicElement &other);
    ~CGraphicElement(void);
    void DeleteDataPoints(void);

	static COLORREF GetDefColor(void){return umDefaultColor;}
	static void SetDefColor(COLORREF color){umDefaultColor = color;}
    virtual bool UpdateYourself(void);
	bool ShouldConnectLastAndFirst(void) {return mbConnectLastAndFirst;}
	virtual bool OnDataUpdate(void){return false;}
	void SetDisplayStatisticsAsText(bool flag){mbDisplayStatisticsAsText = flag;}

protected:
    friend class CGraphicElementOnDR;
    friend class CDisplayGE;
	friend class CGraphicToExcel;

    class CDisplayGE *mpDisplayGE;
    CList<class CDataCoordinates*,class CDataCoordinates*> mDataPoints;
    CList<class CMetaDataBase*,class CMetaDataBase*> mDataToGetLUp;
    CList<CGraphicElementOnDRBase*,CGraphicElementOnDRBase*> mAppearances;
    static CList<CGraphicElement*,CGraphicElement*> umToSaveList;

	void AddAppearance(CGraphicElementOnDRBase *pGEOnDr);
	void RemoveAppearance(CGraphicElementOnDRBase *pGEOnDr);
	CDependant *mpReportOnChange;

    class CPosition *mpDataPosition;
    COLORREF mColor;
    static COLORREF umDefaultColor;
    bool mbActive;
    bool mbValid;
    bool mbDisplayStatisticsOnStatusBar;
    bool mbConnectPoints;
    bool mbConnectPointsPairs;
    bool mbConnectLastAndFirst;
    bool mbDisplayInactivePoints;
    bool mbDeleteOnDataEclipse;
    bool mbDisplayOnAll;
    bool mbDisplayInSelectedPosition;
	CString msDataName;
	bool mbChangedByUser;
	bool mbSaveToXml;
	unsigned int mnSaveFiles;
	unsigned int miNextSaveFile;
    UINT mOnSaveMsg;
    UINT mOnActiveMsg;
	static unsigned int umGraphicId;
	unsigned int mGraphicId;
	unsigned int mGraphicIdClient; // Set by the client to synchronize with ImageR
	virtual unsigned int GetPrintId(void){return mGraphicId;}

	CString msText;
	int miTextPoint;
	bool mbTextOnlyWhileActive;
	bool mbSelectable;
	bool mbDisplayOnlyIfPointsInDispRect;
	static bool umbShowMeasurementsInMm; // Else pixels
	int miWantedContextMenu;
	static const int GRAPHIC_CONTEXT_MENU = 4;
	CNamedObject *mpUpdateAgent;
	bool mbDisplayStatisticsAsText;
	bool mbFreezed;
	static bool umbDisplayStatisticsDefault;
	class CMetaDataBase *mpOriginalData;
	unsigned long miUpdateSaved;

public:
	void SetReportOnChange(CDependant *pDependant){mpReportOnChange = pDependant;}
	void SetChangedByUser(void){mbChangedByUser = true;}
	static void SetMeasurementsDisplayMode(bool bShowMeasurementsInMm) 
							{umbShowMeasurementsInMm = bShowMeasurementsInMm;}
	void GetLButtonUp(class CMetaDataBase *pData){mDataToGetLUp.AddTail(pData);}
	bool IsSelectable(void) {return mbSelectable;}
	void SetSelectable(bool flag){mbSelectable = flag;}
	void SetTextOnActive(void){mbTextOnlyWhileActive = true;}
	void SetTextPoint(int i){miTextPoint = i;}
	CString GetText(void){return msText;}
	void SetText(const char *zText){msText = zText;}
	bool WaitsMsg(UINT msg, LONG_PTR lParam){return msg == mOnSaveMsg && lParam == mGraphicIdClient;}
	bool WaitsActiveMsg(UINT msg){return msg == mOnActiveMsg;}
	bool RegisterSaveMsg(void);
	bool RegisterActiveMsg(void);
    virtual void OnChange (void);
	void SaveOnChange(void);
	void SaveToDir(const char *zDir);
	static void SaveAllOnChange (void);
	void SetSaveToXml(bool flag){mbSaveToXml = flag;}
	bool GetSaveToXml(void){return mbSaveToXml;}
	void SetDataName(const char *zName){msDataName = zName;}
    void SetDisplayOnAll(bool value){mbDisplayOnAll = value;}
	void SetDisplayInSelectedPosition(bool value){mbDisplayInSelectedPosition = value;}
    bool DisplayOnAll(void){return mbDisplayOnAll;}
    bool DisplayInSelectedPosition(void){return mbDisplayInSelectedPosition;}
    CGraphicElement & operator =(CGraphicElement &other);

    bool DeleteOnDataEclipse(void) {return mbDeleteOnDataEclipse;}
    void ProtectFromDataEclipse(void) {mbDeleteOnDataEclipse = false;}
    class CDisplayGE *GetDisplayGE(void){return mpDisplayGE;}
    void SetDisplayGE(class CDisplayGE *pDisplayGE){mpDisplayGE = pDisplayGE;}

    int GetCurrentDataPosition(void){return mpDataPosition->miCurrent;}
    bool IsValid(void){return mbValid;}
    class CPosition *GetDataPosition(void){return mpDataPosition;}

    int GetNPoints(void) {return (int)mDataPoints.GetSize();}
	POSITION GetHeadPos(void) {return mDataPoints.GetHeadPosition();}
	CDataCoordinates *GetNext(POSITION &pos) {return mDataPoints.GetNext(pos);}

    bool IsOn (CPosition *pPosition){return pPosition == mpDataPosition;}
    COLORREF GetColor(void) {return mColor;}
    void SetColor(COLORREF color) {mColor = color;}
    virtual bool GetStatisticsString(CMetaData*, CString &, class CGraphicElementOnDR *){return false;}
    bool GetStatisticsStringForStatus(CMetaData *pData, CString &s, class CGraphicElementOnDR *pGEOnDR);
    bool IsActive(void){return mbActive;}

    virtual bool SpecialDraw (class CDisplayRectangle &, 
        CDC &, class CGPoint **)
        {return false;}
    void OnSetActive(void);
    void OnResetActive(void);

    virtual bool Drag(CRect , CSize , class CGPoint **){return false;}
    virtual bool NewDrawOnDrag(class CDisplayRectangle *){return false;}

    virtual bool OnMousePosAnywhere(CMetaData *, CDataCoordinates &){return false;}
    virtual bool OnMousePosNowhere(void){return false;}

    virtual bool SetDataMask (CTImage<bool> &){return false;}
    virtual bool OrDataMask (CTImage<bool> &){return false;}

    virtual void SaveState(class CXMLDump & xmlDump);
    bool InitFromXml(CMyImage *pImage, class CXMLParseNode *pGraphXml); // return bChange

    void SetContextMenu(int iMenu){miWantedContextMenu = iMenu;}
    int WantedContextMenu(void){return miWantedContextMenu;}
    void InitPosition(class CPosition *pDataPosition);
    int mnSeenPoints;
    bool mbDisplayNonActiveCursors;
    virtual void OnNewDisplay(CGraphicElementOnDR *){}
    bool DeleteDataPointNear(CDataCoordinates & dataCoo);
    bool mbLockedToPosition;
    int miPosition;
    int miPosition2d;
    void LockToCurrentPosition(void);
    void LockToPosition(int iPosition);
    void LockToPosition2d(int iPosition, int iPosition2d);
    class CDataCoordinates * GetFirstDataCoo(void);
    class CDataCoordinates * GetSecondDataCoo(void);
    class CDataCoordinates * GetDataCoo(int i);
	bool SetDataPointCoo(int i, float fx, float fy);

    void SetOn(class CMyImage * pImage);
    bool IsLike(const CGraphicElement & other)const;
    CString GetFirstPointString(void);
	CString GetSaveName(int iFile, bool bCreateDir = false);
	void SetValid(void){mbValid = true;}
	void SetInValid(void){mbValid = false;}
	virtual void Print(FILE * pf);
	void SetLowRes(float factor);
	bool InformDataOnLUp(void);
	virtual bool DrawPointless(class CDisplayRectangle * /*pDispRect*/, CDC &/*dc*/){return false;}
	bool mbReportClientOnActivation;
	virtual bool GetDataDependantText(class CMetaData * /*pData*/, CString &/*s*/){return false;}
	bool GetStatOrDataDependantText(class CMetaData *pData, CString &s, class CGraphicElementOnDR *pGEOnDR);
	bool mbDisableDrag;
	bool mbNameToText;
	void SetName(const char *zName);
	void Shift(float dx, float dy);

	virtual bool EditContextMenu(CMenu *pMenu);
	virtual void PrintInfo(class CMetaData * /*pData*/){}

	void AddPoint(float x, float y);
	void VerifySize(int n);
	virtual bool FixCenter(void){return false;}
	virtual void ToggleDisplayStatistics();
	void ToggleFreezed();
	void SetFreezed(bool flag) { mbFreezed = flag; }
	static void ReadRegistry(class CMyRegistry &myReg);
	virtual void OnPointsUpdated(class CGraphicElementOnDR * /*pGeOnDr*/){};
	bool SaveToFile(void);
	//bool SaveData2Excel(void);
	FILE *mpfLog;
	static int umDebug;
	void OnConstruct(void);
	void SetOriginalData(class CMetaDataBase *pData);
	virtual void AutoUpdateForDraw(void){}
	bool mbContour;
	class CXMLParseNode *mpGraphXml;
	virtual CString GetNamePrefix(void);
	CString GetIdString(void);
	unsigned int mListId;
	virtual bool IsRoi(void){return false;}
};
