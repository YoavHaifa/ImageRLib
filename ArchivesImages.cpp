#include "StdAfx.h"
#include "ArchivesImages.h"

#include "..\yUtils\\XMLParse.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\MyWIndows.h"
#include "..\yUtils\MyProgress.h"
#include "..\yUtils\MyDicomWriter.h"

#include "CompareResults.h"
#include "CompareManager.h"

#include "Smoother.h"
#include "BitVolume.h"
#include "Position.h"
#pragma warning( disable : 4355 )

bool CArchivesImages::umbForceComputeOfNewLowResData = false;
FILE *CArchivesImages::umpfCompareLog = NULL;
int CArchivesImages::umDebug = 0;

CArchivesImages::CArchivesImages(CXMLParseNode *pNode)
: CMetaDataBase("ArchivesImages")
, mpfLog(NULL)
, mpSharedVolume(NULL)
, miFirstLoaded(1)
, miSecondLoaded(2)
, miLastLoaded(1)
, mSopInstanceSaveDelta(0)
, mSopSeriesSaveDelta(0)
, mbConvertOrderInMemory(false)
, msSaveDir(_T(""))
, mbEnableReportOnFailedSelection(true)
, miSaveCurrent(0)
{
	mpCtImages = this;
	SetCtImage(true);

    SetDataType(DATA_TYPE_SHORT);
    if (!GetXmlData(pNode))
	{
		char zBuf[128];
		sprintf_s (zBuf, 128, "Archives Data failed to start from XML, Node %s", (const char*)pNode->msName);
		CMyWindows::MessBox(zBuf, "Data Initialization Error");
	}
	CFileNamePattern::SavePattern(&mNamePattern);
	CheckBedPosition(this, mNamePattern);

    SetCurrent(mCurrentImage, mNamePattern.GetCurrentAtPosition(0));
	OnConstruct();
}
CArchivesImages::CArchivesImages(const char *zName)
: CMetaDataBase("ArchivesImages")
, mNamePattern(zName,(CMetaDataBase *)this)
, mpfLog(NULL)
, mpSharedVolume(NULL)
, miFirstLoaded(1)
, miSecondLoaded(2)
, miLastLoaded(1)
, mSopInstanceSaveDelta(0)
, mSopSeriesSaveDelta(0)
, mbConvertOrderInMemory(false)
, mbEnableReportOnFailedSelection(true)
, miSaveCurrent(0)
{
	OnConstruct();
	mpCtImages = this;
	SetCtImage(true);

    SetDataType(DATA_TYPE_SHORT);
	if (mpfLog)
		fprintf(mpfLog,"Call <CheckBedPosition>\n");
	CheckBedPosition(this, mNamePattern);
    SetCurrent(mCurrentImage, GetCurrentPosition());
	CFileNamePattern::SavePattern(&mNamePattern);
	if (mpfLog)
		fprintf(mpfLog,"<CArchivesImages::CArchivesImages(zName)> END\n\n");
}
CArchivesImages::~CArchivesImages(void)
{
    if (mpSharedVolume)
        delete mpSharedVolume;
	CFileNamePattern::ReleasePattern(&mNamePattern);
}
void CArchivesImages::OnConstruct(void)
{
	if (umDebug)
	{
		static int count = 0;
		mpfLog = CMyWindows::FOpenLogFile("CArchivesImages", count++);
		if (mpfLog)
		{
			fprintf(mpfLog,"<OnConstruct> %s\n", (const char*)msName);
			mNamePattern.Print(mpfLog);
			fprintf(mpfLog,"\n");
		}
		else
			CMyWindows::MessBox("<CArchivesImages::OnConstruct> failed to open log file ","Warning");
	}
}
bool CArchivesImages::UpdateXmlData(class CXMLParseNode *pNode)
{
	CXMLParseNode *pPosNode = pNode->GetDFS("position");
	if (pPosNode)
	{
		CPosition *pPos = mNamePattern.GetPosition(0);
		int iCurrent = pPos->miCurrent;
		if (pPosNode->GetValue("current",iCurrent))
		{
			pPos->SetCurrent(iCurrent);
			SetCurrent(mCurrentImage, iCurrent);
		}
		return true;
	}
	return false;
}
bool CArchivesImages::GetXmlData(CXMLParseNode *pNode)
{
	CString sName;
	CXMLParseNode *pNameNode = pNode->GetDFS("files_file");
	if (pNameNode)
	{
		if (!pNameNode->GetValue(sName))
			return false;
	}
	else
	{
		pNameNode = pNode->GetDFS("name");
		if (!pNameNode)
			return false;
		if (!pNameNode->GetValue(sName))
			return false;
	}
	mNamePattern.CreatePattern(sName);
	
    CString sCompression;
    pNode->GetValue("compression", sCompression);
	CPosition *pPos = mNamePattern.GetPosition(0);
    SetCurrent(mCurrentImage, pPos ? pPos->miCurrent : 1);
	return true;
}
bool CArchivesImages::SetDicom(SImageRef &image, const char *zName)
{
    if ((image.msName == zName) && (image.mpDicom != NULL))
		return true;

    if (!CFileName::Exist(zName))
	{
		if (mpfLog && (umDebug & 0x20))
			fprintf(mpfLog,"<CArchivesImages::SetDicom> file not exist: %s\n", zName);
        return false;
	}
    if (!CMyDicom::IsDicom(zName))
	{
		if (mpfLog && (umDebug & 0x20))
			fprintf(mpfLog,"<CArchivesImages::SetDicom> file not DICOM: %s\n", zName);
        return false;
	}

    image.GetNewDicom(zName);
    //if (mpfLog)
    //    fprintf (mpfLog, "<CArchivesImages::SetCurrentDicom> %d %s\n", iCurrent, zBuf);

	SetDicomForCtImages(image.mpDicom);
	if (meCompressed == CMyDicom::COMP_RGB1)
		image.mbIsRgb = true;
	else
		image.mbIsRgb = false;

	/*
	bool bUseCompressedField = false;
    meCompressed = image.mpDicom->IsCompressed(&bUseCompressedField);
	if ()
    if ((meCompressed != CMyDicom::COMP_NONE) && bUseCompressedField)
    {
        mDicomDataGroup = TAMAR_COMPRESSED_PIXEL_DATA_GROUP;
        mDicomDataNum = TAMAR_COMPRESSED_PIXEL_DATA_NUM;
    }
	else if (image.mpDicom->IsPflh())
    {
        mDicomDataGroup = PFLH_PIXEL_DATA_GROUP;
        mDicomDataNum = PFLH_PIXEL_DATA_NUM;
    }
    else
    {
        mDicomDataGroup = PIXEL_DATA_GROUP;
        mDicomDataNum = PIXEL_DATA_NUM;
    } */
    return true;
}
void CArchivesImages::UpdateFirstBedPositions(int iCurrent)
{
    if (mpSharedVolume && (iCurrent == miFirstLoaded || iCurrent == miSecondLoaded))
    {
        CMyImage::SSharedMemHeader *pHeader = mpSharedVolume->GetHeader();
        if (pHeader)
        {
            float bedPos;
            if (mCurrentImage.mpDicom->GetBedPosition (bedPos))
            {
                if (iCurrent == miFirstLoaded)
                {
                    pHeader->mFirstBedPos = bedPos;
                    pHeader->mSecondBedPos = bedPos; // In case there is only 1
                }
                else
                    pHeader->mSecondBedPos = bedPos;
            }
        }
        else
        {
            static int nErrors = 0;
            if (!nErrors++)
                CMyWindows::MessBox("Volume Header missing", mCurrentImage.msName);
        }
    }
}
void CArchivesImages::VerifyImageExist (SImageRef &image)
{
    if (image.mpImage)
        return;

    CPoint size;
    size.x = 512;
    size.y = 512;
    image.mpDicom->GetImageShapeNominal(size);

	if (image.mbIsRgb)
	{
	    image.mpRgbImage = new CTImage<S_RGB> ("archivesImage");
		image.mpImage = image.mpRgbImage;
		
	}
	else
	{
	    image.mpShortImage = new CTImage<short> ("archivesImage");
		image.mpImage = image.mpShortImage;
	}
	image.mpImage->SetSize (size.y, size.x);

	float mmPerPixWidth, mmPerPixHight;
	if (GetMmPerPixel(mmPerPixWidth, mmPerPixHight))
		image.mpImage->SetMmPerPixel(mmPerPixWidth, mmPerPixHight);
	else
	{
		double dx, dy;
		if (image.mpDicom->GetPixelSpacing(dx, dy))
			image.mpImage->SetMmPerPixel((float)dx, (float)dy);
	}

    mnLinesInPage = size.y;
    mnCols = size.x;
}
bool CArchivesImages::OnNewCurrent(SImageRef &image)
{
    CString sName(mNamePattern.GetName());
	if (sName.IsEmpty())
	{
		if (mpfLog && (umDebug & 0x10))
			fprintf(mpfLog,"<CArchivesImages::OnNewCurrent> EMPTY NAME\n\n");
		CMyWindows::MessBox("<CArchivesImages::OnNewCurrent> Failed to compute file name","SW Error");
		return false;
	}
	if (mpfLog && (umDebug & 0x10))
		fprintf(mpfLog,"<CArchivesImages::OnNewCurrent> %s\n", (const char*)sName);
    if (!SetDicom(image, sName))
	{
		if (mpfLog && (umDebug & 0x10))
			fprintf(mpfLog,"<CArchivesImages::OnNewCurrent> SetDicom failed!\n\n");
        return false;
	}

	OnImageLoaded(image.mpDicom, GetPosition());

    VerifyImageExist(image);

	//if (IsCoded())
	{
		if (!Decode(image))
		{
			if (mpfLog)
				fprintf(mpfLog,"<CArchivesImages::OnNewCurrent> Decode failed!\n\n");
			return false;
		}
	}

    return true;
}
bool CArchivesImages::TrySetCurrent(SImageRef &image, int iCurrent)
{
	int iWantedRelative = ComputeRelativePosition(iCurrent);
    if (image.mpImage && iWantedRelative == image.miCurrentRelative)
        return true;

	CPosition *pPos = mNamePattern.GetPosition(0);
	if (pPos)
		if (!pPos->TrySetCurrent(iCurrent))
			return false;

	// Decode() (called from OnNewCurrent) reads miCurrentRelative to pick the shared-buffer
	// slot to write into, so it must already reflect the new position before decoding - not
	// the previous one, or every image would decode into the slot before its own.
	image.miCurrentRelative = iWantedRelative;
	if (!OnNewCurrent(image))
		return false;

    return true;
}
bool CArchivesImages::TrySetCurrentRelative(SImageRef &image, int iRelativePosition)
{
    if (image.mpImage && iRelativePosition == image.miCurrentRelative)
        return true;

	if (!SetRelativePosition(iRelativePosition))
		return false;

	// See TrySetCurrent - miCurrentRelative must be set before decoding, not after.
	image.miCurrentRelative = iRelativePosition;
	if (!OnNewCurrent(image))
		return false;

    return true;
}
bool CArchivesImages::SetCurrent(int iCurrent)
{
	return SetCurrent(mCurrentImage,iCurrent);
}
bool CArchivesImages::SetCurrentPositionOnly(int iCurrent)
{
	return SetCurrent(mCurrentImage,iCurrent);
}
bool CArchivesImages::SetCurrent(SImageRef &image, int iCurrent)
{
	if (!TrySetCurrent(image, iCurrent))
    {
		static int unFail = 0;
		if (!unFail++)
		{
			char zBuf[1024];
			sprintf_s (zBuf, 1024, 
				"<CArchivesImages::SetCurrent> Failed to set DICOM\nPattern %s\nIndex %d",
				(const char*)mNamePattern.GetPattern(), iCurrent);
	        CMyWindows::MessBox(zBuf, mNamePattern.GetName());
		}
        return false;
    }
    return true;
}
bool CArchivesImages::DebugSetCurrent(SImageRef &image, int iCurrent, FILE *pf)
{
	fprintf(pf,"<DebugCArchivesImages::SetCurrent> iCurrent %d\n", iCurrent);
	if (!TrySetCurrent(image, iCurrent))
    {
		fprintf(pf,"TrySetCurrent returned false\n");
		static int unFail = 0;
		if (!unFail++)
		{
			char zBuf[1024];
			sprintf_s (zBuf, 1024, 
				"<CArchivesImages::SetCurrent> Failed to set DICOM\nPattern %s\nIndex %d",
				(const char*)mNamePattern.GetPattern(), iCurrent);
	        CMyWindows::MessBox(zBuf, mNamePattern.GetName());
		}
        return false;
    }
    return true;
}
bool CArchivesImages::SetCurrentRelative(SImageRef &image, int iRelativePosition)
{
	if (!TrySetCurrentRelative(image, iRelativePosition))
    {
		static int unFail = 0;
		if (!unFail++)
		{
			char zBuf[1024];
			sprintf_s (zBuf, 1024, 
				"<CArchivesImages::SetCurrent> Failed to set DICOM\nPattern %s\nIndex %d",
				(const char*)mNamePattern.GetPattern(), iRelativePosition);
	        CMyWindows::MessBox(zBuf, mNamePattern.GetName());
		}
        return false;
    }
    return true;
}
bool CArchivesImages::SetCurrentRelativeDirAndImage(SImageRef &image, int iRelativeDir, int iRelativeImage)
{
	int iImage = iRelativeImage + 1;
	int iDir = mNamePattern.Relative2AbsoluteDir(iRelativeDir);
	return SetCurrent(image, iDir, iImage);
}
bool CArchivesImages::SetCurrent(SImageRef &image, int iCurrentDir, int iCurrent)
{
	if (iCurrent < 0)
		iCurrent = GetCurrentPosition();

	int iWanted = ComputeRelativePosition(iCurrent, iCurrentDir);
    if (image.mpImage && iWanted == image.miCurrentRelative)
        return true;

	SetCurrentPosition(iCurrentDir, 1);
	if (mbEnableReportOnFailedSelection)
		return SetCurrent(image, iCurrent);
	return TrySetCurrent(image, iCurrent);
}
bool CArchivesImages::Decode(SImageRef &image)
{
    const unsigned char *pSource = image.mpDicom->GetTagData(mDicomDataGroup, mDicomDataNum);
    unsigned long sourceLength = image.mpDicom->GetTagDataLen(mDicomDataGroup, mDicomDataNum);
                               
    // GetImageLoadStart (like the shared volume's own GetImageStart) works in absolute image
    // indices, the same numbering as miFirstLoaded/miLastLoaded - not the 0-based relative index
    // ComputeRelativePosition produces. GetCurrentPosition() already reflects the image being
    // decoded right now (TrySetCurrent/TrySetCurrentRelative update the position before calling in).
    short *pDest = GetImageLoadStart(image, GetCurrentPosition());
    if (!pDest)
    {
		if (image.mbIsRgb)
			pDest = (short *)image.mpRgbImage->GetDataStart();
		if (!pDest)
		{
	        CMyWindows::MessBox("<CArchivesImages::Decode> GetImageLoadStart failed", "Error");
		    return false;
		}
    }
    unsigned long destLength = image.mpImage->GetByteSize();
    if (destLength < 1)
    {
        static int nErrors = 0;
        if (!nErrors++)
            CMyWindows::MessBox("Dest Len is 0", mCurrentImage.msName);
        return false;
    }
	if (mpfLog)
		fprintf (mpfLog, "<Decode> pDest  0x%p  %s\n", pDest, (const char*)mCurrentImage.msName);

	bool bOK = CtDecode(pSource, sourceLength, (unsigned short*)pDest, destLength,
							GetNCols(), GetNLines(),
							mCurrentImage.msName, 
							image.mpDicom,
							mpfLog);

	if (!bOK)
	{
        bOK = image.mpDicom->GetTagData(mDicomDataGroup, mDicomDataNum, 
                    pDest, destLength, true/*bLast*/);
	}
    return bOK;
}

