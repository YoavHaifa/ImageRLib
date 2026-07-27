#include "StdAfx.h"
#include "CtImages.h"
#include "Position.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\LogFile.h"
#include "..\yUtils\DeleteDlg.h"
#include "..\yUtils\MyRegistry.h"

#include "MetaDataBase.h"
#include "FileNamePattern.h"
#include "RiceRead.h"
#include "Rle1Read.h"

bool CCtImages::umbWarnOnMissingPosition = false;
bool CCtImages::umbAllow2DLeafing = true;
bool CCtImages::umbAskFor2DLeafing = true;
bool CCtImages::umbSpecialCardiac2D = false;

void CCtImages::Allow2DLeafing(void)
{
	umbAllow2DLeafing = true;
	umbAskFor2DLeafing = false;
}
CCtImages::CCtImages(void)
: mFirstBedPos (0.0f)
, mSecondBedPos (1.0f)
, mLastBedPos (0.0f)
, mFirstBedPosFromDicom (0.0f)
, mSecondBedPosFromDicom (0.0f)
, mLastBedPosFromDicom (0.0f)
, mbHalfBakedFromCirs(false)
, mbFirstLoaded(false)
, mbSecondLoaded(false)
, mbLastLoaded(false)
, mBedInc(0)
, mbAnyLoaded(false)
, mFOV(0)
, mMmppWidth(0)
, mMmppHeight(0)
, mbMmppFromCirs(false)
, mbIs4D(false)
, mb2DArrayOfImages(false)
, mFirstAbsBedPos(0)
, mLastAbsBedPos(0)
, mFirstTime(0)
, mLastTime(0)
, mnImagesInShot(0)
, mnShots(1)
, meCompressed(CMyDicom::COMP_NONE)
, mDicomDataGroup(0)
, mDicomDataNum(0)
, mbFailedToGetBedPosition(false)
{
}

CCtImages::~CCtImages(void)
{
	//CLogFile fLog("CCtImages__~CCtImages");
	// Clean;
	//int count = 0;
	while (!mSlicesByPos.IsEmpty())
	{
		//fprintf(fLog.mpf, "Delete Pos %d\n", ++count);
		SSlice4DLoc *pSliceLoc = mSlicesByPos.GetTail();
		while (pSliceLoc)
		{
			SSlice4DLoc *pNext = pSliceLoc->mpNextTime;
			//fprintf(fLog.mpf, "Delete %3d\n", pSliceLoc->miPos);
			//fflush(fLog.mpf);
			delete pSliceLoc;
			pSliceLoc = pNext;
		}
		mSlicesByPos.RemoveTail();
	}
}

bool CCtImages::IsCoded()
{
	return meCompressed != CMyDicom::COMP_NONE;
}

void CCtImages::OnImageLoaded(class CMyDicom * pDicom, class CPosition *pPos)
{
	if (mbFirstLoaded && mbSecondLoaded && mbLastLoaded)
		return;
	if (!pPos)
		return;

	if (!mbFirstLoaded || !mbSecondLoaded)
	{
		if (!mbFirstLoaded && pPos->miCurrent == pPos->miFirst)
			OnFirstImageLoaded(pDicom);
		else if (pPos->miCurrent == pPos->miFirst + pPos->mStep)
			OnSecondImageLoaded(pDicom);

		if (!mbAnyLoaded)
			OnAnyLoaded(pDicom);
	}

	if (!mbLastLoaded && pPos->miCurrent == pPos->miLast)
		OnLastImageLoaded(pDicom);
}
void CCtImages::OnFirstImageLoaded(CMyDicom * pDicom)
{
	if (mbFirstLoaded)
		return;
	mbFirstLoaded = true;

	mbFailedToGetBedPosition = false;
	if (pDicom->GetBedPosition(mFirstBedPos))
		mFirstBedPosFromDicom = mFirstBedPos;
	
	OnNewLoad();
}
void CCtImages::OnLastImageLoaded(CMyDicom * pDicom)
{
	if (mbLastLoaded)
		return;
	mbLastLoaded = true;

    if (pDicom->GetBedPosition (mLastBedPos))
		mLastBedPosFromDicom = mLastBedPos;
}
void CCtImages::OnSecondImageLoaded(CMyDicom * pDicom)
{
	if (mbSecondLoaded)
		return;
	mbSecondLoaded = true;

    if (pDicom->GetBedPosition (mSecondBedPos))
		mSecondBedPosFromDicom = mSecondBedPos;
	OnNewLoad();
}

