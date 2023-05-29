#include "StdAfx.h"
#include ".\metadatabase.h"
#include "TImage.h"
#include "Position.h"
#include "..\yUtils\MyDicom.h"
#include "..\yUtils\MyDicomWriter.h"
#include "..\yUtils\XMLDump.h"

#pragma warning( disable : 4355 )

CString CMetaDataBase::umsDefaultWindowName(_T("WindowParams"));
bool CMetaDataBase::umbCtIsGlobal = false;
bool CMetaDataBase::umbAllCt = false;
bool CMetaDataBase::umbAllNotCt = false;

CMetaDataBase::CMetaDataBase(const char *zName)
: CDependant(zName)
, mMultiPosition(this)
, mDataType (DATA_TYPE_UNDEF)
, mDataUnitSize(0)
, mnLinesInPage(0)
, mnCols(0)
, mnLastColsToIgnore(0)
, mPageHeaderLength(0)
, mbCtImage(false)
, mbBiasSet(false)
, mMmPerPixelWidth(1.0f)
, mMmPerPixelHeight(1.0f)
, mVerticalZoomFactor(1.0f)
, mMmPerPixelPage(1.0f)
, mbPageUpdated(false)
, mpTypesPosition(NULL)
, mb2dArrayWithMultiWindow(false)
, mRescaleIntercept(0)
, mRescaleSlope(1)
, mpCtImages(NULL)
{
}
CMetaDataBase::~CMetaDataBase(void)
{
}
void CMetaDataBase::SetCtImage(bool flag, bool bForce)
{
	if (bForce)
		mbCtImage = flag;
	else if (umbAllCt)
		mbCtImage = true;
	else if (umbAllNotCt)
		mbCtImage = false;
	else
		mbCtImage = flag;
}
bool CMetaDataBase::IsCtImage(void)
{
	if (IsDiff())
		return false;

	if (umbCtIsGlobal)
	{
		if (umbAllCt)
			return true;
		if (umbAllNotCt)
			return false;
	}
	return mbCtImage;
}
void CMetaDataBase::ToggleCTGlobal()
{
	if (!umbCtIsGlobal)
	{
		umbCtIsGlobal = true;
		if (umbAllCt)
		{
			umbAllCt = false;
			umbAllNotCt = true;
		}
		else
		{
			umbAllCt = true;
			umbAllNotCt = false;
		}
	}
	else
	{
		if (umbAllCt)
		{
			umbAllCt = false;
			umbAllNotCt = true;
		}
		else if (umbAllNotCt)
		{
			umbCtIsGlobal = false;
			umbAllNotCt = false;
		}
		else
		{
			umbAllCt = true;
			umbAllNotCt = false;
		}
	}
}
void CMetaDataBase::GetRescale(float &oIntercept, float &oSlope)
{
	oIntercept = mRescaleIntercept;
	oSlope = mRescaleSlope;
}
bool CMetaDataBase::IsRescaleDefined(void)
{
	if (mRescaleIntercept != 0)
		return true;
	if (mRescaleSlope != 1)
		return true;
	return false;
}
void CMetaDataBase::SetDataType(EMyImageDataType eDataType)
{
	mDataType = eDataType;
	switch (mDataType)
	{
    case DATA_TYPE_UNDEF:
		mDataUnitSize = 1;
		break;
    case DATA_TYPE_SHORT:
		mDataUnitSize = sizeof(short);
		break;
    case DATA_TYPE_USHORT:
		mDataUnitSize = sizeof(unsigned short);
		break;
    case DATA_TYPE_INT:
		mDataUnitSize = sizeof(int);
		break;
    case DATA_TYPE_UINT:
		mDataUnitSize = sizeof(unsigned int);
		break;
    case DATA_TYPE_FLOAT:
		mDataUnitSize = sizeof(float);
		break;
    case DATA_TYPE_RGB:
		mDataUnitSize = sizeof(S_RGB);
		break;
    case DATA_TYPE_BOOL:
		mDataUnitSize = sizeof(bool);
		break;
    case DATA_TYPE_CHAR:
		mDataUnitSize = sizeof(char);
		break;
    case DATA_TYPE_COLORREF:
		mDataUnitSize = sizeof(COLORREF);
		break;
    case DATA_TYPE_DOUBLE:
		mDataUnitSize = sizeof(double);
		break;
	default:
		{
			static int nErr = 0;
			if (nErr++ < 1)
				CMyWindows::MessBox("<CMetaDataBase::SetDataType> unknown type","SW Error");
			break;
		}
	}
}
CString CMetaDataBase::GetWindowName(void)
{
	return umsDefaultWindowName;
}
CMyImage * CMetaDataBase::CreatePage(const char * zName)
{
	switch (mDataType) 
	{
    case DATA_TYPE_SHORT:	
        return new CTImage<short>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_USHORT:
        return new CTImage<unsigned short>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_INT:
        return new CTImage<int>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_UINT:
        return new CTImage<unsigned int>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_FLOAT:
        return new CTImage<float>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_DOUBLE:
        return new CTImage<double>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_RGB:
        return new CTImage<S_RGB>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_BOOL:
        return new CTImage<bool>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_CHAR:
        return new CTImage<char>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_COLORREF:
        return new CTImage<COLORREF>(zName, mnLinesInPage, mnCols);
        break;
    default:
        return NULL;
        break;
    }
}
CTImage<float> * CMetaDataBase::CreateFloatPage(const char * zName)
{
	return new CTImage<float>(zName, mnLinesInPage, mnCols);
}
CMyImage * CMetaDataBase::CreateValuesPage(const char * zName, EMyImageDataType eDataType)
{
	if (eDataType == DATA_TYPE_UNDEF)
		eDataType = mDataType;
	switch (eDataType) 
	{
    case DATA_TYPE_SHORT:	
        return new CTValuesImage<short>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_USHORT:
        return new CTValuesImage<unsigned short>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_INT:
        return new CTValuesImage<int>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_UINT:
        return new CTValuesImage<unsigned int>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_FLOAT:
        return new CTValuesImage<float>(zName, mnLinesInPage, mnCols);
        break;
    case DATA_TYPE_DOUBLE:
        return new CTValuesImage<double>(zName, mnLinesInPage, mnCols);
        break;
    default:
        return NULL;
        break;
    }
}
bool CMetaDataBase::GetPageDataByIndex(CMyImage * pResultImage, int , CString *)
{
    if (pResultImage)
        pResultImage->mbUpdateFailed = true;
    return false;
}
CMyDicom * CMetaDataBase::GetDicomByIndex(int /*iImage*/)
{
    return NULL;
}
float CMetaDataBase::GetBias()
{
	if (mbBiasSet)
		return mRescaleIntercept;

	CMyDicom *pDicom = GetDicom();
	if (pDicom)
		return pDicom->GetDicomCtBias();

	if (mbCtImage)
		return CMyDicom::GetDefaultCtBias();

	return 0;
}
void CMetaDataBase::SetBias(float bias)
{
	mRescaleIntercept = bias;
	mbBiasSet = true;
}
float CMetaDataBase::GetWidthMM(void)
{
    return mMmPerPixelWidth * mnCols;
}
float CMetaDataBase::GetHeightMM(void)
{
    return mMmPerPixelHeight * mnLinesInPage;
}
CString CMetaDataBase::GetPath() 
{
    CFileName name (msName);
    return name.Path();
}
int CMetaDataBase::LoopNext(int maxLevels)
{
	return mMultiPosition.LoopNext(maxLevels);
}
//void CMetaDataBase::DumpAllDicom(bool bUncompressDicom, const char *zUserName, CString *psoFirst)
void CMetaDataBase::DumpAllDicom(const char *zUserName, CString *psoFirst)
{
	char zBuf[512];
	int nSaved = 0;
	bool bKeepFileNames = true;
	CFileName fName(zUserName);
	bool bNewDir = false;
	if (!fName.HasFullPath())
	{
		CFileName fOrigName(ImageName());
		CString sPath = fOrigName.Path();
		sPath += zUserName;
		CMyWindows::VerifyDirectory(sPath);
		fName.ChangePath(sPath);
		bNewDir = true;
	}

	CString sNewPath(fName.Path());
	if (sNewPath == GetPath())
		bKeepFileNames = false;
	else if (!bNewDir)
	{
		CString sNewPrivate(fName.Private());
		CFileName sCurName(Name());
		if (sNewPrivate != sCurName.Private())
			bKeepFileNames = false;
	}
	if (!bKeepFileNames && !fName.HasExtension())
		fName.ChangeType("Dicom");

	CString saveName;
	for (int i = StartLoopI(); i >= 0; i = LoopNext())
	{
		mbPageUpdated = false;
		if (!UpdatePageData())
			break;
		CMyDicom *pDicom = GetDicom();
		if (!pDicom)
			break;
		//bool bDoUncompress = bUncompressDicom;
		//if (bDoUncompress)
		//	bDoUncompress = (pDicom->IsCompressed() != CMyDicom::COMP_NONE);

		if (bKeepFileNames)
		{
			CFileName sCurName(ImageName());
			saveName = sNewPath + sCurName.Private();
		}
		else
			saveName = fName.GetIndexedName(i);

		CMyDicomWriter dicomWriter(pDicom,saveName,"");
		dicomWriter.SaveWithNewRaster((short *)GetPageData());

		if (!nSaved++)
		{
			if (psoFirst)
				*psoFirst = saveName;
		}
		sprintf_s(zBuf, "Saved %3d", nSaved);
		CMyWindows::PrintStatus(zBuf);
	}
	sprintf_s(zBuf, "%d images saved to files.\nLast <%s>", nSaved, (const char*)saveName);
	CMyWindows::MessBoxThread(zBuf, "Dump Finished", 500);
}
CString CMetaDataBase::GetFileNameOfPage(int /*iPage*/)
{
	return CString(_T(""));
}
void CMetaDataBase::AddPosition(CPosition * pPosition, int iAt)
{
	mMultiPosition.Add(pPosition, iAt);
}
void CMetaDataBase::SetPosition(CPosition * pPosition, int i)
{
	mMultiPosition.SetAt(i, pPosition);
}
void CMetaDataBase::SetTypesPosition(CPosition * pPosition)
{
	mpTypesPosition = pPosition;
	mb2dArrayWithMultiWindow = (mpTypesPosition != NULL);
}
CPosition * CMetaDataBase::GetPosition(void)
{
	return mMultiPosition.GetPosition();
}
int CMetaDataBase::GetCurrentPosition(void)
{
	CPosition *pPos = mMultiPosition.GetPosition();
	if (pPos)
		return pPos->miCurrent;
	return - 1;
}
int CMetaDataBase::DebugGetCurrentPosition(FILE *pf)
{
	fprintf(pf,"<DebugGetCurrentPosition>\n");
	CPosition *pPos = mMultiPosition.GetPosition();
	if (pPos)
	{
		pPos->Print(pf);
		fprintf(pf,"return %d\n\n", pPos->miCurrent);
		return pPos->miCurrent;
	}
	else
		fprintf(pf,"mMultiPosition.GetPosition() returned NULL, return -1\n\n");
	return - 1;
}
int CMetaDataBase::GetCurrentPositionDim(int iDim)
{
	CPosition *pPos = mMultiPosition.GetPosition(iDim);
	if (pPos)
		return pPos->miCurrent;
	return - 1;
}
CPosition * CMetaDataBase::GetPosition(int i)
{
	return mMultiPosition.GetPosition(i);
}
int CMetaDataBase::GetRelativePosition(void)
{
	return mMultiPosition.GetRelativePosition();
}
int CMetaDataBase::ComputeRelativePosition(int iPos0, int iPos1, int iPos2, int iPos3)
{
	return mMultiPosition.ComputeRelativePosition(iPos0, iPos1, iPos2, iPos3);
}
CString CMetaDataBase::GetFileNameText(void)
{
	int iRelative = GetRelativePosition();
    char zBuf[128];
    sprintf_s (zBuf, 128, ".im%03d", iRelative);
    return CString(zBuf);
}
void CMetaDataBase::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope graph("MetaDataBase",xmlDump);
	CNamedObject::SaveState(xmlDump);
    if (mDumpCount)
        return;

	xmlDump.Write("n_cols",mnCols);
	xmlDump.Write("n_lines_in_page",mnLinesInPage);

	if (mbCtImage)
		if (mnLastColsToIgnore > 0)
			xmlDump.Write("last_cols_to_ignore",mnLastColsToIgnore);

	if (mRescaleIntercept != 0)
		xmlDump.Write("rescale_intercept",mRescaleIntercept);
	if (mRescaleSlope != 1)
		xmlDump.Write("rescale_slope",mRescaleSlope);
	if (mPageHeaderLength > 0)
		xmlDump.Write("page_header_len",mPageHeaderLength);

	if (mbCtImage)
		xmlDump.Write("b_ct_image",mbCtImage);

	mMultiPosition.SaveState(xmlDump);
}
int CMetaDataBase::GetNDataUnits(void)
{
	return mMultiPosition.GetNDataUnits();
}
void CMetaDataBase::SetLeafRange(int iFirst, int iLast, int iPosition)
{
	CPosition *pPos = GetPosition(iPosition);
	if (pPos)
		pPos->SetLeafRange(iFirst, iLast);
}