void CArchivesImages::SaveState(CXMLDump & xmlDump)
{
    CXMLDumpScope graph("ArchivesImages",xmlDump);
    mNamePattern.SaveState(xmlDump);
    xmlDump.Write("name", mCurrentImage.msName);
    xmlDump.Write("i_current_relative", mCurrentImage.miCurrentRelative);
    xmlDump.Write("i_aux_relative", mAuxImage.miCurrentRelative);
}

int CArchivesImages::GetNLines(void)
{
    if (mCurrentImage.mpImage)
        return mCurrentImage.mpImage->GetNLines();
    return 0;
}
int CArchivesImages::GetNFiles(void)
{
    return mNamePattern.GetNFiles();
}
int CArchivesImages::GetNDirs(void)
{
    return mNamePattern.GetNDirs();
}
int CArchivesImages::GetNCols(void)
{
    if (mCurrentImage.mpImage)
        return mCurrentImage.mpImage->GetNCols();
    return 0;
}
int CArchivesImages::GetNPixelsPerImage(void)
{
    if (mCurrentImage.mpImage)
        return mCurrentImage.mpImage->GetNPixels();
    return 0;
}
void CArchivesImages::SetLogFile(FILE * pfLog)
{
    mpfLog = pfLog;
}
float CArchivesImages::GetSliceIncMm(void)
{
	float inc = mSecondBedPos - mFirstBedPos;
	if (inc > 0.01f || inc < -0.01f)
		return inc;

	return 1.0f;
}

