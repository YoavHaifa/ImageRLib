#include "StdAfx.h"
#include "FileNamePattern.h"
#include "Position.h"
#include "MetaDataBase.h"
#include "..\yUtils\FileName.h"
#include "..\yUtils\\XMLParse.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\MyRegistry.h"
#include "FileNamePatternField.h"

int CFileNamePatternField::umiCreate = 0;

CFileNamePatternField::CFileNamePatternField(const char *pName, int iStart, int iEnd,
											 int step,
												CFileNamePatternField *pNext, int iField)
: CNamedObject(GetUniqueName("FNPField"))
, mnDigits(iEnd - iStart + 1)
, mMinStep(step)
, mMaxStep(step)
, mbVerified(false) // Seen two at list
, mbChangingSpan(false)
, mpPosition(NULL)
, mpFieldSecondPosition(NULL)
, mbUseSecondPosition(false)
, mnImagesInLine(0)
, miStart(iStart)
{
	if (CFileNamePattern::umpfLog)
		fprintf (CFileNamePattern::umpfLog, "<::CFileNamePatternField> CONSTRUCT %p\n%s\n\n",
			this, pName);

	mbLeadingZeros = (pName[iStart] == '0');
	mbLeadingBlanks = (pName[iStart] == ' ');
	CString sName(pName);
	char zBuf[128];
	if (CFileNamePattern::umSpecialPosition)
		sprintf_s (zBuf, 128, "FilePattern_%d_%d", iField, CFileNamePattern::umSpecialPosition);
	else
		sprintf_s (zBuf, 128, "FilePattern_%d", iField);

	mpPosition = new CPosition(zBuf);
	if (CFileNamePattern::umSpecialPosition)
		mpPosition->SetSpecial();

	if (pNext)
		msPostfix = sName.Mid(iEnd+1, pNext->miStart - iEnd - 1);
	else
		msPostfix = sName.Right(sName.GetLength() - iEnd - 1);

}
CFileNamePatternField::CFileNamePatternField(void)
: CNamedObject(GetUniqueName("FNPField"))
, mnDigits(0)
, mMinStep(1)
, mMaxStep(1)
, mbVerified(false) // Seen two at list
, mbChangingSpan(false)
, mpPosition(NULL)
, mpFieldSecondPosition(NULL)
, mbUseSecondPosition(false)
, mnImagesInLine(0)
, miStart(1)
{
}
CFileNamePatternField::~CFileNamePatternField(void)
{
	static int nerr = 0;
	if ((size_t)mpPosition == 0xdddddddd)
	{
		CMyWindows::MessBox("Bad mpPosition", "Error");
		nerr++;
	}

	if (CFileNamePattern::umpfLog)
		fprintf (CFileNamePattern::umpfLog, "<::~CFileNamePatternField> DESTRUCT %p\n\n", this);
}
void CFileNamePatternField::SetNewPosition(void)
{
	static int iCount = 0;
	char zBuf[128];
	sprintf_s(zBuf, 128, "FieldNewPos_%d", ++iCount);
	mpPosition = new CPosition(zBuf, mpPosition);
}
int CFileNamePatternField::GetNFiles(void)
{
	if (!mpPosition)
		return 1;
	return mpPosition->GetNFiles();
}
void CFileNamePatternField::TryNext(void)
{
	if (mbUseSecondPosition)
		mpFieldSecondPosition->TryNext();
	else if (mpPosition)
		mpPosition->TryNext();
}
void CFileNamePatternField::TryPrev(void)
{
	if (mbUseSecondPosition)
		mpFieldSecondPosition->TryPrev();
	else if (mpPosition)
		mpPosition->TryPrev();
}
void CFileNamePatternField::OnChange(void)
{
	if (mbUseSecondPosition && mpFieldSecondPosition)
		mpFieldSecondPosition->OnChange();
	else if (mpPosition)
		mpPosition->OnChange();
}
void CFileNamePatternField::Restore(void)
{
	if (mpPosition)
		mpPosition->SetCurrent(mpPosition->miInitial);
}
bool CFileNamePatternField::SetShorter(void)
{
	if (mnDigits > 1)
	{
		mnDigits--;
		return true;
	}
	return false;
}
bool CFileNamePatternField::SetLonger(void)
{
	mnDigits++;
	return true;
}
void CFileNamePatternField::SetImagesMatrix(int nImagesInLine)
{
	if (mpFieldSecondPosition)
		return;
	int first = mpPosition->miFirst;
	int last = mpPosition->miLast;
	int step = mpPosition->mStep;
	int current = mpPosition->miCurrent;
	int newLast = first + (nImagesInLine - 1) * step;
	if (newLast >= last)
		return;

	mnImagesInLine = nImagesInLine;
	mpPosition->SetLast(newLast);
	mpPosition->mbStayInLimits = true;
	int lineStep = nImagesInLine * step;
	int currentLine = 0;
	if (current > newLast)
	{
		currentLine = (current - first) / lineStep;
		int currentRelative = (current - first) / step;
		int currentRelativeInLine = currentRelative % nImagesInLine;
		mpPosition->SetCurrent(first + currentRelativeInLine * step);
	}

	mpFieldSecondPosition = new CPosition("FilePattern_SecondPos");
	mpFieldSecondPosition->SetCurrent(currentLine);
	mpFieldSecondPosition->SetFirst(0);
	int lastRelative = (last - first) / step;
	mpFieldSecondPosition->SetLast(lastRelative / nImagesInLine);
	mpFieldSecondPosition->mbStayInLimits = true;
}
bool CFileNamePatternField::UseSecondPosition(void)
{
	if (!mpFieldSecondPosition)
		return false;
	mbUseSecondPosition = true;
	return true;
}
void CFileNamePatternField::SaveState(CXMLDump & xmlDump)
{
    CXMLDumpScope scope ("pattern_field", xmlDump);
	CNamedObject::SaveState(xmlDump);
	xmlDump.Write("postfix", msPostfix);
	if (mnDigits != 1)
		xmlDump.Write("n_digits", mnDigits);
	if (mpPosition)
		mpPosition->SaveState(xmlDump);
	if (mpFieldSecondPosition)
	{
		xmlDump.Write("n_images_in_line", mnImagesInLine);
		mpFieldSecondPosition->SaveState(xmlDump);
	}
	if (mMinStep == mMaxStep)
	{
		if (mMinStep != 1)
			xmlDump.Write("step", mMinStep);
	}
	else
	{
		xmlDump.Write("min_step", mMinStep);
		xmlDump.Write("max_step", mMaxStep);
	}
	if (mbChangingSpan)
		xmlDump.Write("b_changing_span", mbChangingSpan);
}
void CFileNamePatternField::Print (FILE *pf)
{
	fprintf (pf, "<CFileNamePatternField::Print> %s\n", (const char*)msName);
	fprintf (pf, "Step [%d - %d] nDigits %d", mMinStep, mMaxStep, mnDigits);
	if (mbLeadingZeros)
		fprintf (pf, " LeadingZeros");
	if (mbLeadingBlanks)
		fprintf (pf, " LeadingBlanks");
	fprintf (pf, "\n");
	fprintf (pf, "PostFix %s\n", (const char*)msPostfix);
	mpPosition->Print(pf);
	if (mpFieldSecondPosition)
		mpFieldSecondPosition->Print(pf);
	fprintf (pf, "\n");
}
//=========================================================================
//=========================================================================

