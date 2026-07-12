#include "StdAfx.h"
#include "FileNamePattern.h"
#include "Position.h"
#include "MetaDataBase.h"
#include "..\yUtils\FileName.h"
#include "..\yUtils\\XMLParse.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\MyRegistry.h"

CList<class CFileNamePattern*,class CFileNamePattern*> CFileNamePattern::umPatterns;
DWORD CFileNamePattern::umMaxFields = 1;
DWORD CFileNamePattern::umMaxStep = 9;
DWORD CFileNamePattern::umDebug = 0;
FILE *CFileNamePattern::umpfLog = NULL;
int CFileNamePattern::countConst = 0;
DWORD CFileNamePattern::umImagesInMatrixLine = 0;
int CFileNamePattern::umSpecialPosition = 0;
bool CFileNamePattern::umbAllowDirectoryInPattern = false;
bool CFileNamePattern::umbLookForDoubleLeaf = true;
int CFileNamePattern::umHorizontalLeafStep = 10;
bool CFileNamePattern::umbSingleFileMode = false;
bool CFileNamePattern::umbGetNameRevertOnNonExisting = false;

CFileNamePattern::CFileNamePattern(void)
: CNamedObject("FileNamePattern") 
, msPrefix(_T(""))
, msOriginalName(_T(""))
, mpCurrentField(NULL)
, mpPositionIfNoField(NULL)
, mFieldIndexSubtract(0)
, mbMultiLeafInSameField(false)
, mbLastGetNameBounced(false)
{
	ReadRegistry();
	if (umpfLog)
	{
		fprintf (umpfLog, "<CFileNamePattern()> %d CONSTRUCT %p name %s\n\n", 
			++countConst, this, (const char*)msName);
		fflush(umpfLog);
	}
}
CFileNamePattern::CFileNamePattern(const char *zfName, CMetaDataBase *pData)
: CNamedObject("FileNamePattern") 
, msOriginalName(zfName)
, msPrefix(_T(""))
, mpCurrentField(NULL)
, mpPositionIfNoField(NULL)
, mFieldIndexSubtract(0)
, mbMultiLeafInSameField(false)
, mbLastGetNameBounced(false)
{
	ReadRegistry();
	if (umpfLog)
	{
		fprintf (umpfLog, "<CFileNamePattern(name)> %d CONSTRUCT %p name %s:\n %s\n\n", 
			++countConst, this, (const char*)msName, zfName);
		fflush(umpfLog);
	}
	if (!umbSingleFileMode)
	    CreatePattern(zfName);
	if (mFields.IsEmpty())
	{
		mpPositionIfNoField = new CPosition("MultFileNoFieldPos");
		mpPositionIfNoField->SetLeafRange(1, 1);
		mpPositionIfNoField->miInitial = 1;
		mpPositionIfNoField->mbStayInLimits = true;
	}
	else
	{
		if (umbLookForDoubleLeaf)
			LookForDoubleLeaf(pData);
	}
	if (pData)
		SetPositionOfData(pData);
}
CFileNamePattern::~CFileNamePattern(void)
{
	static int count = 0;
	if (umpfLog)
	{
		fprintf (umpfLog, "<~CFileNamePattern> %d DESTRUCT %p name %s\n\n", 
			++count, this, (const char*)msName);
		fflush(umpfLog);
	}
	ClearPattern();
	//if (mpPositionIfNoField)
	//	mpPositionIfNoField->RemoveUser(mpPositionIfNoField, this);
}
void CFileNamePattern::SetDebug(DWORD debug)
{
	umDebug = debug;
}
void CFileNamePattern::SetSingleFileMode(bool flag)
{
	umbSingleFileMode = flag;
}
bool CFileNamePattern::SetLookForDoubleLeaf(bool flag)
{
	bool bSave = umbLookForDoubleLeaf;
	umbLookForDoubleLeaf = flag;
	return bSave;
}
void CFileNamePattern::SetAutoCorrect(bool flag)
{
	umbGetNameRevertOnNonExisting = flag;
}
void CFileNamePattern::CheckRange(void)
{
	if (!mpCurrentField)
		return;

	if (mpCurrentField->mpPosition->mbStayInLimits)
		return;

	if (umpfLog)
	{
		fprintf (umpfLog, "<CheckRange> %s\n", (const char*)mpCurrentField->Name());
		mpCurrentField->Print(umpfLog);
	}

	int iSaveCurrent = mpCurrentField->mpPosition->miCurrent;
	mpCurrentField->mpPosition->mbJustChecking = true;
	CString sName;
	// Check forward
	while(1)
	{
		if (!TryNext(mpCurrentField))
		{
			mpCurrentField->SetLast();
			break;
		}
	}
	// Check forward
	mpCurrentField->mpPosition->SetCurrent(iSaveCurrent);
	while(1)
	{
		if (!TryPrev(mpCurrentField))
		{
			mpCurrentField->SetFirst();
			break;
		}
	}
	mpCurrentField->mpPosition->SetCurrent(iSaveCurrent);
	mpCurrentField->mpPosition->mbJustChecking = false;
	if (umImagesInMatrixLine && (mFields.GetSize() == 1))
	{
		mpCurrentField->SetImagesMatrix(umImagesInMatrixLine);
	}
	mpCurrentField->mpPosition->mbStayInLimits = true;
	if (umpfLog)
	{
		fprintf (umpfLog, "<CheckRange> End %s\n", (const char*)mpCurrentField->Name());
		mpCurrentField->Print(umpfLog);
		fflush(umpfLog);
	}
}
int CFileNamePattern::GetNFiles(void)
{
	if (IsEmpty() || mFields.IsEmpty())
        return 1;

	CFileNamePatternField *pFirstField = mFields.GetHead();
	if (!pFirstField)
		return 1;

    return pFirstField->GetNFiles();
}
void CFileNamePattern::SaveState(CXMLDump & xmlDump)
{
	if (IsEmpty())
		return;

    CXMLDumpScope scope ("file_name_pattern", xmlDump);
	xmlDump.Write("pattern", GetPattern());
	xmlDump.Write("name", GetName());
    xmlDump.Write("prefix", (const char *)msPrefix);
	if (mbLastGetNameBounced)
	{
		xmlDump.Write("b_last_get_name_bounced", mbLastGetNameBounced);
		xmlDump.Write("last_existing_name", msLastExistingName);
	}

	POSITION pos = mFields.GetHeadPosition();
	while (pos)
		mFields.GetNext(pos)->SaveState(xmlDump);
}
int CFileNamePattern::GetLastAt(int iField)
{
	CFileNamePatternField *pField = GetField(iField);
	if (pField)
	{
		if (pField->mpPosition)
			return pField->mpPosition->miLast;
	}
	return 0;
}
int CFileNamePattern::GetStepAt(int iField)
{
	CFileNamePatternField *pField = GetField(iField);
	if (pField)
	{
		if (pField->mpPosition)
			return pField->mpPosition->mStep;
	}
	return 0;
}
int CFileNamePattern::GetCurrentAtPosition(int iField)
{
	CFileNamePatternField *pField = GetField(iField);
	if (pField)
	{
		if (pField->mpPosition)
			return pField->mpPosition->miCurrent;
	}
	return 0;
}

