#include "StdAfx.h"

#include ".\volume.h"
#include ".\tvolume.h"
#include "Position.h"
#include "..\yUtils\XMLDump.h"

CVolume::CVolume(void)
: CNamedObject ("Volume")
, mnPages(1)
, mnLoaded(0)
, mMmPerPixelPage(1.0f)
, miFirst(0)
, miLast(0)
, mStep(1)
, mpMapping(NULL)
, mpaEntryHeaders(NULL)
, mbShouldDeleteMapping(false)
{
}
CVolume::~CVolume(void)
{
    if (mbShouldDeleteMapping && mpMapping)
        delete mpMapping;
}
bool CVolume::SetRange(int first, int last, int step)
{
    if (last < first)
        return false;

    miFirst = first;
    miLast = last;
	mStep = max (1, step);
    mnPages = (last - first) / mStep + 1;
    return true;
}
void CVolume::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope firstGraph("Volume",xmlDump);
    CNamedObject::SaveState(xmlDump);
    if (mDumpCount)
        return;

    xmlDump.Write ("first", miFirst);
    xmlDump.Write ("last", miLast);
	if (mStep != 1)
		xmlDump.Write ("step", mStep);
    xmlDump.Write ("n_pages", mnPages);

	if (mpaEntryHeaders && mnPages > 0)
	{
		CXMLDumpScope graph("pages_headers",xmlDump);
		for (int i = 0; i < mnPages; i++)
		{
			if (i == 0 || 
				((i > 0) && (mpaEntryHeaders[i] != mpaEntryHeaders[i-1])) || 
				(i == mnPages - 1))
			{
				char zBuf[128];
				sprintf_s(zBuf,sizeof(zBuf),"entry_%d",i+1);
				mpaEntryHeaders[i].SaveState(xmlDump,zBuf);
			}
		}
	}
}
CMyImage::SSharedMemHeader *CVolume::GetHeader(void)
{
    if (!mpMapping)
        return NULL;
    return mpMapping->GetHeader();
}
unsigned int CVolume::GetSpecialHeaderSize(void)
{
    return mnPages * sizeof (CMyImage::SSharedEntryHeader);
}
CVolume * CVolume::GetNew (const char *zName, EMyImageDataType eDataType)
{
    CVolume *pVolume = NULL;
	switch (eDataType) 
	{
    case DATA_TYPE_SHORT:	
        pVolume = new CTVolume<short>(zName);
        break;
    case DATA_TYPE_USHORT:
        pVolume = new CTVolume<unsigned short>(zName);
        break;
    case DATA_TYPE_INT:
        pVolume = new CTVolume<int>(zName);
        break;
    case DATA_TYPE_UINT:
        pVolume = new CTVolume<unsigned int>(zName);
        break;
    case DATA_TYPE_FLOAT:
        pVolume = new CTVolume<float>(zName);
        break;
    case DATA_TYPE_DOUBLE:
        pVolume = new CTVolume<double>(zName);
        break;
    case DATA_TYPE_BOOL:
        pVolume = new CTVolume<bool>(zName);
        break;
    case DATA_TYPE_CHAR:
        pVolume = new CTVolume<char>(zName);
        break;
    case DATA_TYPE_COLORREF:
        pVolume = new CTVolume<COLORREF>(zName);
        break;
    default:
        break;
    }
    return pVolume;
}
CVolume * CVolume::GetNew (const char *zName, EMyImageDataType eDataType, 
                           int nLines, int nCols, CPosition *pPosition)
{
	int first = pPosition->miFirst;
	int last = pPosition->miLast;

	int n = pPosition->GetNFiles();
    if (n > 1000)
    {
        char zBuf[256];
        sprintf_s (zBuf, 256, "<CVolume::GetNew> %d - %d may be too big", first, last);
        CMyWindows::MessBox(zBuf, "Warning");
    }
    CVolume *pVolume = GetNew(zName, eDataType);
    if (pVolume)
    {
        pVolume->SetVolumeSize(nLines, nCols,first,last, pPosition->mStep);
    }
    return pVolume;
}
CVolume * CVolume::GetNew (class CFileMapping *pMapping, bool bShouldDeleteMapping)
{
    CMyImage::SSharedMemHeader *pHeader = pMapping->GetHeader();
    if (!pHeader)
        return NULL;
    CVolume *pVolume = GetNew(pMapping->msName, pHeader->mDataType);
    if (!pVolume)
        return NULL;
    pVolume->GetDataFromMappingHeader(pMapping);
    pVolume->mbShouldDeleteMapping = bShouldDeleteMapping;
    return pVolume;
}
void CVolume::GetDataFromMappingHeader (class CFileMapping *pMapping)
{
    mpMapping = pMapping;
    CMyImage::SSharedMemHeader *pHeader = pMapping->GetHeader();
    miFirst = pHeader->miFirst;
    miLast = pHeader->miLast;
	mStep = pHeader->mStep;
    mnPages = (miLast - miFirst) / mStep + 1;
    mnLoaded = mnPages;
    if (pHeader->mSpecialHeaderOffset)
        mpaEntryHeaders = (CMyImage::SSharedEntryHeader *)
            (((char *)pHeader) + pHeader->mSpecialHeaderOffset);
    AttachToMapping();
}
bool CVolume::GetRelativeId(unsigned int iImage, int &oiRelative)
{
    if (!mpMapping || !mpaEntryHeaders)
        return false;
    if ((int)iImage < miFirst || (int)iImage > miLast)
        return false;

    oiRelative = (iImage - miFirst) / mStep;
	return true;
}
bool CVolume::StartRead(unsigned int iImage)
{
	int iRelative;
	if (!GetRelativeId(iImage, iRelative))
        return false;
    
    //mpaEntryHeaders[iRelative].miReadStart = mpMapping->GetHeader()->mSync.miWriteEnd;
    return true;
}
bool CVolume::StartReadRelative(unsigned int /* iImageRelative */)
{
    //mpaEntryHeaders[iImageRelative].miReadStart = mpMapping->GetHeader()->mSync.miWriteEnd;
    return true;
}
bool CVolume::EndRead(unsigned int iImage)
{
	int iRelative;
	if (!GetRelativeId(iImage, iRelative))
        return false;
    
    //mpaEntryHeaders[iRelative].miReadEnd = mpMapping->GetHeader()->mSync.miWriteEnd;
    return true;
}
bool CVolume::EndReadRelative(unsigned int /* iImageRelative */)
{
    //mpaEntryHeaders[iImageRelative].miReadEnd = mpMapping->GetHeader()->mSync.miWriteEnd;
    return true;
}
bool CVolume::IsImageValid(unsigned int iImage)
{
	int iRelative;
	if (!GetRelativeId(iImage, iRelative))
        return false;
    
    if (mpaEntryHeaders[iRelative].miWriteEnd == mpMapping->GetHeader()->mSync.miWriteStart)
        return true;
    return false;
}
bool CVolume::ShouldUpdateImage(int iImage)
{
	int iRelative;
	if (!GetRelativeId(iImage, iRelative))
        return false;
    
    if (mpaEntryHeaders[iRelative].miWriteEnd == mpMapping->GetHeader()->mSync.miWriteStart)
        return false;
    return true;
}
void CVolume::SetVolumeHeader(CMyImage::SSharedMemHeader *pHeader)
{
    if (pHeader)
    {
        pHeader->mnPages = mnPages;
        pHeader->miFirst = miFirst;
        pHeader->miLast = miLast;
		pHeader->mStep = mStep;
        pHeader->mbVolume = true;
    }
}
bool CVolume::SetVolumeSizeLike(CVolume &other, CMyImage &image)
{
    return SetVolumeSize(image.mnLines, image.mnCols, other.miFirst, other.miLast, other.mStep);
}

bool CVolume::SetBedPos(float first, float second)
{
    CMyImage::SSharedMemHeader *pHeader = GetHeader();
    if (!pHeader)
        return false;

    pHeader->mFirstBedPos = first;
    pHeader->mSecondBedPos = second;
    return true;
}
