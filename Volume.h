#pragma once
#include "NamedObject.h"
#include "FileMapping.h"

class AFX_EXT_CLASS CVolume 
    : public CNamedObject
{
public:
    CVolume(void);
    virtual ~CVolume(void);

    static CVolume * GetNew (const char *zName, EMyImageDataType eDataType);
    static CVolume * GetNew (class CFileMapping *pMapping, bool bShouldDeleteMapping);
    static CVolume * GetNew (const char *zName, EMyImageDataType eDataType, 
        int nLines, int nCols, class CPosition *pPosition);

    virtual void *GetPageVP (int iPage) = 0;
    virtual void *GetPageRelativeVP (int iRelativePage) = 0;
    virtual void *GetPageVP2d (int iRow, int iPage) = 0;
    virtual bool SetVolumeSize(int nLines, int nCols, int first, int last, int step) = 0;
    virtual void AttachToMapping (void) = 0;
    void GetDataFromMappingHeader (class CFileMapping *pMapping);
    int First(void){return miFirst;}
    int Last(void){return miLast;}
    int GetNPages(void){return mnPages;}
    virtual void SaveState(class CXMLDump & xmlDump);
    CMyImage::SSharedMemHeader *GetHeader(void);
    unsigned int GetSpecialHeaderSize(void);
    CMyImage::SSharedEntryHeader *mpaEntryHeaders;

    void SetNew (void) {GetHeader()->SetNew();}
    void StartWrite(void){if (mpMapping) mpMapping->StartWrite();}
    void EndWrite(void) {if (mpMapping) mpMapping->EndWrite();}
	bool StartRead(unsigned int iImage);
	bool EndRead(unsigned int iImage);
	bool StartReadRelative(unsigned int iImageRelative);
	bool EndReadRelative(unsigned int iImageRelative);

	int GetIFirst() { return miFirst; }
	int GetILast() { return miLast; }

protected:
    bool SetRange(int first, int last, int step);
	bool GetRelativeId(unsigned int iImage, int &oiRelative);

    int mnPages;
    int miFirst;
    int miLast;
	int mStep;
    float mMmPerPixelPage;
    class CFileMapping *mpMapping;

public:
    int mnLoaded;
    virtual bool OnLoad(int nLoaded) = 0;
    bool IsImageValid(unsigned int iImage);
    void SetVolumeHeader(CMyImage::SSharedMemHeader *pHeader);
    bool ShouldUpdateImage(int iImage);
    bool mbShouldDeleteMapping;
    bool SetVolumeSizeLike(CVolume &other, CMyImage &image);
    virtual bool SetBedPos(float first, float second);
};