bool CFileNamePattern::SetPosition(int iField, int iPos)
{
	CFileNamePatternField *pField = GetField(iField);
	if (!pField)
		return false;
	if (!pField->mpPosition)
		return false;
		
	return pField->mpPosition->SetCurrent(iPos);
}
void CFileNamePattern::SetCurrent(int iFile)
{
	SetPosition(0, iFile);
}
void CFileNamePattern::SetDir(int iDir)
{
	if (SetPosition(1, iDir))
		OnChange();
}
//------------------------------------------------------------------------------------
// <CFileNamePattern::CreatePattern>
// Find all numeric fields that may be used for leafing

void CFileNamePattern::CreatePattern(const char * zfName)
{
    CreatePattern(zfName, 0);
	if (!umPatterns.IsEmpty() && mFields.GetSize() > 1)
	{
		CString sPattern = GetPattern();
		POSITION pos = umPatterns.GetHeadPosition();
		while (pos)
		{
			CFileNamePattern *pOther = umPatterns.GetNext(pos);
			if (sPattern == pOther->GetPattern())
			{
				ClearPattern();
				CreatePattern(zfName, 1);
				break;
			}
		}
	}
}
void CFileNamePattern::AddListField(const char * zfName)
{
	CFileNameListField *pField = new CFileNameListField(zfName);
	mFields.AddTail(pField);
	if (!mFields.IsEmpty())
		mpCurrentField = mFields.GetHead();
}
void CFileNamePattern::CreatePattern(const char * zfName, int maxFields)
{
	CFileName fName(zfName);
	if (fName.IsOfType("archfiles"))
	{
		AddListField(zfName);
		return;
	}
	if (umpfLog)
		fprintf (umpfLog, "\n<CreatePattern> %s max %d %s\n\n", zfName, maxFields,
		umbAllowDirectoryInPattern ? "AllowOverDir" : "OnlyInDir");

	int nameLen = (int)strlen(zfName);
	int iSearch = nameLen - 1;
	msPrefix = zfName;

    while ((iSearch >= 0) && (mFields.GetSize() < (int)umMaxFields))
    {
		if (!umbAllowDirectoryInPattern && (zfName[iSearch] == '\\' || zfName[iSearch] == '/'))
			break;

		if (isdigit (zfName[iSearch]))
        {
            int iDigitEnd = iSearch;
			int iDigitStart = iSearch;
            while ((iDigitStart > 0) && 
				(isdigit (zfName[iDigitStart-1]) || (zfName[iDigitStart-1] == ' '))
				)
                iDigitStart--;
			iSearch = iDigitStart - 2;

            // Digit Range Found
            CheckNumericNameRange(zfName, iDigitStart, iDigitEnd);
			if (maxFields && mFields.GetSize() >= maxFields)
				break;
        }
        else
            iSearch--;
    }
	if (!mFields.IsEmpty())
		mpCurrentField = mFields.GetHead();
}
void CFileNamePattern::ClearPattern(void)
{
	while (!mFields.IsEmpty())
	{
		CFileNamePatternField *pField = mFields.GetTail();
		if ((size_t)pField == 0xdddddddd || (size_t)pField->mpPosition == 0xdddddddd)
		{
			CMyWindows::MessBox("BadPatternField", "Error");
		}
		if (umpfLog)
		{
			fprintf (umpfLog, "<ClearPattern> pField %p post %s\n", pField, (const char*)pField->msPostfix);
			fflush(umpfLog);
		}
		delete pField;
		mFields.RemoveTail();
	}
}
bool CFileNamePattern::CheckNumericNameRangeValue(const CString &sPre, const CString &sPost,
                                          const char *zFormat, int iTry)
{
	char zBuf[128];
	sprintf_s(zBuf, 128, zFormat, iTry);
	CString sName(sPre);
	sName += zBuf;
	sName += sPost;
	return CFileName::Exist(sName);
}
void CFileNamePattern::AddField(const char * zfName, 
                                int iStart, int iEnd, int iCurrent, int step, int iField)
{
	CFileNamePatternField *pNext = NULL;
	if (!mFields.IsEmpty())
		pNext = mFields.GetTail();
	CFileNamePatternField *pField = new CFileNamePatternField(zfName, 
		iStart, iEnd, step, pNext, iField);
	mFields.AddTail(pField);
	if (umpfLog)
	{
		fprintf (umpfLog, "\n<AddField> %p, index [%d-%d] post %s\n\n",
			pField, iStart, iEnd, (const char*)pField->msPostfix);
	}
	CPosition *pPosition = pField->GetPosition();
	int iSaveCurrent = pPosition->miCurrent;
	bool bRestoreCurrent = false;
	pPosition->SetCurrent(iCurrent);
	pPosition->mStep = step;
	pPosition->miInitial = iCurrent;

	mpCurrentField = pField;
	CheckRange();
	if (bRestoreCurrent)
		pPosition->SetCurrent(iSaveCurrent);
	if (iField > 0 && pPosition)
		pPosition->mbStayInLimits = true;
	if (umpfLog)
	{
		fprintf (umpfLog, "<End Add Field> Pattern: %s\n", (const char*)GetPattern());
		mpCurrentField->Print(umpfLog);
		fflush (umpfLog);
	}
}
void CFileNamePattern::CheckNumericNameRange(const char * zfName, 
                                          int iStart, int iEnd)
{
	CString sName (zfName);
	int len = sName.GetLength();

	bool bDebug = false;
	if (iStart == 59)
	{
		bDebug = true;
	}
	int maxStep = umMaxStep;
	if (iStart > 1 && (zfName[iStart - 2] == '_') &&
		((zfName[iStart - 1] == 'i') || (zfName[iStart - 1] == 'I')))
	{
		maxStep = 256;
	}

	int nLeadingBlanks = 0;
	while (zfName[iStart + nLeadingBlanks] == ' ')
		nLeadingBlanks++;
	bool bLeadingZeros = zfName[iStart+nLeadingBlanks] == '0';
	if (bLeadingZeros)
		iStart += nLeadingBlanks;

	if (umpfLog && umDebug & 0x1000)
		fprintf (umpfLog, "<CheckNumericNameRange> %s [%d - %d]\n", zfName, iStart, iEnd);

	while (iStart <= iEnd)
	{
		int nDigits = iEnd - iStart + 1;
		CString sPre(sName.Left(iStart));
		CString sPost(sName.Right(len - iEnd - 1));
		CString sDigits(sName.Mid(iStart, nDigits));
		int iCurrent = atoi(sDigits);
		int iStep;
		CString sFormat(GetFormat(nDigits, bLeadingZeros));
		if (umpfLog && umDebug & 0x1000)
			fprintf (umpfLog, "<CheckNumericNameRange> pre %s sFormat %s post %s\n", (const char*)sPre, (const char*)sFormat, (const char*)sPost);

		for (iStep = 1; iStep <= (int)maxStep; iStep++)
		{
			if (CheckNumericNameRangeValue(sPre, sPost, sFormat, iCurrent + iStep))
				break;
			if (CheckNumericNameRangeValue(sPre, sPost, sFormat, iCurrent - iStep))
				break;
			if (nDigits > 1)
			{
				CString sFormat1;
				if (bLeadingZeros || nLeadingBlanks)
				{
					sFormat1 = GetFormat(nDigits - 1, bLeadingZeros);
					if (CheckNumericNameRangeValue(sPre, sPost, sFormat1, iCurrent - iStep))
						break;
				}
				else
				{
					sFormat1 = GetFormat(nDigits - 1, true);
					if (CheckNumericNameRangeValue(sPre, sPost, sFormat1, iCurrent - iStep))
						break;
					sFormat1 = GetFormat(nDigits - 1, false);
					if (CheckNumericNameRangeValue(sPre, sPost, sFormat1, iCurrent - iStep))
						break;
				}
			}
		}
		if (iStep <= (int)maxStep)
		{
			msPrefix = sName.Left(iStart);
			if (umpfLog && umDebug & 0x1000)
				fprintf (umpfLog, "<CheckNumericNameRange> Add Field msPrefix %s [%d-%d] i %d step %d\n", 
					(const char*)msPrefix, iStart, iEnd, iCurrent, iStep);
			AddField(zfName, iStart, iEnd, iCurrent, iStep, (int)mFields.GetSize());
			break;
		}
		iEnd--;
	}
}
bool CFileNamePattern::TryNumericPattern(const char *zfName)
{
    CFileNamePattern pattern(zfName, NULL);
    return pattern.IsMultiFile();
}
int CFileNamePattern::GetNDirs(void)
{
	CFileNamePatternField *pField = GetField(1);
	if (!pField)
		return 1;
	return pField->GetNFiles();
}
int CFileNamePattern::Relative2AbsoluteDir(int iRelativeDir)
{
	CPosition *pPos = GetPosition(1);
	if (!pPos)
		return -1;
	return pPos->miFirst + iRelativeDir * pPos->mStep;
}

