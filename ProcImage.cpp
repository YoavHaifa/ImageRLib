#include "StdAfx.h"
#include "ProcImage.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\FileName.h"

CProcImage::CProcImage(const char* zfName)
	: msfName(zfName)
	, mpfRead(NULL)
	, mnImages(0)
	, mInputImageSizeBytes(0)
	, mOutputImageSizeBytes(0)
	, mpInShortVolume(NULL)
	, mpOutShortVolume(NULL)
	, mpInVolume(NULL)
	, mpMidVolume(NULL)
	, mpOutVolume(NULL)
	, mpOutVolume2(NULL)
	, mpInputImage(NULL)
	, mnCols(512)
	, mnLines(512)
{
	CMyWindows::GetValueFromString(msfName, "_width", mnCols);
	CMyWindows::GetValueFromString(msfName, "_height", mnLines);
	mnPixelsInImage = mnLines * mnCols;
	mbShortInput = msfName.Find(".float.") < 0;
	mnOutCols = mnCols;
	mnOutLines = mnLines;

	mFileLen = CMyWindows::GetFileLength(msfName);

	if (mbShortInput)
		mInputImageSizeBytes = mnPixelsInImage * sizeof(short);
	else
		mInputImageSizeBytes = mnPixelsInImage * sizeof(float);
	mOutputImageSizeBytes = mnPixelsInImage * sizeof(float);

	if (mInputImageSizeBytes < 100)
	{
		CMyWindows::MessBox(zfName, "Bad Input - no dimensions");
		return;
	}
	mnImages = (int)(mFileLen / mInputImageSizeBytes);
	if (mnImages < 1)
	{
		CMyWindows::MessBox(zfName, "Bad Input - no images");
		return;
	}
	mnPixelsInVolume = mnImages * mnPixelsInImage;

	if (mbShortInput)
	{
		mpInShortVolume = new CTVolume<short>(zfName);
		mpInShortVolume->SetVolumeSize(mnLines, mnCols, 0, mnImages - 1);
	}
	else
	{
		mpInVolume = new CTVolume<float>(zfName);
		mpInVolume->SetVolumeSize(mnLines, mnCols, 0, mnImages - 1);
	}
}
CProcImage::~CProcImage()
{
	if (mpfRead)
		fclose(mpfRead);

	if (mpInShortVolume)
		delete mpInShortVolume;
	if (mpInVolume)
		delete mpInVolume;
	if (mpMidVolume)
		delete mpMidVolume;
	if (mpOutVolume)
		delete mpOutVolume;
	if (mpOutVolume2)
		delete mpOutVolume2;
	if (mpOutShortVolume)
		delete mpOutShortVolume;
}

bool CProcImage::ReadInputVolume()
{
	if (!Open4Read())
		return false;

	bool bOK = true;
	size_t nRead = 0;
	if (mbShortInput)
	{
		short* pData = (short *)mpInShortVolume->GetDataStart();
		nRead = fread(pData, mInputImageSizeBytes, mnImages, mpfRead);
	}
	else
	{
		float* pData = (float *)mpInVolume->GetDataStart();
		nRead = fread(pData, mInputImageSizeBytes, mnImages, mpfRead);
	}
	if (nRead < mnImages)
	{
		CMyWindows::MessBox("Failed to read input file", "Data Error");
		bOK = false;
	}

	fclose(mpfRead);
	mpfRead = NULL;
	return bOK;
}

bool CProcImage::Open4Read()
{
	if (!CFileName::Exist(msfName))
	{
		CMyWindows::MessBox(msfName, "Missing File");
		return false;
	}

	__int64 len = CMyWindows::GetFileLength(msfName);
	if (!len)
	{
		CMyWindows::MessBox("No file or empty file", "Input Error");
		return false;
	}
	mnImages = (int)(len / mInputImageSizeBytes);
	if (!mnImages)
	{
		CMyWindows::MessBox("File length is less than 1 full image", "Input Error");
		return false;
	}

	mpfRead = MyFOpenWithErrorBox(msfName, "rb", "Input Images");
	if (!mpfRead)
		return false;

	return true;
}

bool CProcImage::ReadImage()
{
	size_t nRead = fread(mpInputImage, 1, mInputImageSizeBytes, mpfRead);
	if (nRead < mInputImageSizeBytes)
		return false;
	return true;
}