void CCtImages::OnNewLoad(void)
{
	if (!mbFirstLoaded || !mbSecondLoaded)
		return;

	if (mFirstBedPosFromDicom != mSecondBedPosFromDicom)
	{
		mFirstBedPos = mFirstBedPosFromDicom;
		mSecondBedPos = mSecondBedPosFromDicom;
		mBedInc = mSecondBedPos - mFirstBedPos;
		mbHalfBakedFromCirs = false;
		return;
	}
	else if (mbHalfBakedFromCirs)
		mSecondBedPos = mFirstBedPos + mBedInc;
}
bool CCtImages::GetBedPosition(CMyDicom * pDicom, CPosition *pPos, float &bedPos)
{
	if (mbHalfBakedFromCirs)
	{
		bedPos = mFirstBedPos + pPos->GetCurrentRelative() * mBedInc;
		return true;
	}

	mbFailedToGetBedPosition = false;
	double location = 0.0f;
	if (pDicom->GetSliceLocation(location))
	{
		bedPos = (float)location;
		return true;
	}
	if (!pDicom->GetBedPosition (bedPos))
	{
		mbFailedToGetBedPosition = true;
		return false;
	}
	return true;
}
CString CCtImages::GetBedPosText(CMyDicom * pDicom, CPosition *pPos)
{
	float bedPos = 0.0f;
	if (GetBedPosition(pDicom, pPos, bedPos))
	{
		char zText[128];
		if (mbHalfBakedFromCirs)
		{
			if (mbFailedToGetBedPosition)
				sprintf_s (zText,sizeof(zText),"Bed %.2f - Not Well Defined", bedPos);
			else
				sprintf_s (zText,sizeof(zText),"bed %.2f", bedPos);
		}
		else
			sprintf_s (zText,sizeof(zText),"%.2f mm", bedPos);
		return CString(zText);
	}
	return CString();
}
void CCtImages::DisableWarnings(void)
{
	umbWarnOnMissingPosition = false;
}
void CCtImages::OnAnyLoaded(CMyDicom * pDicom)
{
	mbAnyLoaded = true;
	double dx, dy;
	if (pDicom->GetPixelSpacing(dx, dy))
	{
		mMmppWidth = (float)dx;
		mMmppHeight = (float)dy;
	}


	if (pDicom->HasTagRef(IMPLEMENTATION_CLASS_UID_GROUP, IMPLEMENTATION_CLASS_UID_NUM))
		return;
}
bool CCtImages::GetCirsMmPerPixel(class CMyDicom * pDicom, double &mmppWidth, double &mmppHeight)
{
	if (!mbAnyLoaded)
		OnAnyLoaded(pDicom);

	if (mbHalfBakedFromCirs && mbMmppFromCirs)
	{
		mmppWidth = mMmppWidth;
		mmppHeight = mMmppHeight;
		return true;
	}
	return false;
}
bool CCtImages::GetMmPerPixel(float &odx, float &ody)
{
	if (!mbAnyLoaded)
		return false;

	odx = mMmppWidth;
	ody = mMmppHeight;
	return true;
}
void CCtImages::AddLocationByPos(SSlice4DLoc *pLoc)
{
	if (mSlicesByPos.IsEmpty())
	{
		mSlicesByPos.AddHead(pLoc);
		return;
	}

	POSITION pos = mSlicesByPos.GetHeadPosition();
	while (pos)
	{
		POSITION curPos = pos;
		SSlice4DLoc *pLocInList = mSlicesByPos.GetNext(pos);
		if (pLoc->mBedPos < pLocInList->mBedPos)
		{
			mSlicesByPos.InsertBefore(curPos, pLoc);
			return;
		}
		if (pLoc->mBedPos == pLocInList->mBedPos)
		{
			mbIs4D = true;

			// New is first in list
			if (pLoc->mTimeSec < pLocInList->mTimeSec)
			{
				pLoc->SetNextInTime(pLocInList);
				mSlicesByPos.SetAt(curPos, pLoc);
				return;
			}
			
			// Inset the new Loc in the linked list for that bed position
			while (pLocInList->mpNextTime)
			{
				// If current place found
				if (pLoc->mTimeSec < pLocInList->mpNextTime->mTimeSec)
				{
					pLoc->SetNextInTime(pLocInList->mpNextTime);
					pLocInList->SetNextInTime(pLoc);
					return;
				}
				pLocInList = pLocInList->mpNextTime;
			}

			// Add at end of list
			pLocInList->SetNextInTime(pLoc);
			return;
		}
	}
	mSlicesByPos.AddTail(pLoc);
}
void CCtImages::AddLocationByTime(SSlice4DLoc *pLoc)
{
	if (mSlicesByTime.IsEmpty())
	{
		mSlicesByTime.AddHead(pLoc);
		return;
	}

	POSITION pos = mSlicesByTime.GetHeadPosition();
	while (pos)
	{
		POSITION curPos = pos;
		SSlice4DLoc *pLocInList = mSlicesByTime.GetNext(pos);
		if (pLoc->mTimeSec < pLocInList->mTimeSec)
		{
			mSlicesByTime.InsertBefore(curPos, pLoc);
			return;
		}
		if (pLoc->mTimeSec == pLocInList->mTimeSec)
		{
			// New is first in list
			if (pLoc->mBedPos < pLocInList->mBedPos)
			{
				pLoc->SetNextInPos(pLocInList);
				mSlicesByTime.SetAt(curPos, pLoc);
				return;
			}
			
			// Inset the new Loc in the linked list for that bed position
			while (pLocInList->mpNextPos)
			{
				// If current place found
				if (pLoc->mBedPos < pLocInList->mpNextPos->mBedPos)
				{
					pLoc->SetNextInPos(pLocInList->mpNextPos);
					pLocInList->SetNextInPos(pLoc);
					return;
				}
				pLocInList = pLocInList->mpNextPos;
			}

			// Add at end of list
			pLocInList->SetNextInPos(pLoc);
			return;
		}
	}
	mSlicesByTime.AddTail(pLoc);
}
void CCtImages::Check4DLocation(CMetaDataBase *pData)
{
	if (!mSlicesByPos.IsEmpty())
		return;

	CLogFile fLog("CCtImages_bed_time");

	CPosition *pPos = pData->GetPosition();
	int iCurrent = pPos->GetCurrent();
	//int n = pPos->GetNFiles();

	for (int iPos = pPos->miFirst; iPos <= pPos->miLast; iPos += pPos->mStep)
	{
		CMyDicom *pDicom = pData->GetDicomByIndex(iPos);
		float bedPos;
		float timeSec;
		pDicom->GetBedPosition(bedPos);
		timeSec = pDicom->GetRelativeAcqTimeSec();
		SSlice4DLoc *pLoc = new SSlice4DLoc(iPos, bedPos, timeSec);
		if (fLog)
			fprintf(fLog.mpf, "%4d: %8.3f  %8.3f\n", iPos, bedPos, timeSec);
		AddLocationByPos(pLoc);
		AddLocationByTime(pLoc);
	}
	if (mbIs4D)
		Print4D();
	pData->GetDicomByIndex(iCurrent);
}
bool CCtImages::Is4D(CMetaDataBase *pData)
{
	if (mSlicesByPos.IsEmpty())
		Check4DLocation(pData);
	
	return mbIs4D;
}

