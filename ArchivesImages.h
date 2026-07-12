#pragma once

//-----------------------------------------------------
//  CArchivesImages
//  ===============
//  Notice: On September 22, 2016, this class was change to support RGB images also.
//  This change is NOT FULLY Backward-Compatible!!!
//  Sorry for any inconvenience :)
//  Basically there are now 3 pointers and one new flag in the refernece imeage:
//        CTImage<unsigned short> *mpUshortImage;
//        CTImage<S_RGB> *mpRgbImage;
//		  CMyImage *mpImage;
//		  bool mbIsRgb;
//	Most functionality can still work with "mpImage"
//  But for functionality that is type-dependant you may have to use the specific pointr.
//
//-----------------------------------------------------

#include "TSharedImage.h"
#include "FileNamePattern.h"
#include "MetaDataBase.h"
#include "CtImages.h"
#include "..\yUtils\MyDicom.h"

class AFX_EXT_CLASS CArchivesImages 
	: public CMetaDataBase, public CCtImages
{
public:
    CArchivesImages(class CXMLParseNode *pNode);
    CArchivesImages(const char *zName);
    ~CArchivesImages(void);

    bool UpdateXmlData(class CXMLParseNode *pNode);
    bool IsRgb(void) { return mCurrentImage.mbIsRgb; }
    CString GetCurrentImageName(void) { return mCurrentImage.msName; }

protected:
    typedef struct SImageRef // Please notice change as expalined at the top of this file!!!
    {
        CString msName;
        int miCurrentRelative;
        CTImage<unsigned short>* mpUshortImage;
        CTImage<S_RGB>* mpRgbImage;
        CMyImage* mpImage; // Please notice change as expalined at the top of this file!!!
        class CMyDicom* mpDicom;
        bool mbIsRgb;

        SImageRef(void)
            : msName(_T(""))
            , miCurrentRelative(-1)
            , mpImage(NULL)
            , mpUshortImage(NULL)
            , mpRgbImage(NULL)
            , mpDicom(NULL)
            , mbIsRgb(false)
        {}
        ~SImageRef(void)
        {
            if (mpUshortImage)
                delete mpUshortImage;
            if (mpRgbImage)
                delete mpRgbImage;
            if (mpDicom)
                delete mpDicom;
        }
        void GetNewDicom(const char* zName)
        {
            if (mpDicom)
                delete mpDicom;
            mpDicom = new CMyDicom(zName);
            msName = zName;
        }
        unsigned short* GetData(void)
        {
            if (mpUshortImage)
                return mpUshortImage->GetData();
            return NULL;
        }
        void* GetDataUnTyped(void)
        {
            if (mpUshortImage)
                return mpUshortImage->GetData();
            if (mpRgbImage)
                return mpRgbImage->GetData();
            return NULL;
        }
    }SImageRef;

    SImageRef mCurrentImage;
    SImageRef mAuxImage;

private:
	void OnConstruct(void);
    bool GetXmlData(class CXMLParseNode *pNode);

    //CString msName;
    CFileNamePattern mNamePattern;
    bool Decode(SImageRef &image);

    void VerifyImageExist (SImageRef &image);

    CTSharedImage<unsigned short> *mpSharedVolume;
    FILE *mpfLog;
    int miFirstLoaded;
    int miSecondLoaded;
    int miLastLoaded;

	bool OnNewCurrent(SImageRef &image);
    bool SetDicom (SImageRef &image, const char *zName);
    bool TrySetCurrent(SImageRef &image, int iCurrent);
    bool TrySetCurrentRelative(SImageRef &image, int iRelativePosition);
    bool SetCurrent(SImageRef &image, int iCurrent);
    bool DebugSetCurrent(SImageRef &image, int iCurrent, FILE *pf);
    bool SetCurrent(SImageRef &image, int iCurrentDir, int iCurrent);
    bool SetCurrentRelative(SImageRef &image, int iRelativePosition);
    bool SetCurrentRelativeDirAndImage(SImageRef &image, int iCurrentDir, int iCurrent);

    void UpdateFirstBedPositions(int iCurrent);
    unsigned short * GetImageLoadStart(SImageRef &image, int iImage);
	bool mbConvertOrderInMemory;
	CString msSaveDir;
	static bool umbForceComputeOfNewLowResData;

public:
    virtual bool SetCurrent(int iCurrent);
    virtual bool SetCurrentPositionOnly(int iCurrent);

	CString GetSaveDirName(void){return msSaveDir;}
	//CString GetPattern(void){return mNamePattern.GetPattern();}
    CTImage<unsigned short> *GetImage(void) { return mCurrentImage.mpUshortImage; }
    CTSharedImage<unsigned short> *GetSharedVolume(void){return mpSharedVolume;}

    void SetFirstInMemory (int iFirst){miFirstLoaded = iFirst;}
    int GetFirstInMemory (void) {return miFirstLoaded;}
    int GetLastInMemory (void) {return miLastLoaded;}
	int GetFirst (void) {return GetPosition()->miFirst;}
	int GetLast (void) {return GetPosition()->miLast;}

    const char *Name(void);
    virtual class CMyDicom *GetDicom(void) {return mCurrentImage.mpDicom;}

	virtual bool UpdatePageData(void);

    void SaveState(class CXMLDump & xmlDump);
    int GetNLines(void);
    int GetNCols(void);
    int GetNPixelsPerImage(void);
    int GetNFiles(void);
    int GetNDirs(void);
    void SetLogFile(FILE * pfLog);
    void LoadRange(int first, int last);
    void LoadFullRange(void);
    unsigned short * GetImageDataStart(int iPos2, int iPos1);
    unsigned short * GetImageDataStart(int iImage);
    unsigned short * TryGetImageDataStart(int iImage);
	unsigned short * GetCurrentImageDataStart(void);
	unsigned short * DebugGetCurrentImageDataStart(FILE *pf);
	void * GetCurrentImageDataStartUnTyped(void);

    bool SetTissueSize(CTSharedImage<bool> &tissue);
    bool SetBitVolumeSize(class CBitVolume &bitVolume);

    CTVolume<unsigned short> * AllocateAuxVolume(const char * zName);
    bool SmoothRange(CTVolume<unsigned short> & smoothedVolume, class CSmoother & smoother);
    CString CaseName(void);
	float GetSliceIncMm(void);
    float MmPerPixel(void);
	bool SetSaveDirName(const char *zNewName);
	CString ComputeOutputName(const char * zNewName, int SeriesOffset);
    bool SaveDicomWithNewRaster(int iImage, short * pNewRaster,
		const char * zNewName, const char *zSeriesDescription = NULL, int SeriesOffset = 0,
											 bool bCombined = false,
											 CString *posFileName = NULL);
    bool SaveCurrentDicomWithNewRaster(short * pNewRaster,
		const char * zNewName, const char *zSeriesDescription = NULL, int SeriesOffset = 0,
											 bool bCombined = false,
											 CString *posFileName = NULL);
    bool SaveCurrentDicomWithNewRasterAndNewLen(short * pNewRaster, unsigned int newLen,
		const char * zNewName, const char *zSeriesDescription = NULL, int SeriesOffset = 0,
											 CString *posFileName = NULL);
    bool IsImagesMatrix(void);
    unsigned short * GetAuxImageDataStart(int dirIndex, int iImage);
    unsigned short * GetAuxImageDataStartRelative(int iRelativePosition);
    CString GetAuxImageName(void);
    bool SetCurrentDir(int iDir);
    //int GetCurrentDir(void);
    int GetDirStep(void);
    int GetLastDir(void);
    //int GetCurrentImage(void);
    //int GetCurrentImageRelative(void);
    CString GetName(void);
    CString GetName(int iImage);
    CString GetName(int iDir, int iImage);
    virtual bool GetPageDataByIndex(CMyImage * pResultImage, int iImage, CString *psName = NULL);
	virtual CMyDicom * GetDicomByIndex(int iImage);

    bool GetPageDataByDirAndIndex(CTImage<unsigned short> *pResult, int iDir, int iImage);
    bool GetPageDataByRelativeDirAndIndex(CTImage<unsigned short> *pResult, int iDir, int iImage);
    CString GetPatternName(void);
public:
	template <typename T>
	bool CreateSharedVolume(const char *zName, T *&pSharedVolume);
	template <typename T>
	bool CreateSharedVolumeMultiDim(const char *zName, T *&pSharedVolume);
	CTSharedImage<unsigned short> * CreateSharedImage(const char *zName);
	CTSharedImage<short> * CreateSharedSignedImage(const char *zName);
	CTSharedImage<bool> * CreateSharedMask(const char *zName);
	unsigned int mSopInstanceSaveDelta;
	unsigned int mSopSeriesSaveDelta;
public:
	void StartNewSaveSeries(void); // This is an old function - use "StartSeriesSave" instead!
    virtual CString ImageName(void){return mNamePattern.GetName();}
	int GetStep(void);
public:
	void InitializeImage(CMyImage & image);
	void InitializeMmPerPixel(CMyImage & image);
public:
	void SetConvertOrderInMemory(void){mbConvertOrderInMemory = true;}
public:
	void DumpLoadedRange(void);
public:
	bool SaveLowResolutionData(int matrix);
	bool SaveLowResolutionVolume(int iDir, int matrix, bool &obNew);
	CString GetLowResFileName(int iDir, int matrix);
public:
	void SetCurrentInMiddle(void);
	static void ForceComputeOfNewLowResData(bool flag);
public:
	bool mbEnableReportOnFailedSelection;
	CString GetFirstDir(void);
    virtual void * GetPageData(void);

	// Interface for saving a serios of images with new series ID and description 
	// New raster is optional. If new raster is wanted, set flag first and supply raster later
	bool StartSeriesSave(bool bNewRaster,
		const char *zSeriesDescription, const char *zImageText = NULL, 
		const char *zSaveDir = NULL); // Optionally save all files in this dir
	bool SaveDicomInSeries(int iImage,
		const char* zNewFileName = NULL, // May be omitted if save dir was set
		short* pNewRaster = NULL); // Required only if flag "bNewRaster was set

	bool SetImageMmPerPixel(CMyImage * pImage);
	virtual int GetNPages (void) {return GetNFiles();}
	virtual CString GetPath(void);
	virtual CString GetLastName(void);

	// Compare pixels of two series
	static CArchivesImages *InitFromDir(const char *zDir, const char *zExt);
	bool Compare(CArchivesImages &other);
	bool CompareWithRef(void);
	void DebugPrint(FILE *pf, const char *zText);

	static bool CompareWithRef(const char *zDir, const char *zExt);
	static FILE *umpfCompareLog;
	static void SetCompareLog(FILE *pf);
	static int umDebug;
	static void SetDebug(int debug);

	int miSaveCurrent;
	bool StartLoop(void);
	bool LoopNext(void);
};
template <typename T>
bool CArchivesImages::CreateSharedVolume(const char *zName, T * &pSharedVolume)
{
	if (!mCurrentImage.mpImage)
		return false;

	pSharedVolume = new T(zName);
	pSharedVolume->SetVolumeSize(GetNLines(), GetNCols(), 
		GetPosition()->miFirst, GetPosition()->miLast, GetStep());
	pSharedVolume->SetDefaultWindowName();

	pSharedVolume->SetMmPerPixel(mMmppWidth, mMmppHeight);

	return true;
}
template <typename T>
bool CArchivesImages::CreateSharedVolumeMultiDim(const char *zName, T * &pSharedVolume)
{
	if (!mCurrentImage.mpImage)
		return false;

	pSharedVolume = new T(zName);
	pSharedVolume->SetVolumeSize(GetNLines(), GetNCols(), 
		0, GetNDataUnits() - 1);
	pSharedVolume->SetDefaultWindowName();

	pSharedVolume->SetMmPerPixel(mMmppWidth, mMmppHeight);

	return true;
}
