#pragma once
#include "MetaDataBase.h"
#include "FileNamePattern.h"

class AFX_EXT_CLASS CMultiPageFile :
	public CMetaDataBase
{
public:
	CMultiPageFile(const char* zfName);
	virtual ~CMultiPageFile(void);
	
	virtual void * GetPageData(void);
	virtual bool UpdatePageData(void){return ReadFromFile();};

	bool ReadFromFile(void);
	bool SetPos(int iPosition);
	int GetNPages() { return mnPages; }
	__int64 GetLength() { return mLength; }
	void * GetDataStart() { return mpData; }


private:
    CFileNamePattern mNamePattern;
	unsigned long mByteOffset;
    __int64 mLength;
	int mnPages;
	int mnPixelsInPage;
	unsigned int mPageLengthBytes;
	class CMyImage *mpRaster;
	void* mpData;
};
