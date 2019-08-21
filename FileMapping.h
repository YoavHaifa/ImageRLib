#pragma once
#include "MyImage.h"


class AFX_EXT_CLASS CFileMapping
{
public:
    CFileMapping(void);
    CFileMapping(const char *zName, unsigned int nBytes); // Create
    CFileMapping(const char *zName); // Attach
    ~CFileMapping(void);
    CString msName;

    bool Create(const char *zName, unsigned int nBytes);
    CMyImage::SSharedMemHeader *GetHeader(void){return mpHeader;}

private:
    HANDLE mh;
    bool mbCreatedByMe;
    CMyImage::SSharedMemHeader *mpHeader;
    bool Map(DWORD dwDesiredAccess);
    static const unsigned int SHARED_MEM_MAGIC = 0xabcd4321;

    static FILE *umpfLog;
	static bool umbFileMappingLog;

public:
    void Release(void);
    bool Open(const char * zName);
    unsigned int mnBytes;
    bool Valid(void);
    void * GetDataStart(void);
    void StartWrite(void);
    void EndWrite(void);
    void Log(const char * zFunc);
};
