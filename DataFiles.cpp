#include "StdAfx.h"
#include "DataFiles.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\FileName.h"
#pragma warning( disable : 4355 )

CDataFiles::CDataFiles(const char *zfName)
: CMetaDataBase(zfName)
, mNamePattern(zfName,this)
, mByteOffset(0)
, mLength(0)
, mpRaster(NULL)
{
	CString sName(zfName);
	CMyWindows::GetValueFromString(sName, "_width", mnCols);
	CMyWindows::GetValueFromString(sName, "_height", mnLinesInPage);
	int tmp = 0;
	if (CMyWindows::GetValueFromString(sName, "_ofs", tmp))
		mByteOffset = (unsigned long)tmp;

	mLength = CMyWindows::GetFileLength(zfName);
	if (mLength < 1)
	{
		CString sError;
		if (CFileName::Exist(zfName))
			sError = "Empty File <";
		else
			sError = "No File <";
		sError += zfName;
		sError += ">";

		CMyWindows::MessBox(sError, "Construct Data File");
		return;
	}
	CFileName fName(zfName);
	CString sType (fName.GetMetaType());
	if (sType == "short")
		SetDataType(DATA_TYPE_SHORT);
	else if (sType == "int")
		SetDataType(DATA_TYPE_INT);
	else if (sType == "float")
		SetDataType(DATA_TYPE_FLOAT);
	else if (sType == "double")
		SetDataType(DATA_TYPE_DOUBLE);
	else
	{
		CMyWindows::MessBox("<CDataFiles::CDataFiles> Unsupported data type", sType);
		SetDataType(DATA_TYPE_SHORT);
	}

	if (!mnLinesInPage && mnCols > 0)
	{
		int unitSize = CMyImage::maDataSizes[mDataType];
		int lineSize = unitSize * mnCols;
		mnLinesInPage = (int)((mLength + (lineSize - 1)) / lineSize);
	}

	mpRaster = CreatePage(sName + "Raster");
	if (mpRaster && mnLinesInPage > 0 && mnCols > 0)
		mpRaster->SetSize(mnLinesInPage, mnCols);

	ReadFromFile();
}
CDataFiles::~CDataFiles(void)
{
	if (mpRaster)
		delete mpRaster;
}
void * CDataFiles::GetPageData(void)
{
	if (!mpRaster)
		return NULL;
	return mpRaster->GetDataStart();
}
bool CDataFiles::ReadFromFile(void)
{
	if (!mpRaster)
		return false;

	CString sName (mNamePattern.GetName());
	FILE *pf = MyFOpen (sName, "rb");
	if (!pf)
		return false;

	bool bOK = true;
	size_t nRead = fread (mpRaster->GetDataStart(), 1, (size_t)mLength, pf);
	if (nRead < (size_t)mLength)
	{
		CMyWindows::MessBox("Failed to read from file", "ReadFromFile Error");
		bOK = false;
	}
	fclose (pf);
	msName = sName;
	return bOK;
}
bool CDataFiles::SetPos(int iPosition)
{
	int iPrePos = mNamePattern.GetPosition(0)->miCurrent;
	mNamePattern.SetCurrent(iPosition);
	return iPrePos != mNamePattern.GetPosition(0)->miCurrent;
}