bool CProcImage::AllocateVolume(CTVolume<short>*& pVolume)
{
	if (pVolume)
		delete pVolume;

	pVolume = new CTVolume<short>("OutputVolume");
	if (!pVolume->SetVolumeSize(mnLines, mnCols, 0, mnImages - 1))
		return false;

	return true;
}

bool CProcImage::AllocateVolume(CTVolume<float>*& pVolume)
{
	if (pVolume)
		delete pVolume;

	pVolume = new CTVolume<float>("OutputVolume");
	if (!pVolume->SetVolumeSize(mnLines, mnCols, 0, mnImages - 1))
		return false;

	return true;
}

bool CProcImage::AllocateOutVolume(CTVolume<float>*& pVolume)
{
	if (pVolume)
		delete pVolume;

	pVolume = new CTVolume<float>("OutputVolume");
	if (!pVolume->SetVolumeSize(mnOutLines, mnOutCols, 0, mnImages - 1))
		return false;

	return true;
}

bool CProcImage::AllocateVolume2(CTVolume<float>*& pVolume)
{
	if (pVolume)
		delete pVolume;

	pVolume = new CTVolume<float>("OutputVolume2");
	if (!pVolume->SetVolumeSize(mnLines*2, mnCols*2, 0, mnImages - 1))
		return false;

	return true;
}

bool CProcImage::AllocateOutputVolume()
{
	return AllocateVolume(mpOutVolume);
}

bool CProcImage::WriteOutputVolume(CTVolume<short>* pVolume, const char* zfName)
{
	FILE* pfWrite = MyFOpenWithErrorBox(zfName, "wb", "Output Short Images");
	if (!pfWrite)
		return false;

	CMyWindows::PrintStatus("Writing", zfName);

	bool bOK = true;
	short* pData = (short*)pVolume->GetDataStart();
	int outputImageSizeBytes = mnPixelsInImage * sizeof(short);

	size_t nWritten = fwrite(pData, outputImageSizeBytes, mnImages, pfWrite);
	if (nWritten < mnImages)
	{
		CMyWindows::MessBox("Failed to write output file", "File Error");
		bOK = false;
	}
	fclose(pfWrite);
	return bOK;
}

bool CProcImage::WriteOutputVolume(CTVolume<float>* pVolume, const char* zfName)
{
	FILE* pfWrite = MyFOpenWithErrorBox(zfName, "wb", "Output Images");
	if (!pfWrite)
		return false;

	CMyWindows::PrintStatus("Writing", zfName);

	bool bOK = true;
	float* pData = (float*)pVolume->GetDataStart();
	size_t nWritten = fwrite(pData, mOutputImageSizeBytes, mnImages, pfWrite);
	if (nWritten < mnImages)
	{
		CMyWindows::MessBox("Failed to write output file", "File Error");
		bOK = false;
	}
	fclose(pfWrite);
	return bOK;
}

bool CProcImage::WriteOutputVolume(const char* zfName)
{
	return WriteOutputVolume(mpOutVolume, zfName);
}

bool CProcImage::WriteOutputVolume()
{
	CMyWindows::PrintStatus("Writing output volume...");
	if (mpOutVolume)
		WriteOutputVolume(mpOutVolume, msfOutName);
	else if (mpOutShortVolume)
		WriteOutputVolume(mpOutShortVolume, msfOutName);
	else
	{
		CMyWindows::MessBox("No Output Volume", "SW Error");
		return false;
	}

	CMyWindows::OnOutputReady(msfOutName);
	return true;
}

void CProcImage::ShortToFloat()
{
	if (!mpInShortVolume)
		return;

	// Compute output name
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	if (msfName.Find("_width") < 0)
	{
		char zBuf[128];
		sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnCols, mnLines);
		msfOutName += zBuf;
	}
	msfOutName += ".float.dat";


	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!AllocateOutputVolume())
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Floating image", iImage);
		short* pInImage = mpInShortVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		for (int i = 0; i < mnPixelsInImage; i++)
			pOutImage[i] = pInImage[i];
	}

	WriteOutputVolume();
}