bool CFileNamePattern::IsMultiFile(void)
{
	if (mFields.IsEmpty())
		return false;
	CFileNamePatternField *pField = mFields.GetHead();
	return pField->GetNFiles() > 1;
}

int CFileNamePattern::GetInitialImageIndex(void)
{
	if (mFields.IsEmpty())
	{
		if (mpPositionIfNoField)
			return mpPositionIfNoField->miInitial;
		return 0;
	}
	CFileNamePatternField *pField = mFields.GetHead();
	return pField->GetInitialImageIndex();
}
CString CFileNamePattern::GetPattern(void)
{
	POSITION pos = mFields.GetTailPosition();
	CString sPattern (msPrefix);
	while (pos)
	{
		CFileNamePatternField *pField = mFields.GetPrev(pos);
		sPattern += pField->GetPattern();
	}
	return sPattern;
}
CString CFileNamePattern::GetName(void)
{
	if (mFields.IsEmpty())
		return msOriginalName;

	POSITION pos = mFields.GetTailPosition();
	CString sName (msPrefix);
	while (pos)
	{
		CFileNamePatternField *pField = mFields.GetPrev(pos);
		sName += pField->GetName();
	}

	if (umbGetNameRevertOnNonExisting)
	{
		if (CFileName::Exist(sName))
		{
			mbLastGetNameBounced = false;
			msLastExistingName = sName;
		}
		else
		{
			mbLastGetNameBounced = true;
			if (msLastExistingName.IsEmpty())
				msLastExistingName = msOriginalName;
			sName = msLastExistingName;
		}
	}
	return sName;
}
CString CFileNamePattern::GetLastName(void)
{
	POSITION pos = mFields.GetTailPosition();
	CString sName (msPrefix);
	while (pos)
	{
		CFileNamePatternField *pField = mFields.GetPrev(pos);
		sName += pField->GetLastName();
	}
	return sName;
}
CFileNamePatternField * CFileNamePattern::GetField(int iField)
{
	if (mFields.IsEmpty())
		return NULL;
	POSITION pos = mFields.GetHeadPosition();
	if (!pos)
		return NULL;
	
	CFileNamePatternField *pField = mFields.GetNext(pos);
	int i = 0;
	while (i < iField)
	{
		if (!pos)
			return NULL;

		pField = mFields.GetNext(pos);
		i++;
	}
	return pField;
}
CPosition * CFileNamePattern::GetPosition(int iField)
{
	CFileNamePatternField *pField = GetField(iField);
	if (!pField)
	{
		if (iField == 0)
			return mpPositionIfNoField;
		return NULL;
	}
	return pField->GetPosition();
}