void CCtImages::Print4D(void)
{
	CLogFile fLog("CCtImages_4D");
	if (!fLog)
		return;

	// Print by bed position
	fprintf(fLog.mpf, "Slices by Bed Position\n");
	POSITION pos = mSlicesByPos.GetHeadPosition();
	while (pos)
	{
		SSlice4DLoc *pLoc = mSlicesByPos.GetNext(pos);
		fprintf(fLog.mpf, "%8.3f: ", pLoc->mBedPos);
		while (pLoc)
		{
			fprintf(fLog.mpf, "%3d ", pLoc->miPos);
			pLoc = pLoc->mpNextTime;
		}
		fprintf(fLog.mpf, "\n");
	}

	// Print by bed position
	fprintf(fLog.mpf, "Slices by Time\n");
	pos = mSlicesByTime.GetHeadPosition();
	while (pos)
	{
		SSlice4DLoc *pLoc = mSlicesByTime.GetNext(pos);
		fprintf(fLog.mpf, "%8.3f: ", pLoc->mTimeSec);
		while (pLoc)
		{
			fprintf(fLog.mpf, "%3d ", pLoc->miPos);
			pLoc = pLoc->mpNextPos;
		}
		fprintf(fLog.mpf, "\n");
	}
}
void CCtImages::CheckBedPosition(CMetaDataBase *pData, CFileNamePattern &namePattern)
{
	CPosition *pPosition = pData->GetPosition();
	if (!pPosition)
		return;

	pPosition->mbJustChecking = true;
	int iSaveCurrent = pPosition->miCurrent;
	if (iSaveCurrent == 0)
	{
		static int nDeb = 0;
		nDeb++;
	}

    if (!SetCurrentPositionOnly (pPosition->miFirst))
	{
		pPosition->mbJustChecking = false;
		return;
	}

	if (pPosition->GetNFiles() > 1)
	{
		int iSecond = pPosition->miFirst + pPosition->mStep;
		SetCurrentPositionOnly (iSecond);

		if (pPosition->GetNFiles() > 2)
		{
			SetCurrentPositionOnly (pPosition->miLast);
		}
	}
    SetCurrentPositionOnly (iSaveCurrent);
	pPosition->mbJustChecking = false;

	if (umbAllow2DLeafing)
		mb2DArrayOfImages = Is2DArray(pData, namePattern);
}
bool CCtImages::CheckForPerfusion4D(CMetaDataBase *pData)
{
	if (!mbFirstLoaded || !mbSecondLoaded || !mbLastLoaded)
		return false;
	
	CPosition *pPos = pData->GetPosition();
	float expectedLas = mFirstBedPos + (pPos->GetNFiles() - 1) * mBedInc;
	float absBedInd = abs(mBedInc);
	if (expectedLas - absBedInd < mLastBedPos && mLastBedPos < expectedLas + absBedInd)
	{
		CPosition *pSecondPos = pData->GetPosition(1);
		if (pSecondPos)
		{
			mnImagesInShot = pPos->GetNFiles();
			mnShots = pSecondPos->GetNFiles();
			return true;
		}
		return false;
	}

	if (!Is4D(pData))
		return false;

	mnImagesInShot = 0;
	SSlice4DLoc *pLoc = mSlicesByTime.GetHead();
	while (pLoc)
	{
		if (mnImagesInShot == 0)
			mFirstAbsBedPos = pLoc->mBedPos;
		mLastAbsBedPos = pLoc->mBedPos;
		mnImagesInShot++;
		pLoc = pLoc->mpNextPos;
	}
	int nTimes = 0;
	pLoc = mSlicesByPos.GetHead();
	while (pLoc)
	{
		if (!nTimes++)
			mFirstTime = pLoc->mTimeSec;
		mLastTime = pLoc->mTimeSec;
		pLoc = pLoc->mpNextTime;
	}
	if (mnImagesInShot < 2)
		return false;

	mnShots = nTimes;
	return true;
}
bool CCtImages::Is2DArray(CMetaDataBase *pData, CFileNamePattern &namePattern)
{
	CMyDicom *pDicom = pData->GetDicom();
	if (!pDicom)
		return false;
	CString sScanType = pDicom->GetTextField(SCAN_OPTIONS_GROUP, SCAN_OPTIONS_NUM);
	if (sScanType.IsEmpty())
		return false;
	if (sScanType.Left(5) != "AXIAL")
		return false;

	float tableInc = 0.0f;
	if (!pDicom->GetFloatTextField(TABLE_INCREMENT_GROUP, TABLE_INCREMENT_NUM, 
						tableInc))
		return false;

	mnImagesInShot = 0;
	
		if (CheckForPerfusion4D(pData))
			return SetNImagesInShot(pData, namePattern);

	return false;
}
bool CCtImages::SetNImagesInShot(CMetaDataBase *pData, CFileNamePattern &namePattern)
{
	if (mnImagesInShot < 2)
		return false;

	CPosition *pPosition = pData->GetPosition();
	int nFiles = pPosition->GetNFiles();

	int nImages = nFiles;
	int nShots = 0;
	if (mnImagesInShot > 0)
		nShots = nImages / mnImagesInShot;
	if (nShots < 2)
		return false;

	if (umbAskFor2DLeafing)
		if (!AskFor2DLeafing(pData, nShots))
			return false;

	namePattern.SplitPosition(pData, mnImagesInShot);
	return true;
}
bool CCtImages::AskFor2DLeafing(CMetaDataBase *pData, int nShots)
{
	char zBuf[1024];
	CString sBuf;
	int nImages = pData->GetPosition()->GetNFiles();
	sprintf_s(zBuf,sizeof(zBuf),"%d images in %d shots (all %d)\r\n", mnImagesInShot, nShots, nImages);
	sBuf += zBuf;
	sprintf_s(zBuf,sizeof(zBuf),"Bed Position %.2f - %.2f\r\n", mFirstAbsBedPos, mLastAbsBedPos);
	sBuf += zBuf;
	sprintf_s(zBuf,sizeof(zBuf),"Time %.1f - %.1f ms\r\n", mFirstTime, mLastTime);
	sBuf += zBuf;
	CMyWindows::MessBox(sBuf, "Images are 2D Array");

	CDeleteDlg dlg(NULL, NULL);
	dlg.SetAlternativeText("Allow 2D Leafing?");
	if (dlg.DoModal() == IDOK)
		return true;
	return false;
}
float CCtImages::GetTimeDeltaSeconds(void)
{
	int nTimeDeltas = mnShots - 1;
	if (nTimeDeltas < 1)
		return 0;

	return (mLastTime - mFirstTime) / nTimeDeltas;
}
bool CCtImages::CtDecodeDicom(class CMyDicom * pDicom, 
                               unsigned short *pDest, unsigned long destLength,
							   int nCols, int nLines,
							   const char *zfName, 
							   FILE *pfLog)
{
    const unsigned char *pSource = pDicom->GetTagData(mDicomDataGroup, mDicomDataNum);
    unsigned long sourceLength = pDicom->GetTagDataLen(mDicomDataGroup, mDicomDataNum);
	return CtDecode(pSource, sourceLength,pDest,destLength,nCols, nLines,zfName,pDicom,pfLog);
}
bool CCtImages::CtDecode(const unsigned char *pSource, unsigned long sourceLength, 
                               unsigned short *pDest, unsigned long destLength,
							   int nCols, int nLines,
							   const char *zfName,
							   CMyDicom * pDicom,
							   FILE *pfLog)
{
	int plainSize = nLines * nCols;
	if (pDicom)
	{
		int nDeclaredRgbLines = 0;
		pDicom->GetIntValue(IMAGE_ROWS_GROUP, IMAGE_ROWS_NUM, nDeclaredRgbLines);
		plainSize = nDeclaredRgbLines * nCols;
	}

    bool bOK = false;
    if (meCompressed == CMyDicom::COMP_RLE1)
    {
        CRle1Read Rle1 (zfName, pfLog);
        bOK = Rle1.Decode (pSource, sourceLength, pDest, destLength);
    }         
    else if (meCompressed == CMyDicom::COMP_RICE)
    {
        memset (pDest, 0, destLength);
        CRiceRead decoder (pSource, sourceLength);
        decoder.RiceDecodePict (pDest, nCols, nLines);
        bOK = true;
    }
    return bOK;
}
void CCtImages::SetDicomForCtImages(CMyDicom *pDicom)
{
	bool bUseCompressedField = false;
    meCompressed = pDicom->IsCompressed(&bUseCompressedField);
    if ((meCompressed != CMyDicom::COMP_NONE) && bUseCompressedField)
    {
        mDicomDataGroup = TAMAR_COMPRESSED_PIXEL_DATA_GROUP;
        mDicomDataNum = TAMAR_COMPRESSED_PIXEL_DATA_NUM;
    }
	else if (pDicom->IsPflh())
    {
        mDicomDataGroup = PFLH_PIXEL_DATA_GROUP;
        mDicomDataNum = PFLH_PIXEL_DATA_NUM;
    }
    else
    {
        mDicomDataGroup = PIXEL_DATA_GROUP;
        mDicomDataNum = PIXEL_DATA_NUM;
    }
}
void CCtImages::CtImageDebugPrint(FILE *pf)
{
	if (!pf)
		return;
	fprintf(pf,"<CtImageDebugPrint>\n");
	fprintf(pf,"Bed Pos %.2f - %.2f - ... - %.2f\n", mFirstBedPos, mSecondBedPos, mLastBedPos);
	fprintf(pf,"Time %.2f - %.2f\n", mFirstTime, mLastTime);
}
void CCtImages::ReadRegistry(CMyRegistry &myReg)
{
	myReg.Get("bAllow2DLeafing", umbAllow2DLeafing);
	myReg.Get("bWarnOnMissingPos", umbWarnOnMissingPosition);
}