void CProcImage::FloatToShort()
{
	if (!mpInVolume)
		return;

	// Compute output name
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	if (msfName.Find("_width") < 0)
	{
		char zBuf[128];
		sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnCols, mnLines);
		msfOutName += zBuf;
	}
	msfOutName += ".short.dat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!AllocateVolume(mpOutShortVolume))
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Floating image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		short* pOutImage = mpOutShortVolume->GetImageStart(iImage);
		for (int i = 0; i < mnPixelsInImage; i++)
			pOutImage[i] = (short)pInImage[i];
	}

	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(mpOutShortVolume, msfOutName);
	CMyWindows::PrintStatus("Short output volume ready");
}

void CProcImage::ComputeOutName(const char* zDesc, int value)
{
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	msfOutName += "_";
	msfOutName += zDesc;
	if (value >= 0)
	{
		char zBuf[128];
		_itoa_s(value, zBuf, sizeof(zBuf), 10);
		msfOutName += zBuf;
	}
	msfOutName += ".float.dat";
}

bool CProcImage::SmoothPrologue()
{
	if (mbShortInput)
	{
		CMyWindows::MessBox("Smooth requires float input", "Input Error");
		return false;
	}

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return false;

	if (!AllocateOutputVolume())
		return false;

	return true;
}

void CProcImage::SmoothEpilogue(const char* zDesc, int value)
{
	ComputeOutName(zDesc, value);
	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(msfOutName);
	CMyWindows::PrintStatus("Smoothed output volume ready");
}