CFileNameListField::CFileNameListField(const char *zName)
: CFileNamePatternField()
, msfName(zName)
{
	if (!CFileName::Exist(zName))
	{
		CMyWindows::MessBox(zName,"File not found");
		return;
	}
	FILE *pf = MyFOpen(zName,"r");
	if (!pf)
		return;

	CString sfName;
	while (CMyWindows::ReadFileLine(pf,sfName))
    {
		if (!CFileName::Exist(sfName))
			continue;

		CString *ps = new CString(sfName);
		mfNames.AddTail(ps);
	}
	fclose(pf);

	mpPosition = new CPosition("FilesList");
	mpPosition->SetLeafRange(1,(int)mfNames.GetSize());
	mpPosition->miCurrent = 1;
	mpPosition->miInitial = 1;
}
CFileNameListField::~CFileNameListField(void)
{
	while (!mfNames.IsEmpty())
	{
		delete mfNames.GetTail();
		mfNames.RemoveTail();
	}
}
CString CFileNameListField::GetName(void)
{
	POSITION pos = mfNames.FindIndex(mpPosition->miCurrent - 1);
	if (pos)
	{
		CString sName(*mfNames.GetAt(pos));
		return sName;
	}
	return (CString("NameNotFound"));
}
bool CFileNameListField::ContainsFile(const char *zName)
{
	if (mfNames.IsEmpty())
		return false;
	POSITION pos = mfNames.GetHeadPosition();
	while (pos)
	{
		CString *psName = mfNames.GetNext(pos);
		if (*psName == zName)
			return true;
	}
	return false;
}
void CFileNameListField::SaveState(CXMLDump & xmlDump)
{
    CXMLDumpScope scope ("pattern_field", xmlDump);
	CNamedObject::SaveState(xmlDump);
	xmlDump.Write("files_file",msfName);
}
int CFileNamePatternField::GetInitialImageIndex(void)
{
	if (!mpPosition)
		return 0;
	return mpPosition->miInitial;
}
CString CFileNamePatternField::GetPattern(void)
{
	CString sPattern("%");
	char zBuf[128];
	if (mnDigits > 0)
	{
		sprintf_s (zBuf, "0%d", mnDigits);
		sPattern += zBuf;
	}
	sPattern += "d";
	sPattern += msPostfix;
	return sPattern;
}
CString CFileNamePatternField::GetName(void)
{
	CString sName;
	if (mpPosition)
	{
		CString sFormat("%");
		char zBuf[128];
		if (mnDigits > 0)
		{
			if (mbLeadingZeros)
				sFormat += "0";
			sprintf_s (zBuf, "%d", mnDigits);
			sFormat += zBuf;
		}
		sFormat += "d";
		int current = mpPosition->miCurrent;
		if (mpFieldSecondPosition)
		{
			if (mnImagesInLine > 0)
				current += mpFieldSecondPosition->miCurrent * mnImagesInLine * mpPosition->mStep;
			else
				current += mpFieldSecondPosition->miCurrent;
		}

		sprintf_s (zBuf, sFormat, current);
		sName = zBuf;
	}

	sName += msPostfix;
	return sName;
}
CString CFileNamePatternField::GetLastName(void)
{
	CString sName;
	if (mpPosition)
	{
		CString sFormat("%");
		char zBuf[128];
		if (mnDigits > 0)
		{
			if (mbLeadingZeros)
				sFormat += "0";
			sprintf_s (zBuf, "%d", mnDigits);
			sFormat += zBuf;
		}
		sFormat += "d";
		int last = mpPosition->miLast;
		if (mpFieldSecondPosition)
		{
			if (mnImagesInLine > 0)
				last += mpFieldSecondPosition->miLast * mnImagesInLine * mpPosition->mStep;
			else
				last += mpFieldSecondPosition->miLast;
		}

		sprintf_s (zBuf, sFormat, last);
		sName = zBuf;
	}

	sName += msPostfix;
	return sName;
}
CPosition * CFileNamePatternField::GetPosition(void)
{
	return mpPosition;
}
CPosition * CFileNamePatternField::GetSecondPosition(void)
{
	return mpFieldSecondPosition;
}
void CFileNamePatternField::SetSecondPosition(CPosition *pPos, int nImagesToJump)
{
	mpFieldSecondPosition = pPos;
	//pPos->AddUser(this);
	if (nImagesToJump > 0)
	{
		if (mpPosition->GetNFiles() > nImagesToJump)
		{
			int nFiles = mpPosition->GetNFiles();
			pPos->SetFirst(0);
			pPos->SetLast((nFiles + nImagesToJump - 1) / nImagesToJump - 1);
			int offset = mpPosition->miCurrent - mpPosition->miFirst;
			pPos->miCurrent = offset / nImagesToJump;
			pPos->mbStayInLimits = true;

			mpPosition->miCurrent = mpPosition->miFirst + offset % nImagesToJump;
			mpPosition->SetLast(mpPosition->miFirst + nImagesToJump - 1);
		}
		mnImagesInLine = nImagesToJump;
	}
	else
		mnImagesInLine = mpPosition->GetNFiles();
}
bool CFileNamePatternField::HasSecondPosition(void)
{
	return mpFieldSecondPosition != NULL;
}
void CFileNamePatternField::AddPositionToData(class CMetaDataBase * pData)
{
	if (!pData)
		return;

	if (mpPosition)
		pData->AddPosition(mpPosition);
	if (mpFieldSecondPosition)
		pData->AddPosition(mpFieldSecondPosition);
}
