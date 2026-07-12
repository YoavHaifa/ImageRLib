#pragma once
#include "TVolume.h"
#include "FileMapping.h"

template <typename T>
class CTSharedImage :
    public CTVolume<T>
{
public:
    using CTVolume<T>::mpHeader;
    using CTVolume<T>::mpaEntryHeaders;
    using CTVolume<T>::GetUniqueName;
    using CTVolume<T>::SetSize;
    using CTVolume<T>::GetSpecialHeaderSize;
    using CTVolume<T>::mpMapping;
    using CTVolume<T>::mpData;
    using CTVolume<T>::mnPixels;
    using CTVolume<T>::mnLines;
    using CTVolume<T>::mnCols;
    using CTVolume<T>::miFirst;
    using CTVolume<T>::miLast;
    using CTVolume<T>::mStep;
    using CTVolume<T>::GetNPixelsInImage;
    using CTVolume<T>::GetNPages;
    using CTVolume<T>::mnPages;
    using CTVolume<T>::mColor;
    using CTVolume<T>::GetHeader;
    using CTVolume<T>::Zero;
    using CTVolume<T>::GetLine;
    using CTVolume<T>::GetDataType;

    CTSharedImage(const char *zName, bool bUniqueName = true);
    CTSharedImage(const char *zName, int nLines, int nCols);
    virtual ~CTSharedImage(void);
    virtual bool Allocate(int nPixels);
    virtual void Release(void);

	virtual bool IsShared(void){return true;}


    virtual void OnAllUpdated(void)
    {
        if (mpHeader && mpaEntryHeaders)
        {
            int iWrite = mpHeader->mSync.miWriteStart;
            for (int i = 0; i < mnPages; i++)
			{
                mpaEntryHeaders[i].miWriteStart = iWrite;
                mpaEntryHeaders[i].miWriteEnd = iWrite;
				if (mpHeader->mDebug)
					SetPageSum(i);
			}
        }
        CMyImage::OnAllUpdated();
    }

	void SetPageSum(int iPage)
	{
		float fSum = 0;
		int nPixels = GetNPixelsInImage();
		T *pPage = mpData + iPage * nPixels;
		for (int i = 0; i < nPixels; i++)
		{
			fSum += (float)pPage[i];
		}
        mpaEntryHeaders[iPage].mSum = fSum;
	}


    T *GetImageStart(int iImage)
    {
        if (iImage < miFirst || iImage > miLast || !mpData)
            return NULL;
        return mpData + ((iImage - miFirst) / mStep) * GetNPixelsInImage();
    }
    T *GetImageStartRelative(int iImageRelative)
    {
        if (iImageRelative < 0 || iImageRelative >= GetNPages() || !mpData)
            return NULL;
        return mpData + iImageRelative * GetNPixelsInImage();
    }
private:
    CFileMapping mFileMapping;

    void SetDataType(void)
    {
        mpHeader->mDataType = GetDataType(mpData);
        mpHeader->mPixelByteLen = sizeof(T);
    }

public:
    bool ShouldUpdatePage(int iPage);
    void OnPageUpdate(int iPage);
	template<class R>
	void CopyFromRaster(R *pSrcRaster) {
		Zero();
		for (int iLine = 0; iLine < mnLines; iLine++)
		{
			R* pSrcLine = pSrcRaster + iLine * mnCols;
			T* pLine = GetLine(iLine);
			for (int iCol = 0; iCol < mnCols; iCol++)
			{
				pLine[iCol] = (T)pSrcLine[iCol];
			}
		}
	}
};

#ifndef __TSHAREDIMAGE_CPP__
#include "TSharedImage.cpp"
#endif