CString CFileNamePattern::GetFileNameOfPage(int iPage)
{
	CPosition *pPos = GetPosition(0);
	if (!pPos)
		return GetName();

	int iSave = pPos->miCurrent;
	if (iPage != iSave)
		pPos->SetCurrent(iPage);
	CString sName (GetName());
	if (iPage != iSave)
		pPos->SetCurrent(iSave);
	return sName;
}
bool CFileNamePattern::TryNext(CFileNamePatternField * pField)
{
	if (!pField)
		return false;
	pField->TryNext();
	if (CFileName::Exist(GetName()))
	{
		pField->OnChange();
		OnChange();
		return true;
	}
	pField->TryPrev();
	return false;
}
bool CFileNamePattern::TryPrev(CFileNamePatternField * pField)
{
	if (!pField)
		return false;
	pField->TryPrev();
	if (CFileName::Exist(GetName()))
	{
		pField->OnChange();
		OnChange();
		return true;
	}
	if (!pField->mbLeadingZeros && !pField->mbLeadingBlanks)
	{
		pField->mbLeadingZeros = true;
		if (CFileName::Exist(GetName()))
		{
			pField->OnChange();
			OnChange();
			return true;
		}
		pField->mbLeadingZeros = false;
	}
	if (pField->SetShorter())
	{
		if (CFileName::Exist(GetName()))
		{
			pField->OnChange();
			OnChange();
			return true;
		}
		pField->SetLonger();
	}
	pField->TryNext();
	return false;
}

