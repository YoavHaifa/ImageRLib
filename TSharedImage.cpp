#include "StdAfx.h"
#define __TSHAREDIMAGE_CPP__
#include ".\tsharedimage.h"
#include "..\yUtils\MyWindows.h"

template<typename T>
CTSharedImage<T>::CTSharedImage(const char *zName, bool bUniqueName)
: CTVolume<T>(bUniqueName ? (const char*)GetUniqueName(zName) : zName)
{
}
template<typename T>
CTSharedImage<T>::CTSharedImage(const char *zName, int nLines, int nCols)
: CTVolume<T>(GetUniqueName(zName))
{
	SetSize(nLines, nCols);
}
template<typename T>
CTSharedImage<T>::~CTSharedImage(void)
{
}
template<typename T>
bool CTSharedImage<T>::Allocate(int nPixels)
{
    int nBytes = nPixels * sizeof(T);
    int nBytesHeader = sizeof (CMyImage::SSharedMemHeader);
    nBytes += nBytesHeader;
    int nBytesDataHeader = GetSpecialHeaderSize();
    nBytes += nBytesDataHeader;

    if (!mFileMapping.Create (CMyImage::msName, nBytes))
        return false;

    mpHeader = mFileMapping.GetHeader();
    mpMapping = &mFileMapping; // For Volume

    mpHeader->mSpecialHeaderOffset = nBytesHeader;
    mpHeader->mDataOffset = nBytesHeader + nBytesDataHeader;

    mpaEntryHeaders = (CMyImage::SSharedEntryHeader *)(((char *)mpHeader) + mpHeader->mSpecialHeaderOffset);
    mpData = (T *)(((char *)mpHeader) + mpHeader->mDataOffset);
    mnPixels = nPixels;
    mpHeader->mnLines = mnLines;
    mpHeader->mnCols = mnCols;
    mpHeader->mnPages = 1;
    mpHeader->mByteLength = nBytes;
    if (mColor)
        mpHeader->mColor = mColor;
    SetDataType();
    return true;
}
template<typename T>
void CTSharedImage<T>::Release(void)
{
    mFileMapping.Release();
    mpHeader = NULL;
    mpData = NULL;
}
template<typename T>
void CTSharedImage<T>::OnPageUpdate(int iPage)
{
    if (iPage < miFirst || iPage > miLast)
        return;
    int iEntry = (iPage - miFirst) / mStep;

    if (mpaEntryHeaders)
	{
		int iWrite = GetHeader()->mSync.miWriteStart;
        mpaEntryHeaders[iEntry].miWriteStart = iWrite;
        mpaEntryHeaders[iEntry].miWriteEnd = iWrite;
	}
	if (mpHeader)
		mpHeader->mbSuspended = false;
}
template<typename T>
bool CTSharedImage<T>::ShouldUpdatePage(int iPage)
{
    if (iPage < miFirst || iPage > miLast || !mpaEntryHeaders)
        return false;
    iPage = (iPage - miFirst) / mStep;

    return mpaEntryHeaders[iPage].miWriteEnd < GetHeader()->mSync.miWriteStart;
}
