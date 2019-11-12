#include "StdAfx.h"
#include ".\filemapping.h"
#include "..\yUtils\MyWindows.h"

FILE *CFileMapping::umpfLog = NULL;
bool CFileMapping::umbFileMappingLog = false;

CFileMapping::CFileMapping(void)
: mh(INVALID_HANDLE_VALUE)
, mbCreatedByMe(false)
, mpHeader(NULL)
, mnBytes(0)
{
}
CFileMapping::CFileMapping(const char *zName, unsigned int nBytes)
: mh(INVALID_HANDLE_VALUE)
, mbCreatedByMe(false)
, mpHeader(NULL)
, mnBytes(0)
{
    Create (zName, nBytes);
}

CFileMapping::CFileMapping(const char *zName)
: mh(INVALID_HANDLE_VALUE)
, mbCreatedByMe(false)
, mpHeader(NULL)
, mnBytes(0)
{
    Open (zName);
}

CFileMapping::~CFileMapping(void)
{
    Release();
}
bool CFileMapping::Create(const char *zName, unsigned int nBytes)
{
    Release();
    msName = zName;
    mnBytes = nBytes;
    Log ("CreateFileMapping");

    mh = ::CreateFileMapping (INVALID_HANDLE_VALUE, NULL, 
        PAGE_READWRITE, 0, nBytes, zName);
    if (!mh)
    {
        char zBuf[256];
        sprintf_s (zBuf, 256, "CreateFileMapping failed:\n%s\nLen %d", zName, nBytes);
        CMyWindows::DisplayLastError (GetLastError(), zBuf);
        return false;
    }

    mbCreatedByMe = true;
    if (Map(FILE_MAP_READ | FILE_MAP_WRITE))
    {
        memset (mpHeader, 0, nBytes);
        mpHeader->mMagic = SHARED_MEM_MAGIC;
		mpHeader->mVersion = mpHeader->umVersion;
        mpHeader->mDataOffset = sizeof(*mpHeader);
        return true;
    }
    return false;
}
bool CFileMapping::Open(const char * zName)
{
    Release();
    msName = zName;
    Log ("OpenFileMapping");

    mh = ::OpenFileMapping(FILE_MAP_READ,FALSE,zName);
    if (!mh)
    {
        char zBuf[256];
        sprintf_s (zBuf, 256, "OpenFileMapping failed: %s", zName);
        CMyWindows::DisplayLastError (GetLastError(), zBuf);
        return false;
    }
    return Map(FILE_MAP_READ);
}

bool CFileMapping::Map(DWORD dwDesiredAccess)
{
    Log ("MapViewOfFile");

    mpHeader = (CMyImage::SSharedMemHeader *)::MapViewOfFile(mh,
                        dwDesiredAccess,0,0, 0);
    if (!mpHeader)
    {
        char zBuf[256];
        sprintf_s (zBuf, 256, "MapViewOfFile failed:\n%s\nLen %u", (const char*)msName, mnBytes);
        CMyWindows::DisplayLastError (GetLastError(), zBuf);
        return false;
    }

    if (umpfLog)
        fprintf (umpfLog, "\n");
    return true;
}
bool CFileMapping::Valid(void)
{
    if (mh && (mh != INVALID_HANDLE_VALUE) && mpHeader)
        return true;
    return false;
}
void CFileMapping::Release(void)
{

    if (mpHeader)
    {
        Log ("Release");
        ::UnmapViewOfFile((LPVOID)mpHeader);
        mpHeader = NULL;
    }
    if (mh && (mh != INVALID_HANDLE_VALUE))
        ::CloseHandle(mh);
    mh = INVALID_HANDLE_VALUE;
}

void * CFileMapping::GetDataStart(void)
{
    if (!mpHeader)
        return NULL;

    return ((char *)mpHeader) + mpHeader->mDataOffset;
}

void CFileMapping::StartWrite(void)
{
    if (mpHeader)
    {
        mpHeader->mSync.miWriteStart++;
        if (umpfLog)
        {
            fprintf (umpfLog, "<StartWrite> %s  %d\n", (const char*)msName, mpHeader->mSync.miWriteStart);
            fflush (umpfLog);
        }  
    }
}

void CFileMapping::EndWrite(void)
{
    if (mpHeader)
    {
		mpHeader->mbSuspended = false;
        mpHeader->mSync.miWriteEnd = mpHeader->mSync.miWriteStart;
        if (umpfLog)
        {
            fprintf (umpfLog, "<EndWrite>   %s  %d\n", (const char*)msName, mpHeader->mSync.miWriteStart);
            fflush (umpfLog);
        }  
    }
}

void CFileMapping::Log(const char * zFunc)
{

    if (umbFileMappingLog && !umpfLog)
        umpfLog = CMyWindows::FOpenLogFile(CNamedObject::GetUniqueName("FileMapping"));
    if (umpfLog)
    {
        fprintf (umpfLog, "<%s> %s nBytes %d mh %p\n", zFunc, (const char*)msName, mnBytes, mh);
        fflush (umpfLog);
    }
}