CString CFileNamePattern::GetFormat(int nDigits, bool bLeadingZeros)
{
	char zFormat[128];
	if (bLeadingZeros)
		sprintf_s(zFormat, 128, "%%0%dd", nDigits);
	else
		sprintf_s(zFormat, 128, "%%%dd", nDigits);
	return CString(zFormat);
}
void CFileNamePattern::SavePattern(CFileNamePattern * pPattern)
{
	umPatterns.AddTail(pPattern);
}
void CFileNamePattern::ReleasePattern(CFileNamePattern * pPattern)
{
	POSITION pos = umPatterns.Find(pPattern);
	if (pos)
		umPatterns.RemoveAt(pos);
}
void CFileNamePattern::ReadRegistry(void)
{
	static bool bRead = false;
	if (bRead)
		return;
	bRead = true;

    CMyRegistry myReg(CMyWindows::GetApplicationRegistryName(), KEY_READ);
    if (myReg)
	{
        myReg.Get("FilesArrayMaxDimensions", umMaxFields);
		myReg.Get("FilesArrayMaxStep", umMaxStep);
		myReg.Get("FilesArrayCrossDir", umbAllowDirectoryInPattern);
		myReg.Get("FilesArrayDebug", umDebug);
		myReg.Get("FilesArrayDoubleLeaf", umbLookForDoubleLeaf);
		int step = umHorizontalLeafStep;
		if (myReg.Get("FilesArrayHorizontalLeafStep", step) && step > 0)
			umHorizontalLeafStep = step;

		myReg.Get("bCyclicLeafing", CPosition::umbCyclicLeafing);
	}
	if (!umpfLog && umDebug)
	{
		CString sName(CMyWindows::GetApplicationName());
		sName += "_FileNamePattern";
		umpfLog = CMyWindows::FOpenLogFile(sName);
		if (umpfLog)
		{
			fprintf(umpfLog,"umMaxFields          %d\n", umMaxFields);
			fprintf(umpfLog,"umMaxStep            %d\n", umMaxStep);
			fprintf(umpfLog,"umbAllowDirectoryInPattern %d\n", (int)umbAllowDirectoryInPattern);
			fprintf(umpfLog,"umbLookForDoubleLeaf %d\n", (int)umbLookForDoubleLeaf);
			fprintf(umpfLog,"umDebug              %d\n", umDebug);
			fprintf(umpfLog,"\n");
			fflush(umpfLog);
		}
	}
}
void CFileNamePattern::EnableMultiLevelFilesArray(int nFields, bool bCrossDir)
{
	umMaxFields = nFields;
	umbAllowDirectoryInPattern = bCrossDir;
}

