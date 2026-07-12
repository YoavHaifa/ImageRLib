#pragma once
#include "Dependant.h"
#include "MyImage.h"
#include "MultiPosition.h"
#include "TImage.h"
#include "..\yUtils\MyDicomPrintHelper.h"

class AFX_EXT_CLASS CMetaDataBase :
    public CDependant, public CMyDicomPrintHelper
{
public:
    CMetaDataBase(const char *zName);
    virtual ~CMetaDataBase(void);

	virtual bool IsDiff() { return false; }
	bool IsCtImage(void);
	void SetCtImage(bool flag, bool bForce = false);
	static void ToggleCTGlobal();
	int mPageHeaderLength;
	void SetDataType(EMyImageDataType eDataType);
	static unsigned int DataUnitSizePerDataType(EMyImageDataType eDataType);
	EMyImageDataType GetDataType (void) {return mDataType;}
	bool IsRescaleDefined(void);
	void ShouldUpdatePage(void){mbPageUpdated = false;}
	void GetRescale(float &oIntercept, float &oSlope);

	// Dicom Scaling is generere
	float mRescaleIntercept; // CT Bias (or Bias anyway)
	float mRescaleSlope;

protected:
    int mnLinesInPage;
    int mnCols;
    int mnLastColsToIgnore;
    EMyImageDataType mDataType;
	unsigned int mDataUnitSize;
	static bool umbCtIsGlobal;
	static bool umbAllCt;
	static bool umbAllNotCt;

	// Control Bias
	bool mbCtImage;
	bool mbBiasSet;

    float mMmPerPixelWidth;
    float mMmPerPixelHeight;
    float mMmPerPixelPage;
	float mVerticalZoomFactor;
    bool mbPageUpdated;

	CMultiPosition mMultiPosition;
	CPosition *mpTypesPosition;
	bool mb2dArrayWithMultiWindow;

	class CCtImages *mpCtImages;

public:
    void SetPosition(class CPosition * pPosition, int i = 0);
    void AddPosition(class CPosition * pPosition, int iAt = -1);
    class CPosition * GetPosition(void);
    class CPosition * GetPosition(int i);
	bool HasPosition(void){return mMultiPosition.HasPosition();}
	bool MultiDimScroll(int iDim, bool bForward, bool *pbPropagate){return mMultiPosition.Scroll(iDim,bForward, pbPropagate);}
	int GetCurrentPosition(void);
	int DebugGetCurrentPosition(FILE *pf);
	int GetCurrentPositionDim(int iDim);

	void SetTypesPosition(class CPosition * pPosition);

    virtual void * GetPageData(void) = 0;
    virtual bool UpdatePageData(void) = 0;

    float MmPerPixelWidth (void) {return mMmPerPixelWidth;}
    float MmPerPixelHeight (void) {return mMmPerPixelHeight;}
    float MmPerPixelPage (void) {return mMmPerPixelPage;}
    float GetWidthMM(void);
    float GetHeightMM(void);

	bool IsDataOfType(int type){return mDataType == type;}
    virtual int GetNPages (void) {return GetNDataUnits();}
	int GetNLinesInPage(void) { return mnLinesInPage; }
	void SetNLinesInPage(int nLinesInPage) { mnLinesInPage = nLinesInPage; }
	int GetNPixelsInPage(void) { return mnLinesInPage * mnCols; }
	int GetNCols(void) { return mnCols; }
	void SetNCols(int nCols) { mnCols = nCols; }
	bool IsSquare(void) {return mnCols == mnLinesInPage;}
	int GetNDimensions(void);

    virtual CString PermanentName(void){return Name();}
    virtual CString ImageName(void){return Name();}
    virtual bool IsMetaData(void){return true;}
	virtual void OnPositionChange(void){}
    virtual class CMyDicom *GetDicom(void) {return NULL;}
    virtual bool IsMultiDataFile() {return false;}
	virtual CMyImage::SSharedMemHeader *GetSharedHeader(void){return NULL;}
    virtual CString GetFileNameOfPage(int iPage);

    CMyImage * CreatePage(const char * zName);
    CTImage<float> * CreateFloatPage(const char * zName);
    CMyImage * CreateValuesPage(const char * zName, EMyImageDataType eDataType = DATA_TYPE_UNDEF);
    virtual bool GetPageDataByIndex(CMyImage * pResultImage, int iImage, CString *psName = NULL);
    virtual CMyDicom * GetDicomByIndex(int iImage);
    virtual void SetDisplayCenter (CFloatCoordinates /*dataCoo*/) {};
    virtual CString GetWindowName(void);
	static CString umsDefaultWindowName;
	virtual bool OnLButtonUp(class CGraphicElement *){return false;}
	virtual float GetBias();
	void SetBias(float bias);
	virtual class CRingLevelInfo *GetRli(void){return NULL;}
	//void DumpAllDicom(bool bUncompressDicom, const char *zUserName, CString *psoFirst = NULL);
	void DumpAllDicom(const char *zUserName, CString *psoFirst = NULL);
    virtual CString GetPath(void);
	virtual class CSharedMemFile *GetSharedMemFile(void){return NULL;}
	int StartLoopI(void){return mMultiPosition.StartLoopI();}
	int StartReverseLoopI(void){return mMultiPosition.StartReverseLoopI();}
	int LoopNext(int maxLevels = -1);
	int LoopPrev(void){return mMultiPosition.LoopPrev();}
	int GetRelativePosition(void);
	int ComputeRelativePosition(int iPos0, int iPos1 = -1, int iPos2 = -1, int iPos3 = -1);
    virtual CString GetFileNameText(void);
	void SaveState(class CXMLDump & xmlDump);
	int GetNDataUnits(void);
	void SetLeafRange(int iFirst, int iLast, int iPosition = 0);
	void PropagateLeaf(CMetaDataBase * pOther, int iDim);
	void PropagateMultiPos(CMetaDataBase * pOther);
	void AdjustPosition(CMetaDataBase * pOther);
	void SetPositionLike(CMetaDataBase * pOther);
	void AddFirstPosition(class CPosition *pPosition);
	virtual CString GetLastName(void);
	bool SetRelativePosition(int iRelative);
	bool SetCurrentPosition(int iCurrent, int iPos = 0);
	void SaveCurrentPosition(void);
	void RestoreSavedPosition(void);
	float Unscale(float value);
	float Rescale(float value);
	float RescaleWidth(float width);
	float UnscaleWidth(float width);
	virtual bool PrepareForDataPrint(void);
	bool Verify(const char* zAt);
};