void CMetaDataBase::PropagateLeaf(CMetaDataBase * pOther, int iDim)
{
	mMultiPosition.PropagateLeaf(pOther->mMultiPosition, iDim);
}
void CMetaDataBase::PropagateMultiPos(CMetaDataBase * pOther)
{
	mMultiPosition.PropagateMultiPos(pOther->mMultiPosition);
}
void CMetaDataBase::AdjustPosition(CMetaDataBase * pOther)
{
	mMultiPosition.AdjustPosition(pOther->mMultiPosition);
}
void CMetaDataBase::SetPositionLike(CMetaDataBase * pOther)
{
	mMultiPosition.SetLike(pOther->mMultiPosition);
}
void CMetaDataBase::AddFirstPosition(CPosition *pPosition)
{
	mMultiPosition.AddFirst(pPosition);
}

CString CMetaDataBase::GetLastName(void)
{
	return Name();
}

bool CMetaDataBase::SetRelativePosition(int iRelative)
{
	return mMultiPosition.SetRelativePosition(iRelative);
}
bool CMetaDataBase::SetCurrentPosition(int iCurrent, int iPos)
{
	return mMultiPosition.SetCurrentPosition(iCurrent, iPos);
}
void CMetaDataBase::SaveCurrentPosition(void)
{
	mMultiPosition.SaveCurrentPosition();
}
void CMetaDataBase::RestoreSavedPosition(void)
{
	mMultiPosition.RestoreSavedPosition();
}
int CMetaDataBase::GetNDimensions(void)
{
	return mMultiPosition.GetNDimensions();
}
float CMetaDataBase::Rescale(float value)
{
	if (IsCtImage())
		return value * mRescaleSlope + mRescaleIntercept;
	return value;
}
float CMetaDataBase::Unscale(float value)
{
	if (IsCtImage())
		return (value - mRescaleIntercept) / mRescaleSlope;
	return value;
}
float CMetaDataBase::RescaleWidth(float width)
{
	if (IsCtImage())
		return width * mRescaleSlope;
	return width;
}
float CMetaDataBase::UnscaleWidth(float width)
{
	if (IsCtImage())
		return width / mRescaleSlope;
	return width;
}
bool CMetaDataBase::PrepareForDataPrint(void)
{
	return true;
}
bool CMetaDataBase::Verify(const char* zAt)
{
	return mMultiPosition.Verify(zAt);
}