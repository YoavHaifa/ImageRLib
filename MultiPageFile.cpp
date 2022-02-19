#include "StdAfx.h"
#include "MultiPageFile.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\FileName.h"
#pragma warning( disable : 4355 )

CMultiPageFile::CMultiPageFile(const char* zfName)
	: CMetaDataBase(zfName)
	, mNamePattern(zfName, this)
	, mByteOffset(0)
	, mLength(0)
	, mpRaster(NULL)
	, mpData(NULL)
	, mnPages(0)
	, mPageLengthBytes(0)
{
	CString sName(zfName);
	CMyWindows::GetValueFromString(sName, "_width", mnCols);
	CMyWindows::GetValueFromString(sName, "_height", mnLinesInPage);
	mnPixelsInPage = mnCols * mnLinesInPage;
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
		CMyWindows::MessBox("<CMultiPageFile::CMultiPageFile> Unsupported data type", sType);
		SetDataType(DATA_TYPE_SHORT);
	}
	mPageLengthBytes = mnPixelsInPage * mDataUnitSize;
	mnPages = (int)(mLength / mPageLengthBytes);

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
CMultiPageFile::~CMultiPageFile(void)
{
	if (mpData)
		delete mpData;
	if (mpRaster)
		delete mpRaster;
}
void * CMultiPageFile::GetPageData(void)
{
	if (!mpRaster)
		return NULL;
	return mpRaster->GetDataStart();
}
bool CMultiPageFile::ReadFromFile(void)
{
	if (!mpRaster)
		return false;
	if (mpData)
		delete mpData;
	mpData = new unsigned char[mLength];

	CString sName (mNamePattern.GetName());
	FILE *pf = MyFOpen (sName, "rb");
	if (!pf)
		return false;

	bool bOK = true;
	CMyWindows::PrintStatus("Reading:", sName);
	size_t nRead = fread (mpData, 1, (size_t)mLength, pf);
	if (nRead < (size_t)mLength)
	{
		CMyWindows::DisplayLastError("Failed to Read Multi Page File");
		CMyWindows::MessBox(msName, "ReadFromFile Error");
		bOK = false;
	}
	fclose (pf);
	msName = sName;
	return bOK;
}
bool CMultiPageFile::SetPos(int iPosition)
{
	int iPrePos = mNamePattern.GetPosition(0)->miCurrent;
	mNamePattern.SetCurrent(iPosition);
	return iPrePos != mNamePattern.GetPosition(0)->miCurrent;
}