void CFileNamePattern::SetNextFileUseSpecialPos(int iPos)
{
	umSpecialPosition = iPos;
}
void CFileNamePattern::SetNewPosition(void)
{
	if (mFields.IsEmpty())
		return;
	mFields.GetHead()->SetNewPosition();
}

void CFileNamePattern::ConnectToPositions(CMetaDataBase * pData)
{
	POSITION pos = mFields.GetHeadPosition();
	while (pos)
	{
		CFileNamePatternField *pField = mFields.GetNext(pos);
		CPosition *pPos = pField->GetPosition();
		//pPos->AddUser(pData);
		pData->AddCheck(pPos);
	}
}
bool CFileNamePattern::IsList(void)
{
	if (mFields.IsEmpty())
		return false;
	return mFields.GetTail()->IsList();
}
bool CFileNamePattern::ContainsFile(const char *zName)
{
	if (mFields.IsEmpty())
		return false;
	return mFields.GetTail()->ContainsFile(zName);
}
int CFileNamePattern::GetMaxFields(void)
{
	return umMaxFields;
}
void CFileNamePattern::DisableFilesArray(void)
{
	umMaxFields = 0;
}
void CFileNamePattern::DisableMultiLevelFilesArray(void)
{
	umMaxFields = 1;
}
void CFileNamePattern::SetNImagesInMatrixLine(int nImages)
{
	umImagesInMatrixLine = nImages;
}
void CFileNamePattern::SplitPosition(CMetaDataBase *pData, int nImagesInGroup)
{
	CFileNamePatternField *pField = GetField(0);
	pField->SetImagesMatrix(nImagesInGroup);
	pData->AddPosition(pField->GetSecondPosition(), 1);
}
bool CFileNamePattern::HasSeconPosition(void)
{
	if (mFields.GetSize() > 1)
		return true;
	if (mFields.GetSize() < 1)
		return false;
	return mFields.GetHead()->HasSecondPosition();
}
CPosition * CFileNamePattern::GetSeconPosition(void)
{
	if (mFields.GetSize() > 1)
	{
		CFileNamePatternField *pField = GetField(1);
		return pField->GetPosition();
	}
	if (mFields.GetSize() < 1)
		return nullptr;
	
	return mFields.GetHead()->GetSecondPosition();
}
void CFileNamePattern::SetSeconPosition(CPosition *pPos)
{
	mFields.GetHead()->SetSecondPosition(pPos);
}