void CProcImage::InterpolateEverySecondLine(bool bCreateFlags)
{
	if (!mpInVolume)
		return;

	// Compute output name
	if (msfName.Find("_target") > 0)
	{
		msfOutName = msfName;
		msfOutName.Replace("_target", "_InterpLines");
		if (bCreateFlags)
		{
			msfOutName2 = msfName;
			msfOutName2.Replace("_target", "_InterpFlags");
		}
	}
	else
	{
		CFileName fName(msfName);
		msfOutName = fName.NameWithoutTypeAndMetaType();
		if (msfName.Find("_width") < 0)
		{
			char zBuf[128];
			sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnCols, mnLines);
			msfOutName += zBuf;
		}
		msfOutName += "_InterpLines.float.dat";
	}

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!AllocateOutputVolume())
		return;
	if (bCreateFlags)
	{
		if (!AllocateVolume(mpOutVolume2))
			return;
	}

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Processing image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		float* pFlagsImage = mpOutVolume2->GetImageStart(iImage);

		for (int iLine = 0; iLine < mnLines; iLine++)
		{
			int lineOffset = iLine * mnCols;
			float* pOutLine = pOutImage + lineOffset;
			float* pFlagsLine = pFlagsImage + lineOffset;

			if (((iLine % 2) == 0) || (iLine == mnLines - 1))
			{
				float* pInLine = pInImage + iLine * mnCols;
				for (int iCol = 0; iCol < mnCols; iCol++)
				{
					pOutLine[iCol] = pInLine[iCol];
					pFlagsLine[iCol] = 0;
				}
			}
			else
			{
				float* pPrevInLine = pInImage + (iLine - 1) * mnCols;
				float* pNextInLine = pInImage + (iLine + 1) * mnCols;
				for (int iCol = 0; iCol < mnCols; iCol++)
				{
					pOutLine[iCol] = (pPrevInLine[iCol] + pNextInLine[iCol]) / 2;
					pFlagsLine[iCol] = 1;
				}
			}
		}
	}

	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(msfOutName);
	WriteOutputVolume(mpOutVolume2, msfOutName2);
	CMyWindows::PrintStatus("Float output volume ready");
}
bool CProcImage::InterpolateLines(int n, bool bCreateFlags)
{
	if (!mpInVolume)
		return false;

	// Copy to create target
	if (msfName.Find("_target") < 0)
	{
		CString sfNewName(CFileName::AddTextToPivateName(msfName, "target"));
		if (!CMyWindows::MyCopyFile(msfName, sfNewName))
		{
			return false;
		}
		msfName = sfNewName;
	}

	// Compute output name
	char zBuf[128];
	if (msfName.Find("_target") > 0)
	{
		msfOutName = msfName;
		sprintf_s(zBuf, sizeof(zBuf), "_1_InterpLines%d", n);
		msfOutName.Replace("_target", zBuf);
		if (bCreateFlags)
		{
			msfOutName2 = msfName;
			sprintf_s(zBuf, sizeof(zBuf), "_2_InterpFlags%d", n);
			msfOutName2.Replace("_target", zBuf);
		}
	}
	else
	{
		CMyWindows::MessBox(msfName, "Expecting _target in file name");
		return false;
	}

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return false;

	if (!AllocateOutputVolume())
		return false;
	if (bCreateFlags)
	{
		if (!AllocateVolume(mpOutVolume2))
			return false;
	}

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Processing image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		float* pFlagsImage = mpOutVolume2->GetImageStart(iImage);

		int iPrevLine = 0;
		for (int iLine = 0; iLine < mnLines; iLine++)
		{
			int lineOffset = iLine * mnCols;
			float* pOutLine = pOutImage + lineOffset;
			float* pFlagsLine = pFlagsImage + lineOffset;

			if (((iLine % n) == 0) || (iLine == mnLines - 1))
			{
				float* pInLine = pInImage + iLine * mnCols;
				for (int iCol = 0; iCol < mnCols; iCol++)
				{
					pOutLine[iCol] = pInLine[iCol];
					pFlagsLine[iCol] = 0;
				}
				iPrevLine = iLine;
			}
			else
			{
				float* pPrevInLine = pInImage + iPrevLine * mnCols;
				float* pNextInLine = pInImage + (iPrevLine + n) * mnCols;
				float wNext = ((float)(iLine - iPrevLine)) / n;
				float wPrev = 1 - wNext;
				for (int iCol = 0; iCol < mnCols; iCol++)
				{
					pOutLine[iCol] = pPrevInLine[iCol] * wPrev + pNextInLine[iCol] * wNext;
					pFlagsLine[iCol] = 1;
				}
			}
		}
	}

	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(msfOutName);
	WriteOutputVolume(mpOutVolume2, msfOutName2);
	CMyWindows::PrintStatus("Float output volume ready");
	return true;
}
void CProcImage::Interpolate2D()
{
	if (!mpInVolume)
		return;

	// Compute output name
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	if (msfName.Find("_width") < 0)
	{
		char zBuf[128];
		sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnCols, mnLines);
		msfOutName += zBuf;
	}
	msfOutName2 = msfOutName + "_Interp2DFlags.float.dat";
	msfOutName += "_Interp2D.float.dat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!AllocateOutputVolume())
		return;
	if (!AllocateVolume(mpOutVolume2))
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Processing image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		float* pOutImage2 = mpOutVolume2->GetImageStart(iImage);

		for (int iLine = 0; iLine < mnLines; iLine++)
		{
			int lineOffset = iLine * mnCols;
			float* pOutLine = pOutImage + lineOffset;
			float* pOutLine2 = pOutImage2 + lineOffset;

			if (((iLine % 2) == 0) || (iLine == mnLines - 1))
			{
				float* pInLine = pInImage + lineOffset;
				for (int iCol = 0; iCol < mnCols; iCol++)
				{
					pOutLine[iCol] = pInLine[iCol];
					pOutLine2[iCol] = 0;
				}
				for (int iCol = 1; iCol < mnCols - 1; iCol += 2)
				{
					pOutLine[iCol] = (pInLine[iCol-1] + pInLine[iCol + 1]) / 2;
					pOutLine2[iCol] = 1;
				}
			}
			else
			{
				float* pPrevInLine = pInImage + lineOffset - mnCols;
				float* pNextInLine = pInImage + lineOffset + mnCols;
				for (int iCol = 0; iCol < mnCols; iCol++)
				{
					if (iCol % 2 == 0 || iCol == mnCols-1)
						pOutLine[iCol] = (pPrevInLine[iCol] + pNextInLine[iCol]) / 2;
					else
						pOutLine[iCol] = (pPrevInLine[iCol - 1] + pPrevInLine[iCol + 1]
							+ pNextInLine[iCol - 1] + pNextInLine[iCol + 1]) / 4;

					pOutLine2[iCol] = 1;
				}
			}
		}
	}

	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(msfOutName);
	WriteOutputVolume(mpOutVolume2, msfOutName2);
	CMyWindows::PrintStatus("Interpolated output volume ready");
}
void CProcImage::Interpolate2DInflated()
{
	if (!mpInVolume)
		return;

	int nNewLines = mnLines * 2;
	int nNewCols = mnCols * 2;
	mOutputImageSizeBytes *= sizeof(float);

	// Compute output name
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	int iWidth = msfName.Find("_width");
	if (iWidth > 0)
		msfOutName = msfOutName.Left(iWidth);

	char zBuf[128];
	sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", nNewCols, nNewLines);
	msfOutName += zBuf;

	msfOutName2 = msfOutName + "_Interp2DFlags.float.dat";
	msfOutName += "_Interp2D.float.dat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!AllocateVolume2(mpOutVolume))
		return;
	if (!AllocateVolume2(mpOutVolume2))
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Processing image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		float* pOutImage2 = mpOutVolume2->GetImageStart(iImage);

		for (int iLine = 0; iLine < nNewLines; iLine += 2)
		{
			int lineOffset = iLine * nNewCols;
			float* pOutLine = pOutImage + lineOffset;
			float* pOutLine2 = pOutImage2 + lineOffset;

			int iInLine = iLine / 2;
			float* pInLine = pInImage + iInLine * mnCols;
			for (int iCol = 0; iCol < nNewCols; iCol++)
			{
				pOutLine[iCol] = pInLine[iCol / 2];
				pOutLine2[iCol] = 0;
			}
			for (int iCol = 1; iCol < nNewCols - 1; iCol += 2)
			{
				pOutLine[iCol] = (pOutLine[iCol - 1] + pOutLine[iCol + 1]) / 2;
				pOutLine2[iCol] = 1;
			}
		}

		for (int iLine = 1; iLine < nNewLines; iLine += 2)
		{
			int lineOffset = iLine * nNewCols;
			float* pOutLine = pOutImage + lineOffset;
			float* pPrevLine = pOutImage + lineOffset - nNewCols;
			float* pNextLine = pOutImage + lineOffset + nNewCols;
			if (iLine == nNewLines - 1)
				pNextLine = pPrevLine;
			float* pOutLine2 = pOutImage2 + lineOffset;

			for (int iCol = 0; iCol < nNewCols; iCol++)
			{
				pOutLine[iCol] = (pPrevLine[iCol] + pNextLine[iCol]) / 2;
				pOutLine2[iCol] = 1;
			}
		}
	}

	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(msfOutName);
	WriteOutputVolume(mpOutVolume2, msfOutName2);
	CMyWindows::PrintStatus("Inflated output volume ready");
}

