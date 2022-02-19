#pragma once
#include "MetaDataBase.h"
#include "FileNamePattern.h"

class AFX_EXT_CLASS CDataFiles :
	public CMetaDataBase
{
public:
	CDataFiles(const char* zfName);
	virtual ~CDataFiles(void);
	
	virtual void * GetPageData(void);
	virtual bool UpdatePageData(void){return ReadFromFile();};

	bool ReadFromFile(void);
	bool SetPos(int iPosition);

private:
    CFileNamePattern mNamePattern;
	unsigned long mByteOffset;
    ULONG64 mLength;
	class CMyImage *mpRaster;
};