void CFileNamePattern::SetPositionOfData(CMetaDataBase * pData)
{
	if (mFields.IsEmpty())
	{
		if (mpPositionIfNoField)
			pData->SetPosition(mpPositionIfNoField);
	}
	else
	{
		POSITION pos = mFields.GetHeadPosition();
		while (pos)
		{
			CFileNamePatternField *pField = mFields.GetNext(pos);
			pField->AddPositionToData(pData);
		}
	}
}
CPosition * CFileNamePattern::SetSecondLeafingIndex(void)
{
	CPosition *pPos = new CPosition("FilePattern_SecondLeafPos");
	mFields.GetHead()->SetSecondPosition(pPos,umHorizontalLeafStep);
	return pPos;
}
void CFileNamePattern::LookForDoubleLeaf(CMetaDataBase *pData)
{
	if (!mpCurrentField)
		return;
	CPosition *pPos = mpCurrentField->mpPosition;
	if (pPos->mStep != 1)
		return;
	if (pPos->GetNFiles() > 8)
		return;

	CPosition savePose(*pPos);

	pPos->mStep = umHorizontalLeafStep;
	pPos->InitForCheckRange();

	CheckRange();

	if (pPos->GetNFiles() < 2) //  Not 2D
	{
		pPos->mStep = 1;
		pPos->InitForCheckRange();
		CheckRange();
		return;
	}

	// 2D array of images in the same index field
	CPosition *pSecPos = new CPosition(savePose);
	pSecPos->miCurrent = pSecPos->miCurrent % umHorizontalLeafStep;
	pSecPos->miFirst = pSecPos->miFirst % umHorizontalLeafStep;
	pSecPos->miLast = pSecPos->miLast % umHorizontalLeafStep;

	pPos->miCurrent = pPos->miCurrent - pPos->miCurrent % umHorizontalLeafStep;
	pPos->miFirst = pPos->miFirst - pPos->miFirst % umHorizontalLeafStep;
	pPos->miLast = pPos->miLast - pPos->miLast % umHorizontalLeafStep;

	pSecPos->msName = "FilePattern_SecondLeafPos";
	mpCurrentField->SetSecondPosition(pSecPos,-1);

	pData->SetTypesPosition(pSecPos);
}
void CFileNamePattern::Print(FILE *pf)
{
	if (!pf)
		return;
	fprintf(pf,"<CFileNamePattern::Print> %s\n", (const char*)msOriginalName);
	if (mFields.IsEmpty())
	{
		fprintf(pf,"NO FIELDS\n");
		if (mpPositionIfNoField)
			mpPositionIfNoField->Print(pf);
	}
	else
	{
		POSITION pos = mFields.GetHeadPosition();
		while (pos)
		{
			CFileNamePatternField *pField = mFields.GetNext(pos);
			pField->Print(pf);
		}
	}
	fprintf(pf,"\n");
}