void CProcImage::Transpose()
{
	if (!mpInVolume)
		return;

	// Compute output name
	int iWidth = msfName.Find("_width");
	if (iWidth < 0)
		return;

	msfOutName = msfName.Left(iWidth);
	mnOutCols = mnLines;
	mnOutLines = mnCols;
	char zBuf[128];
	sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnOutCols, mnOutLines);
	msfOutName += zBuf;
	msfOutName += ".float.dat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!AllocateOutVolume(mpOutVolume))
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Floating image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		for (int iOutLine = 0; iOutLine < mnOutLines; iOutLine++)
		{
			float* pOutLine = pOutImage + iOutLine * mnOutCols;
			for (int iOutCol = 0; iOutCol < mnOutCols; iOutCol++)
			{
				pOutLine[iOutCol] = pInImage[iOutCol * mnCols + iOutLine];
			}
		}
	}

	CMyWindows::PrintStatus("Writing output volume...");
	WriteOutputVolume(mpOutVolume, msfOutName);
	CMyWindows::PrintStatus("Transposed output volume ready");
}

void CProcImage::LinearTransformation(float a, float b)
{
	bool bShort = mpInVolume == NULL;

	// Compute output name
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	
	{
		char zBuf[128];
		if (b == 0)
			sprintf_s(zBuf, sizeof(zBuf), "_mult%.3f", a);
		else
		{
			if (a == 1)
			{
				if (b > 0)
					sprintf_s(zBuf, sizeof(zBuf), "_add%.3f", b);
				else
					sprintf_s(zBuf, sizeof(zBuf), "_sub%.3f", -b);
			}
			else				
				sprintf_s(zBuf, sizeof(zBuf), "_mult%.3f_add%.3f", a, b);
		}
		msfOutName += zBuf;
	}
	if (bShort)
		msfOutName += ".short.dat";
	else
		msfOutName += ".float.dat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (bShort)
	{
		if (!LinearTransformationShort(a, b))
			return;
	}
	else
	{
		if (!AllocateVolume(mpOutVolume))
			return;

		float* pIn = mpInVolume->GetImageStart(0);
		float* pOut = mpOutVolume->GetImageStart(0);
		for (int i = 0; i < mnPixelsInVolume; i++)
		{
			if (i % mnPixelsInImage == 0)
				CMyWindows::PrintStatus("Processing image", i / mnPixelsInImage + 1);
			pOut[i] = pIn[i] * a + b;
		}
	}
	WriteOutputVolume();
}

