//----------------------------------------------------------------
// MultiDataF.h
// ============
// General purpose support for using binary files
// With multi-paged data raster (3D matrices)
// 
// Functionality
// =============
// The class is built from a file with matrix dimensions and type embeded in the file's name.
// A single memory buffer is allocated and the whole file is read in the constructor.
// Client can get access to specific pages.
// 
// Use TVolume<float> template
// If needed - it should convert other types of input data to float on load. (NOT YET IMPLEMENTED!)
// 
// Notes:
// ======
// Class name is "CMultiDataF" with "F" for File, 
// to avoid confusion with the class "CMultiDataFile" in ImageR
//-----------------------------------------------------------------

#pragma once
#include "MetaDataBase.h"
#include "TVolume.h"

class AFX_EXT_CLASS CMultiDataF : public CMetaDataBase
{
public:
    CMultiDataF(const char* zfName);
    CMultiDataF(CMultiDataF& other, const char* zExtName);
    ~CMultiDataF();

    virtual void* GetPageData(void);
    virtual bool UpdatePageData(void);
    int GetNPages();
    bool SetCurrent(int i);
    float* GetImageData(int iImage);
    void LogImage(CLogFile& fLog, int iImage);
    void Zero();
    bool SaveToFile(const char* zDir = NULL);

private:
    bool LoadFile();

    __int64 mFileLength;

    int miFirst;
    int miCurrent;
    int mnPages;
    int mnPixelsInPage;
    int mPageLenBytes;
    bool mbInputIsFloat;
    int mInputPageLenBytes;
    CTVolume<float>* mpVolume;
};

