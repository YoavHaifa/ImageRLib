#pragma once
#include "TImage.h"
#include "Volume.h"
#include "..\yUtils\FileName.h"
#include "..\yUtils\MyWindows.h"

template <typename T>
class CTVolume :
    public CTImage<T>, public CVolume
{
public:
    using CTImage<T>::mnLines;
    using CTImage<T>::mnCols;
    using CTImage<T>::mnPixels;
    using CTImage<T>::mpData;
    using CTImage<T>::GetLine;
    using CTImage<T>::mpHeader;
    using CTImage<T>::GetTypeString;
    using CTImage<T>::GetDumpNamePrefix;

    CTVolume(const char *zName)
        : CTImage<T>(zName)
    {
    }

    virtual ~CTVolume(void)
    {
    }

    virtual bool SetVolumeSize(int nLines, int nCols, int first, int last, int step = 1)
    {
        if (!SetRange(first, last, step))
            return false;

        if (!CMyImage::SetSize(nLines, nCols))
            return false;

        SetVolumeHeader(mpHeader);
        return true;
    }
    CString Name(void)
    {
        return CMyImage::Name();
    }
    unsigned int GetNVoxels(void)
    {
        return mnPages * mnLines * mnCols;
    }

    virtual int ComputeNumberOfRequiredPixels(void){return mnPages * mnLines * mnCols;}

    T * GetImageLine(unsigned int iImage, int iLine)
    {
		T *mpImageStart = GetImageStart(iImage);
		if (!mpImageStart)
			return NULL;
		return mpImageStart + iLine * mnCols;
	}
    T * GetImageStart(unsigned int iImage)
    {
        if (!mpData)
            return NULL;
        if ((int)iImage < miFirst || (int)iImage > miLast)
            return NULL;

        int iRelativeImage = (iImage - miFirst) / mStep;
        int nImagePixels = mnLines * mnCols;
        return mpData + iRelativeImage * nImagePixels;
    }

    virtual void *GetPageVP (int iPage)
    {
        if (!mpData || iPage < miFirst || iPage > miLast)
            return NULL;

        int iRelativePage = (iPage - miFirst) / mStep;
        int pageLen = mnLines * mnCols;
        return mpData + iRelativePage * pageLen;
    }

	virtual void *GetPageRelativeVP (int iRelativePage)
	{
		if (!mpData || iRelativePage < 0 || iRelativePage >= mnPages)
            return NULL;

        int pageLen = mnLines * mnCols;
        return mpData + iRelativePage * pageLen;
	}

    virtual void *GetPageVP2d (int iRow, int iPage)
    {
		if (mpHeader->mnPages && mpHeader->mnImagesInRow)
		{
			int nImageRows = mpHeader->mnPages / mpHeader->mnImagesInRow;
			if (!mpData || iPage < miFirst || iPage > miLast || iRow < 0 || iRow >= nImageRows)
		        return NULL;
		}
		else
		{
			char zBuf[128];
			sprintf_s (zBuf, "%s\nHeader: mnPages %d mnImagesInRow %d", (const char*)Name(), mpHeader->mnPages, mpHeader->mnImagesInRow);
			CMyWindows::MessBox(zBuf, "Bad 2D images array");
			return NULL;
		}

		int iRelativePage = (iPage - miFirst) / mStep + iRow * mpHeader->mnImagesInRow;
        int pageLen = mnLines * mnCols;
        return mpData + iRelativePage * pageLen;
    }
    virtual bool OnLoad(int nLoaded)
    {
        if (nLoaded > mnLoaded)
        {
            mnLoaded = nLoaded;
            CVolume::OnChange();
            return true;
        }
        return false;
    }
    virtual void AttachToMapping (void)
    {
        mpHeader = mpMapping->GetHeader();
        mpData = (T *)((char *)mpHeader + mpHeader->mDataOffset);

        CMyImage::GetDataFromMappingHeader();
    }
    bool ZeroImage(int iImage)
    {
        T *pStart = GetImageStart(iImage);
        if (pStart)
        {
            unsigned long size = mnCols * mnLines * sizeof(T);
            memset (pStart, 0, size);
            return true;
        }
        return false;
    }
    bool DumpImage(int iImage)
    {
        T* pStart = GetImageStart(iImage);
        if (!pStart)
            return false;

        CString sPrefix = GetDumpNamePrefix();
        CString sType(GetTypeString());
        char zName[256];
        sprintf_s(zName, 256, "%s_i%03d_width%03d_height%03d.%s.TImage", (const char*)sPrefix,
            iImage, mnCols, mnLines, (const char*)sType);
        FILE* pf = MyFOpen(zName, "wb");
        if (pf)
        {
            unsigned long size = mnCols * mnLines * sizeof(T);
            fwrite(pStart, 1, size, pf);
            fclose(pf);
            return true;
        }
        return false;
    }
    bool DumpVolume(const char *zfName, CString &osDumpName)
    {
        T* pStart = GetImageStart(0);
        if (!pStart)
            return false;

        //CString sPrefix = GetDumpNamePrefix();
        CString sType(GetTypeString());
        char zName[256];
        sprintf_s(zName, 256, "%s_width%03d_height%03d.%s.TImage", zfName,
            mnCols, mnLines, (const char*)sType);
        FILE* pf = MyFOpen(zName, "wb");
        if (pf)
        {
            unsigned long size = mnCols * mnLines * mnPages * sizeof(T);
            fwrite(pStart, 1, size, pf);
            fclose(pf);
            osDumpName = zName;
            return true;
        }
        return false;
    }
};