void CArchivesImages::LoadRange(int first, int last)
{
	CPosition *pPos = GetPosition();
	int step = pPos ? pPos->mStep : 1;
	if (step < 1)
		step = 1;
    miFirstLoaded = first;
	miSecondLoaded = first + step;
    miLastLoaded = last;

    // Initialize Bed Position

    if (!mpSharedVolume)
	{
        mpSharedVolume = new CTSharedImage<short> ("ArchivesVolume");
		mpSharedVolume->SetMmPerPixel(mMmppWidth, mMmppHeight);
	}

	// SetVolumeSize below needs an already-decoded image's dimensions. Nothing guarantees
	// mCurrentImage already holds one (e.g. computing the rotation center only reads DICOM text
	// tags, never decoding pixel data) - load "first" now if needed, rather than assume the loop
	// below will always have done it already.
	if (!mCurrentImage.mpImage)
		TrySetCurrent(mCurrentImage, first);
	if (!mCurrentImage.mpImage)
		return;

    mpSharedVolume->SetVolumeSize (mCurrentImage.mpImage->mnLines, mCurrentImage.mpImage->mnCols,
        first, last, step);
    mpSharedVolume->SetPattern(mNamePattern.GetPattern());
    mpSharedVolume->Zero();

    mCurrentImage.miCurrentRelative = -1; //  Force re-load of first! (to new shared buffer)
    for (int iImage = first; iImage <= last; iImage += step)
    {
		// Stop at the first image that fails to decode, rather than continuing to churn through
		// the rest of the series once we already know the case can't be trusted.
        if (!SetCurrent(mCurrentImage, iImage))
			return;
		if (mpfLog)
			fprintf (mpfLog, "<LoadRange> %d Avg %f\n", iImage, mCurrentImage.mpImage->Average());
        if (iImage == first || iImage == miSecondLoaded)
            UpdateFirstBedPositions(iImage);
    }
}
void CArchivesImages::LoadFullRange(void)
{
	LoadRange(mNamePattern.GetPosition(0)->miFirst, mNamePattern.GetPosition(0)->miLast);
}
short * CArchivesImages::TryGetImageDataStart(int iImage)
{
    if (mpSharedVolume)
    {
        short *pStart = mpSharedVolume->GetImageStart(iImage);
        if (pStart)
            return pStart;
    }

    if (TrySetCurrent(mCurrentImage, iImage))
        return mCurrentImage.GetData();

    return NULL;
}
short * CArchivesImages::GetCurrentImageDataStart(void)
{
    if (SetCurrent(mCurrentImage, GetCurrentPosition()))
        return mCurrentImage.GetData();

    return NULL;
}
short * CArchivesImages::DebugGetCurrentImageDataStart(FILE *pf)
{
	fprintf(pf,"\n<CArchivesImages::DebugGetCurrentImageDataStart>\n");
    if (DebugSetCurrent(mCurrentImage, DebugGetCurrentPosition(pf), pf))
	{
		fprintf(pf,"mCurrentImage.GetData() return %p\n\n", mCurrentImage.GetData());
        return mCurrentImage.GetData();
	}

	fprintf(pf,"<CArchivesImages::DebugGetCurrentImageDataStart> return NULL\n\n");
    return NULL;
}
void * CArchivesImages::GetCurrentImageDataStartUnTyped(void)
{
    if (SetCurrent(mCurrentImage, GetCurrentPosition()))
        return mCurrentImage.GetDataUnTyped();

    return NULL;
}
short * CArchivesImages::GetImageDataStart(int iImage)
{
    if (mpSharedVolume)
    {
        short *pStart = mpSharedVolume->GetImageStart(iImage);
        if (pStart)
            return pStart;
    }

    if (SetCurrent(mCurrentImage, iImage))
        return mCurrentImage.GetData();

    return NULL;
}
short * CArchivesImages::GetImageDataStart(int iPos2, int iPos1)
{
    if (SetCurrent(mCurrentImage, iPos2, iPos1))
        return mCurrentImage.GetData();

    return NULL;
}
short * CArchivesImages::GetAuxImageDataStart(int dirIndex, int iImage)
{
    if (SetCurrent(mAuxImage, dirIndex, iImage))
        return mAuxImage.GetData();
    return NULL;
}
short * CArchivesImages::GetAuxImageDataStartRelative(int iRelativePosition)
{
	SaveCurrentPosition();
	bool bOK = SetCurrentRelative(mAuxImage, iRelativePosition);
	RestoreSavedPosition();
    if (bOK)
        return mAuxImage.GetData();
    return NULL;
}
CString CArchivesImages::GetAuxImageName(void)
{
	return mAuxImage.msName;
}
short * CArchivesImages::GetImageLoadStart(SImageRef &image, int iImageRealtive)
{
	if (mpSharedVolume && (iImageRealtive >= miFirstLoaded) && (iImageRealtive <= miLastLoaded))
    {
		short *pStart = NULL;
		if (mbConvertOrderInMemory)
			pStart = mpSharedVolume->GetImageStart(miLastLoaded - (iImageRealtive - miFirstLoaded));
		else
			pStart = mpSharedVolume->GetImageStart(iImageRealtive);
        if (pStart)
            return pStart;
    }

    if (image.mpImage)
        return image.GetData();

    return NULL;
}
bool CArchivesImages::SetTissueSize(CTSharedImage<bool> &tissue)
{
    if (!mpSharedVolume)
	{
		tissue.SetVolumeSize(GetNLines(), GetNCols(), GetPosition()->miFirst, GetPosition()->miLast, GetStep());
        return true;
	}

    CMyImage::SSharedMemHeader *pHeader = mpSharedVolume->GetHeader();

    tissue.SetVolumeSize(GetNLines(), GetNCols(), miFirstLoaded, miLastLoaded, GetStep());
    tissue.SetBedPos(pHeader->mFirstBedPos, pHeader->mSecondBedPos);
    return true;
}
bool CArchivesImages::SetBitVolumeSize(CBitVolume &bitVolume)
{
	bitVolume.SetVolumeSize(GetNLines(), GetNCols(), GetPosition()->miFirst, GetPosition()->miLast, GetStep());
    bitVolume.SetBedPos(mFirstBedPos, mSecondBedPos);
	float mmPerPixel = MmPerPixel();
	bitVolume.SetMmPerPixel(mmPerPixel, mmPerPixel);
	CPosition *pPos = GetPosition();
	if (pPos->miInitial == pPos->miLast)
		bitVolume.SetReverseOrder(true);
    return true;
}
CTVolume<short> * CArchivesImages::AllocateAuxVolume(const char * zName)
{
    if (!mpSharedVolume)
        return NULL;

    //CMyImage::SSharedMemHeader *pHeader = mpSharedVolume->GetHeader();

    CTVolume<short> *pAux = new CTVolume<short> (zName);

    pAux->SetVolumeSize(GetNLines(), GetNCols(), miFirstLoaded, miLastLoaded, GetStep());
    return pAux;
}
bool CArchivesImages::SmoothRange(CTVolume<short> & smoothedVolume, CSmoother & smoother)
{
    for (int iImage = miFirstLoaded; iImage <= miLastLoaded; iImage++)
    {
        const short *pSrc = GetImageDataStart(iImage);
        short *pSmoothed = smoothedVolume.GetImageStart(iImage);
        smoother.Smooth(pSmoothed, pSrc);
    }
    return true;
}
CString CArchivesImages::CaseName(void)
{
    CFileName fName(mCurrentImage.msName);
    CString sPath(fName.Path());
    CFileName fdName(sPath.Left(sPath.GetLength() - 1));

    CString sLastDir (fdName.Private());
    sPath = fdName.Path();
    CFileName fddName(sPath.Left(sPath.GetLength() - 1));

    CString sPatDir (fddName.Private());
    return sPatDir + "_" + sLastDir;
}
float CArchivesImages::MmPerPixel(void)
{
	CMyDicom *pDicom = GetDicom();
	if (pDicom)
	{
		OnImageLoaded(pDicom, GetPosition());
		return mMmppWidth;
	}
	return 0;
}
bool CArchivesImages::SetSaveDirName(const char *zNewName)
{
	msSaveDir.Empty();
	if (zNewName == NULL)
		return false;

	CString sFullName(zNewName);
	if (!CMyWindows::IsFullPath(zNewName))
	{
		CFileName fName(mCurrentImage.mpDicom->Name());
		sFullName = fName.Path();
		sFullName += zNewName;
		char zBuf[128];
		sprintf_s(zBuf, 128, "_%02d", mSopSeriesSaveDelta);
		sFullName += zBuf;
		if (!CMyWindows::VerifyDirectory(sFullName))
			return false;

		msSaveDir = sFullName;
	}
	else if (CMyWindows::VerifyDirectory(sFullName))
	{
		msSaveDir = sFullName;
	}
	return true;
}
bool CArchivesImages::SaveDicomWithNewRaster(int iImage, short * pNewRaster, 
											 const char * zNewName, 
											 const char *zSeriesDescription, 
											 int SeriesOffset,
											 bool bCombined,
											 CString *posFileName)
{
	mNamePattern.SetCurrent(iImage);
    CString sName(mNamePattern.GetName());
    if (!SetDicom(mCurrentImage, sName))
        return false;

	return SaveCurrentDicomWithNewRaster(pNewRaster, zNewName, zSeriesDescription, 
										SeriesOffset, bCombined, posFileName);
}
CString CArchivesImages::ComputeOutputName(const char * zNewName, int SeriesOffset)
{
	int sereisDelta = mSopSeriesSaveDelta + SeriesOffset;

	CString sFullName(zNewName);
	if (!CMyWindows::IsFullPath (zNewName))
	//if (zNewName[1] != ':')
	{
		CFileName fName(mCurrentImage.mpDicom->Name());
		sFullName = fName.Path();
		sFullName += zNewName;
		char zBuf[128];
		sprintf_s(zBuf, 128, "_%02d", sereisDelta);
		sFullName += zBuf;
		if (!CMyWindows::VerifyDirectory(sFullName))
			return CString("");

		msSaveDir = sFullName;
		sFullName += "\\";
		sFullName += fName.Private();
	}
	else if (CMyWindows::IsDirectory(sFullName))
	{
		CFileName fName(mCurrentImage.mpDicom->Name());
		msSaveDir = sFullName;
		sFullName += "\\";
		sFullName += fName.Private();
	}
	return sFullName;
}
bool CArchivesImages::SaveCurrentDicomWithNewRaster(short * pNewRaster, 
											 const char * zNewName, 
											 const char *zSeriesDescription, 
											 int SeriesOffset,
											 bool bCombined,
											 CString *posFileName)
{
	int sereisDelta = mSopSeriesSaveDelta + SeriesOffset;
	CString sFullName = ComputeOutputName(zNewName, SeriesOffset);

	CMyDicomWriter dicomWriter(mCurrentImage.mpDicom, sFullName, "<CArchivesImages::SaveDicomWithNewRaster>");
	if (bCombined)
	{
		CMyDicomWriter::SetSeriesDescription(zSeriesDescription);
		return dicomWriter.SaveCombinedWithNewRaster(pNewRaster, 
			mSopInstanceSaveDelta, sereisDelta);
	}
	if (posFileName)
		*posFileName = sFullName;

	mCurrentImage.mpDicom->IncrementSopTextField(SOP_INSTANCE_UID_GROUP, SOP_INSTANCE_UID_NUM, mSopInstanceSaveDelta);
	mCurrentImage.mpDicom->IncrementSopTextField(SERIES_INSTANCE_UID_GROUP, SERIES_INSTANCE_UID_NUM, 
		sereisDelta);

	if (zSeriesDescription)
		mCurrentImage.mpDicom->SetSeriesDescription(zSeriesDescription);
	return dicomWriter.SaveWithNewRaster(pNewRaster);
}
bool CArchivesImages::SaveCurrentDicomWithNewRasterAndNewLen(short * pNewRaster, unsigned int newLen,
	const char * zNewName, const char *zSeriesDescription, int SeriesOffset,
											CString *posFileName)
{
	int sereisDelta = mSopSeriesSaveDelta + SeriesOffset;
	CString sFullName = ComputeOutputName(zNewName, SeriesOffset);
	if (posFileName)
		*posFileName = sFullName;

	CMyDicomWriter dicomWriter(mCurrentImage.mpDicom, sFullName, "<CArchivesImages::SaveDicomWithNewRaster>");

	mCurrentImage.mpDicom->IncrementSopTextField(SOP_INSTANCE_UID_GROUP, SOP_INSTANCE_UID_NUM, mSopInstanceSaveDelta);
	mCurrentImage.mpDicom->IncrementSopTextField(SERIES_INSTANCE_UID_GROUP, SERIES_INSTANCE_UID_NUM, 
		sereisDelta);

	if (zSeriesDescription)
		mCurrentImage.mpDicom->SetSeriesDescription(zSeriesDescription);
	return dicomWriter.SaveWithNewRasterInsteadOfCompressed(pNewRaster, newLen);
}