bool CProcImage::LinearTransformationShort(float a, float b)
{
	if (!mpInShortVolume)
	{
		CMyWindows::MessBox("The linear transformation required float or short input volume", "Warning");
		return false;
	}

	if (!AllocateVolume(mpOutShortVolume))
		return false;

	short* pIn = mpInShortVolume->GetImageStart(0);
	short* pOut = mpOutShortVolume->GetImageStart(0);
	for (int i = 0; i < mnPixelsInVolume; i++)
	{
		if (i % mnPixelsInImage == 0)
			CMyWindows::PrintStatus("Processing image", i / mnPixelsInImage + 1);
		float value = pIn[i] * a + b;
		if (value >= 0)
			pOut[i] = (short)(value + 0.5f);
		else
			pOut[i] = (short)(value - 0.5f);
	}
	return true;
}

void CProcImage::Merge(CProcImage& other)
{
	if (!mpInVolume || !other.mpInVolume)
		return;

	// Compute output name
	int iWidth = msfName.Find("_width");
	if (iWidth < 0)
		return;

	msfOutName = msfName.Left(iWidth);
	mnOutCols = mnCols;
	mnOutLines = mnLines * 2;
	char zBuf[128];
	sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnOutCols, mnOutLines);
	msfOutName += zBuf;
	msfOutName += "_tubesMerged.float.rdat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;
	if (!other.ReadInputVolume())
		return;

	FILE* pfWrite = MyFOpenWithErrorBox(msfOutName, "wb", "Merged Output");
	if (!pfWrite)
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Merging image", iImage);
		float* pInRaster1 = mpInVolume->GetImageStart(iImage);
		size_t nWritten = fwrite(pInRaster1, sizeof(float), mnPixelsInImage, pfWrite);
		if (nWritten < mnPixelsInImage)
		{
			CMyWindows::MessBox("Failed to write output file", "File Error");
			break;
		}
		float* pInRaster2 = other.mpInVolume->GetImageStart(iImage);
		nWritten = fwrite(pInRaster2, sizeof(float), mnPixelsInImage, pfWrite);
		if (nWritten < mnPixelsInImage)
		{
			CMyWindows::MessBox("Failed to write output file", "File Error");
			break;
		}
	}
	fclose(pfWrite);
	CMyWindows::PrintStatus("Ready", msfOutName);
}

void CProcImage::LowerResolution(int nLast)
{
	for (int n = 2; n <= nLast; n++)
	{
		if (!InterpolateLines(n, true))
			break;
	}
}

void CProcImage::Subtract(CProcImage& other)
{
	// Compute output name
	CFileName fName(msfName);
	msfOutName = fName.NameWithoutTypeAndMetaType();
	if (msfName.Find("_width") < 0)
	{
		char zBuf[128];
		sprintf_s(zBuf, sizeof(zBuf), "_width%d_height%d", mnCols, mnLines);
		msfOutName += zBuf;
	}
	msfOutName += "_Psubtract.float.dat";

	CMyWindows::PrintStatus("Reading input volume...");
	if (!ReadInputVolume())
		return;

	if (!other.ReadInputVolume())
		return;

	if (!AllocateOutputVolume())
		return;

	for (int iImage = 0; iImage < mnImages; iImage++)
	{
		CMyWindows::PrintStatus("Subtracting image", iImage);
		float* pInImage = mpInVolume->GetImageStart(iImage);
		float* pOtherImage = other.mpInVolume->GetImageStart(iImage);
		float* pOutImage = mpOutVolume->GetImageStart(iImage);
		memcpy(pOutImage, pInImage, mnPixelsInImage * sizeof(float));

		for (int i = 0; i < mnPixelsInImage; i++)
		{
			if (pOutImage[i] > -1000)
				pOutImage[i] = pOutImage[i] - pOtherImage[i];
		}
	}

	WriteOutputVolume();
}