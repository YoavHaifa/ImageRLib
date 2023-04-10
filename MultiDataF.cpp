#include "stdafx.h"
#include "MultiDataF.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\FileName.h"

CMultiDataF::CMultiDataF(const char* zfName)
	: CMetaDataBase(zfName)
	, mpVolume(NULL)
	, miFirst(1)
	, miCurrent(0)
	, mnPages(0)
	, mnPixelsInPage(0)
	, mInputPageLenBytes(0)
	, mPageLenBytes(0)
	, mbInputIsFloat(false)
{
	// Check input file
	mFileLength = CFileName::GetFileLength(zfName);
	if (mFileLength < 1000)
	{
		CMyWindows::MessBox("<CMultiDataF::CMultiDataF> no such data file (or too small)", "Input Error");
		return;
	}

	// Set volume size
	mnLinesInPage = 512;
	mnCols = 512;

	CFileName fName(msName);
	CString sPrivate(fName.Private());
	if (CMyWindows::GetValueFromString(sPrivate, "_matrix", mnCols))
	{
		mnLinesInPage = mnCols;
	}
	else if (CMyWindows::GetValueFromString(sPrivate, "_mat", mnCols))
	{
		mnLinesInPage = mnCols;
	}
	else
	{
		CMyWindows::GetValueFromString(sPrivate, "_width", mnCols);
		CMyWindows::GetValueFromString(sPrivate, "_height", mnLinesInPage);
	}
	mnPixelsInPage = mnCols * mnLinesInPage;
	mPageLenBytes = mnPixelsInPage * sizeof(float);

	mbInputIsFloat = (sPrivate.Find(".float.") > 0);
	mInputPageLenBytes = mbInputIsFloat ? mPageLenBytes : mnPixelsInPage * sizeof(short);
	mnPages = (int)(mFileLength / mInputPageLenBytes);

	// Initialize volume
	mpVolume = new CTVolume<float>(zfName);
	mpVolume->SetVolumeSize(mnLinesInPage, mnCols, 0, mnPages-1);

	LoadFile();
}
CMultiDataF::CMultiDataF(CMultiDataF& other, const char *zExtName)
	: CMetaDataBase(other.msName + zExtName)
	, mpVolume(NULL)
	, miFirst(other.miFirst)
	, miCurrent(other.miCurrent)
	, mnPages(other.mnPages)
	, mnPixelsInPage(other.mnPixelsInPage)
	, mInputPageLenBytes(other.mInputPageLenBytes)
	, mPageLenBytes(other.mPageLenBytes)
	, mbInputIsFloat(other.mbInputIsFloat)
{
	mFileLength = other.mFileLength;
	mnLinesInPage = other.mnLinesInPage;
	mnCols = other.mnCols;

	mpVolume = new CTVolume<float>(msName);
	mpVolume->SetVolumeSize(mnLinesInPage, mnCols, 0, mnPages - 1);
	mpVolume->Zero();
}
CMultiDataF::~CMultiDataF()
{
	if (mpVolume)
		delete mpVolume;
}

void* CMultiDataF::GetPageData(void)
{
	return mpVolume->GetImageStart(miCurrent);
}

float* CMultiDataF::GetImageData(int iImage)
{
	if (iImage < miFirst)
		return NULL;
	if (iImage >= miFirst + mnPages)
		return NULL;
	return mpVolume->GetImageStart(iImage - miFirst);
}

bool CMultiDataF::UpdatePageData(void) 
{
	return true;
}

int CMultiDataF::GetNPages()
{
	return mpVolume->GetNPages();
}

bool CMultiDataF::SetCurrent(int i)
{
	if (i < miFirst)
		return false;
	if (i >= miFirst + mnPages)
		return false;
	miCurrent = i;
	return true;
};

bool CMultiDataF::LoadFile()
{
	FILE* pf = MyFOpenWithErrorBox(msName, "rb", "Multi Data File");
	if (!pf)
		return false;

	float* pRaster = (float *)mpVolume->GetDataStart();

	int nPixelsInFile = mnPixelsInPage * mnPages;
	size_t nRead = 0;

	CMyWindows::PrintStatus("Loading:", msName);

	if (mbInputIsFloat)
	{
		nRead = fread(pRaster, sizeof(float), nPixelsInFile, pf);
	}
	else
	{
		short* pShort = new short[nPixelsInFile];
		nRead = fread(pShort, sizeof(short), nPixelsInFile, pf);
		for (int i = 0; i < nPixelsInFile; i++)
			pRaster[i] = (float)pShort[i];
		delete pShort;
	}
	fclose(pf);
	if (nRead < nPixelsInFile)
	{
		CMyWindows::MessBox("Failed to read from input file", "Data Error");
		return false;
	}
	return true;
}
void CMultiDataF::LogImage(CLogFile& fLog, int iImage)
{
	if (!fLog)
		return;

	fLog.Flush("<LogImage>", msName);
	fLog.Flush("iImage", iImage);
	float* pImage = GetImageData(iImage);
	float minValue = pImage[0];
	float maxValue = pImage[0];
	float sum = 0;
	for (int i = 0; i < mnPixelsInPage; i++)
	{
		float value = pImage[i];
		if (value < minValue)
			minValue = value;
		if (value > maxValue)
			maxValue = value;
		sum += value;
	}
	float average = sum / mnPixelsInPage;
	fLog.Printf("Average %f, Range [%f - %f]", average, minValue, maxValue);
}
void CMultiDataF::Zero()
{
	if (mpVolume)
		mpVolume->Zero();
}
bool CMultiDataF::SaveToFile(const char* zDir)
{
	if (!mpVolume)
		return false;

	CString sfName;
	if (zDir)
	{
		sfName += zDir;
		sfName += "\\";
	}
	sfName += mpVolume->Name();
	return mpVolume->Dump(sfName);
}