bool CArchivesImages::IsImagesMatrix(void)
{
    return mNamePattern.GetNPositions() > 1;
}
const char *CArchivesImages::Name(void)
{
    return mCurrentImage.msName;
}
bool CArchivesImages::UpdatePageData(void)
{
	return SetCurrent(mCurrentImage,GetPosition()->miCurrent);
}
bool CArchivesImages::SetCurrentDir(int iDir)
{
    //CString sName(mNamePattern.GetName(iDir, mCurrentImage.miCurrent, mpPosition));
    //if (!CFileName::Exist(sName))
    //    return false;
    if (SetCurrent(mCurrentImage, iDir, -1))
    {
        mNamePattern.SetDir(iDir);
        return true;
    }
    return false;
}
int CArchivesImages::GetLastDir(void)
{
	return mNamePattern.GetLastAt(1);
}
int CArchivesImages::GetDirStep(void)
{
	return mNamePattern.GetStepAt(1);
}
//int CArchivesImages::GetCurrentDir(void)
//{
//    return mCurrentImage.miCurrentDir;
//}
//int CArchivesImages::GetCurrentImage(void)
//{
//    return mCurrentImage.miCurrent;
//}
//int CArchivesImages::GetCurrentImageRelative(void)
//{
//	CPosition *pPosition = mNamePattern.GetPosition(0);
//	return mCurrentImage.miCurrent - pPosition->miFirst;
//}
CString CArchivesImages::GetName(void)
{
    return mNamePattern.GetName();
}
CString CArchivesImages::GetName(int iImage)
{
	mNamePattern.SetCurrent(iImage);
    return mNamePattern.GetName();
}
CString CArchivesImages::GetName(int iDir, int iImage)
{
	mNamePattern.SetCurrent(iImage);
	mNamePattern.SetDir(iDir);
    return mNamePattern.GetName();
}
CMyDicom * CArchivesImages::GetDicomByIndex(int iImage)
{
	if (!SetCurrent(iImage))
		return NULL;
	return GetDicom();
}
bool CArchivesImages::GetPageDataByIndex(CMyImage * pResultImage, int iImage, CString *psName)
{
    SImageRef mTmpImage;
    if (!SetCurrent(mTmpImage, iImage))
        return false;

	if (psName)
		*psName = mNamePattern.GetName();

    short *pRaster = mTmpImage.GetData();
    if (!pRaster)
        return false;

    CTImage<short> *pResult = (CTImage<short> *)pResultImage;
    pResult->CopyFrom(pRaster);
    return true;
}
bool CArchivesImages::GetPageDataByDirAndIndex(CTImage<short> *pResult, int iDir, int iImage)
{
    SImageRef mTmpImage;
    if (!SetCurrent(mTmpImage, iDir, iImage))
        return false;

    short *pRaster = mTmpImage.GetData();
    if (!pRaster)
        return false;

    pResult->CopyFrom(pRaster);
    return true;
}
bool CArchivesImages::GetPageDataByRelativeDirAndIndex(CTImage<short> *pResult, int iDir, int iImage)
{
    SImageRef mTmpImage;
    if (!SetCurrentRelativeDirAndImage(mTmpImage, iDir, iImage))
        return false;

    short *pRaster = mTmpImage.GetData();
    if (!pRaster)
        return false;

    pResult->CopyFrom(pRaster);
    return true;
}
CString CArchivesImages::GetPatternName(void)
{
	return mNamePattern.GetPattern();
}
CTSharedImage<short> * CArchivesImages::CreateSharedImage(const char *zName)
{
	if (!mCurrentImage.mpImage)
		return NULL;

	CTSharedImage<short> *pSharedImage = 
		new CTSharedImage<short>(zName, GetNLines(), GetNCols());
	pSharedImage->SetDefaultWindowName();

	pSharedImage->SetMmPerPixel(mMmppWidth, mMmppHeight);

	return pSharedImage;
}
CTSharedImage<short> * CArchivesImages::CreateSharedSignedImage(const char *zName)
{
	if (!mCurrentImage.mpImage)
		return NULL;

	CTSharedImage<short> *pSharedImage = 
		new CTSharedImage<short>(zName, GetNLines(), GetNCols());
	pSharedImage->SetDefaultWindowName();

	pSharedImage->SetMmPerPixel(mMmppWidth, mMmppHeight);

	return pSharedImage;
}
CTSharedImage<bool> * CArchivesImages::CreateSharedMask(const char *zName)
{
	if (!mCurrentImage.mpImage)
		return NULL;

	CTSharedImage<bool> *pSharedImage = 
		new CTSharedImage<bool>(zName, GetNLines(), GetNCols());

	return pSharedImage;
}
void CArchivesImages::StartNewSaveSeries(void)
{
	mSopInstanceSaveDelta++;
	mSopSeriesSaveDelta += 2;
}
void CArchivesImages::InitializeImage(CMyImage & image)
{
	image.SetSize(GetNLines(), GetNCols());
	InitializeMmPerPixel(image);
}
void CArchivesImages::InitializeMmPerPixel(CMyImage & image)
{
	image.SetMmPerPixel(mMmppWidth, mMmppHeight);
}
void CArchivesImages::DumpLoadedRange(void)
{
	mpSharedVolume->Dump();
}
bool CArchivesImages::SaveLowResolutionData(int matrix)
{
	// Loop on all directories
	bool bOK = true;
	int n = 0;
	bool bNew;
	CPosition *pDirPos = mNamePattern.GetPosition(1);
	if (pDirPos)
	{
		CMyProgress *pMyProgress = NULL; 
		for (int iDir = pDirPos->miFirst; bOK && (iDir <= pDirPos->miLast); iDir += pDirPos->mStep)
		{
			if (pMyProgress)
				pMyProgress->SetPos(iDir);
			bOK &= SaveLowResolutionVolume(iDir, matrix, bNew);
			if (bNew)
				pMyProgress = new CMyProgress((short)pDirPos->miFirst, (short)pDirPos->miLast);
			if (bOK)
				n++;
		}
		if (pMyProgress)
			delete pMyProgress;
	}
	else
	{
		bOK = SaveLowResolutionVolume(-1, matrix, bNew);
		if (bOK)
			n++;
	}
	char zBuf[128];
	sprintf_s (zBuf, 128, "%d volumes saved in matrix %d", n, matrix);
	CMyWindows::PrintStatus(zBuf);
	return bOK;
}
CString CArchivesImages::GetLowResFileName(int iDir, int matrix)
{
	CPosition *pPos = mNamePattern.GetPosition(0);
	if (!pPos)
		return CString("");

	CPosition *pDirPos = mNamePattern.GetPosition(1);

	int iSaveDir = -1;
	if ((iDir >= 0) && pDirPos)
	{
		iSaveDir = pDirPos->miCurrent;
		mNamePattern.SetDir(iDir);
	}

	int iFirst = pPos->miFirst;
	SetCurrent(mCurrentImage, iFirst);
	CFileName fName(mNamePattern.GetName());
	CString sPath(fName.Path());
	sPath += "LowRes";
	CMyWindows::VerifyDirectory(sPath);

	char zBuf[256];
	sprintf_s(zBuf, "%d", matrix);
	CString sfName(sPath + "\\LowResIm_matrix");
	sfName += zBuf;
	sfName += ".short.img";

	if (iSaveDir >= 0)
		mNamePattern.SetDir(iSaveDir);
	return sfName;
}
void CArchivesImages::ForceComputeOfNewLowResData(bool flag)
{
	umbForceComputeOfNewLowResData = flag;
}
bool CArchivesImages::SaveLowResolutionVolume(int iDir, int matrix, bool &obNew)
{
	obNew = false;
	CString sfName(GetLowResFileName(iDir, matrix));
	if (sfName.IsEmpty())
		return false;

	if (!umbForceComputeOfNewLowResData && CFileName::Exist(sfName))
		return true;

	mNamePattern.SetDir(iDir);
	FILE *pf = MyFOpen(sfName, "wb");
	if (!pf)
	{
		CMyWindows::MessBox(sfName, "Failed to open");
		return false;
	}
	CMyWindows::PrintStatus(sfName);

	CPosition *pPos = mNamePattern.GetPosition(0);
	for (int iFile = pPos->miFirst; iFile <= pPos->miLast; iFile += pPos->mStep)
	{
		if (TrySetCurrent(mCurrentImage, iFile))
			mCurrentImage.mpShortImage->DumpLowRes(pf, matrix, matrix);
		else
			break;
	}

	fclose (pf);
	obNew = true;
	return true;
}
int CArchivesImages::GetStep(void)
{
	CPosition *pPos = mNamePattern.GetPosition(0);
	if (pPos)
		return pPos->mStep;
	return 1;
}
void CArchivesImages::SetCurrentInMiddle(void)
{
	CPosition *pPos = mNamePattern.GetPosition(0);
	if (pPos)
	{
		int iMiddle = pPos->GetMiddle();
		SetCurrent(mCurrentImage, iMiddle);
	}
}
CString CArchivesImages::GetFirstDir(void)
{
	CPosition *pDirPos = mNamePattern.GetPosition(1);
	int iSave = -1;
	if (pDirPos)
	{
		iSave = pDirPos->miCurrent;
		pDirPos->First();
	}
	CFileName fName(Name());
	if (pDirPos)
		pDirPos->SetCurrent(iSave);
	return fName.Path();
}
void * CArchivesImages::GetPageData(void)
{
    if (!mCurrentImage.mpImage)
        return NULL;
    return mCurrentImage.GetData();
}
bool CArchivesImages::StartSeriesSave(bool bNewRaster, 
									  const char *zSeriesDescription, 
									  const char *zImageText,
									  const char *zSaveDir)
{
	CMyDicom *pDicom = GetDicom();
	if (!pDicom)
	{
		CMyWindows::MessBox("<CArchivesImages::StartSeriesSave> Failed to find Dicom", "SW Error");
		return false;
	}

	SetSaveDirName(zSaveDir); // It is OK if the parameter is NULL here
	CMyDicomWriter::PrepareSeriesTags(pDicom, bNewRaster, zSeriesDescription, zImageText);
	return true;
}
bool CArchivesImages::SaveDicomInSeries(int iImage, const char * zNewFileName, short *pNewRaster)
{
	if (!SetCurrent(iImage))
		return false;

	CString sNewFileName(zNewFileName);
	if (!zNewFileName)
	{
		if (msSaveDir.IsEmpty())
		{
			CMyWindows::MessBox("<SaveDicomInSeries> saved file name is not defined!","SW Error");
			return false;
		}
		CFileName fName(mCurrentImage.mpDicom->Name());
		sNewFileName = msSaveDir;
		sNewFileName += "\\";
		sNewFileName += fName.Private();
	}

	CMyDicomWriter writer(GetDicom(), sNewFileName, "SaveSeries");
	return writer.EditDisordered(pNewRaster);
}
bool CArchivesImages::SetImageMmPerPixel(CMyImage * pImage)
{
    float dx = 0.0, dy = 0.0;
    if (GetMmPerPixel(dx, dy) && dx > 0.01f && dy > 0.01f)
	{
        pImage->SetMmPerPixel(dx, dy);
		return true;
	}
	return false;
}
CString CArchivesImages::GetPath(void)
{
    CFileName name (mNamePattern.GetName());
    return name.Path();
}
CString CArchivesImages::GetLastName(void)
{
	return mNamePattern.GetLastName();
}
CArchivesImages *CArchivesImages::InitFromDir(const char *zDir, const char *zExt)
{
	CString sfName = CMyWindows::GetFirstFileNameInDir(zDir, zExt);
	if (sfName.IsEmpty())
		return NULL;
	return new CArchivesImages(sfName);
}
bool CArchivesImages::Compare(CArchivesImages &other)
{
	if (umpfCompareLog)
	{
		fprintf(umpfCompareLog,"<Compare> with %s\n", other.Name());
		fflush(umpfCompareLog);
	}
	CCompareResults results;
	CCompareManager::umbOnlyDiffScorer = true;
	CCompareManager comp(*this, other);
	comp.SetCompareResults(&results);
	comp.SetUseRange(false);

	comp.CompareSets();
	CString sStatus (results.GetFinalStatus("Same", 0));
	if (umpfCompareLog)
	{
		fprintf(umpfCompareLog,"<Compare> Result %s\n\n", (const char*)sStatus);
		fflush(umpfCompareLog);
	}
	CMyWindows::MessBox(sStatus,"Compare Results");
	return results.AreSame();
}
bool CArchivesImages::CompareWithRef(void)
{
	if (umpfCompareLog)
	{
		fprintf(umpfCompareLog,"<CompareWithRef> Name %s\n", Name());
		fflush(umpfCompareLog);
	}

	CString sRef = CFileName::ReplaceTopDirectoryName(Name(), "ref");
	if (!CFileName::Exist(sRef))
		return false;

	CArchivesImages refImages(sRef);
	return Compare(refImages);
}
bool CArchivesImages::CompareWithRef(const char *zDir, const char *zExt)
{
	if (umpfCompareLog)
	{
		fprintf(umpfCompareLog,"<CompareWithRef> zDir %s, ext <%s>\n", zDir, zExt);
		fflush(umpfCompareLog);
	}

	CArchivesImages *pImages = InitFromDir(zDir,zExt);
	if (!pImages)
		return false;

	if (umpfCompareLog)
	{
		fprintf(umpfCompareLog,"<CompareWithRef> file %s\n", pImages->Name());
		fprintf(umpfCompareLog,"<CompareWithRef> n images %d\n", pImages->GetNFiles());
		fflush(umpfCompareLog);
	}
	bool bSame = pImages->CompareWithRef();
	delete pImages;
	fprintf(umpfCompareLog,"<CompareWithRef> END: %s\n\n", bSame ? "SAME" : "DIFF");
	return bSame;
}
void CArchivesImages::SetDebug(int debug)
{
	umDebug = debug;
}
void CArchivesImages::SetCompareLog(FILE *pf) 
{
	umpfCompareLog = pf;
}
void CArchivesImages::DebugPrint(FILE *pf, const char *zText)
{
	if (!pf)
		return;

	fprintf(pf,"<CArchivesImages::DebugPrint> %s\n", zText);
	fprintf(pf,"msName %s\n", (const char*)msName);
	mNamePattern.Print(pf);
	CtImageDebugPrint(pf);
	if ((umDebug & 0x200) != 0) // Print all bed position
	{
		if (!StartLoop())
			return;
		float prevBedPos = 0;
		float prevDelta = 0;
		int i = 0;
		do
		{
			float bedPos = 0;
			mCurrentImage.mpDicom->GetBedPosition(bedPos);
			if (i == 0)
				fprintf(pf,"%3d: %8.3f\n", i+1, bedPos);
			else
			{
				float delta = bedPos - prevBedPos;
				fprintf(pf,"%3d: %8.3f  -  %+5.3f", i+1, bedPos, delta);
				if (i > 1 && delta != prevDelta)
					fprintf(pf,"  *** Diff Delta");
				fprintf(pf,"\n");
				prevDelta = delta;
			}

			prevBedPos = bedPos;
			i++;
		} while(LoopNext());
	}

	fprintf(pf,"<CArchivesImages::DebugPrint> %s END\n", zText);
	fprintf(pf,"===========================================\n\n");
	fflush(pf);
}
bool CArchivesImages::StartLoop(void)
{
	CPosition *pPos = GetPosition();
	miSaveCurrent = pPos->miCurrent;
	pPos->SetFirst();
	SetCurrent(mCurrentImage, pPos->miCurrent);
	return true;
}
bool CArchivesImages::LoopNext(void)
{
	CPosition *pPos = GetPosition();
	if (pPos->TryNext())
	{
		SetCurrent(mCurrentImage, pPos->miCurrent);
		return true;
	}
	pPos->SetCurrent(miSaveCurrent);
	SetCurrent(mCurrentImage, miSaveCurrent);
	return false;
}
