#include "StdAfx.h"
#include "ImageDiffScorerBase.h"
#include "ImDiff.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\LogFile.h"
#include "..\yUtils\XMLParse.h"

CImageDiffScorerBase::CImageDiffScorerBase(const char *zName)
: CNamedObject(zName)
, mCurDiff(NULL)
, miCurDiff(0)
, mSumPerCase(0)
, mMaxPerCase(0)
, mbShouldBeDeleted(true)
{
}
CImageDiffScorerBase::~CImageDiffScorerBase(void)
{
	EmptyList();
}
void CImageDiffScorerBase::EmptyList(void)
{
    while (!mDiffs.IsEmpty())
    {
        delete mDiffs.GetTail();
        mDiffs.RemoveTail();
    }
}
void CImageDiffScorerBase::StartScoring(void)
{
	mSumPerCase = 0;
	mMaxPerCase = 0;
}
void CImageDiffScorerBase::Print(FILE * pf)
{
    fprintf (pf, "Image Diff for Scorer: %s\n", (const char*)msName);
	int n = 0;
    POSITION pos = mDiffs.GetHeadPosition();
    while (pos)
    {
        CImDiff *pDiff = mDiffs.GetNext(pos);
        pDiff->Print(pf);
		n++;
    }
    fprintf (pf, "%d differences printed -----------\n\n", n);
    fflush (pf);
}
void CImageDiffScorerBase::PrintExcelTable(const char *zDirName)
{
	CString sfName(zDirName);
	sfName += "\\";
	sfName += msName;
	sfName += ".xls";
	CLogFile log(sfName);
	if (!log)
		return;

	PrintExcelTable(log.mpf);
}
void CImageDiffScorerBase::PrintExcelTable(FILE *pf)
{

	if (mDiffs.IsEmpty())
	{
		fprintf(pf,"No Diff Found\n");
		return;
	}

	fprintf (pf,"Image\t Rank\t Score\t X\t Y\t \n");

	mSumPerCase = 0;
	mMaxPerCase = 0;
	int n = 0;
	POSITION diffPos = mDiffs.GetHeadPosition();
	while (diffPos)
	{
		CImDiff *pDiff = mDiffs.GetNext(diffPos);
		pDiff->PrintExcel(pf);
		float score = pDiff->mScore;
		if (n == 0)
		{
			mSumPerCase = score;
			mMaxPerCase = score;
		}
		else
		{
			mSumPerCase += score;
			if (score > mMaxPerCase)
				mMaxPerCase = score;
		}
		n++;
	}
}
void CImageDiffScorerBase::PrintSummaryLineToExcel(const char *zDirName, bool bAppend)
{
	if (mDiffs.IsEmpty())
		return;

	CString sfName(zDirName);
	sfName += "\\";
	sfName += msName;
	sfName += ".xls";
	FILE *pf = MyFOpen(sfName, bAppend ? "a" : "w");
	if (!pf)
	{
		char zBuf[1024];
		sprintf_s(zBuf,sizeof(zBuf),"Failed to open\r\n%s\r\nMode %s",
			(const char*)sfName, bAppend ? "append" : "write");
		CMyWindows::DisplayLastError(GetLastError(), zBuf);
		return;
	}

	CImDiff *pDiff = mDiffs.GetHead();
	pDiff->PrintExcel(pf);
	fclose(pf);
}
CImDiff *CImageDiffScorerBase::GetCurImDiff(void)
{
    if (mDiffs.IsEmpty())
        return NULL;

    if (!mCurDiff)
	{
        mCurDiff = mDiffs.GetHeadPosition();
		miCurDiff = 1;
	}

    return mDiffs.GetAt(mCurDiff);
}
bool CImageDiffScorerBase::SelectNextDiff(void)
{
	if (!mCurDiff)
	{
		mCurDiff = mDiffs.GetHeadPosition();
		bool bOK = mCurDiff != NULL;
		if (bOK)
			miCurDiff = 1;
		return bOK;
	}

    POSITION savePos = mCurDiff;
    mDiffs.GetNext(mCurDiff);
    if (mCurDiff)
	{
		miCurDiff++;
        return true;
	}

    mCurDiff = savePos;
    return false;
}
bool CImageDiffScorerBase::SelectPrevDiff(void)
{
    POSITION savePos = mCurDiff;
    mDiffs.GetPrev(mCurDiff);
    if (mCurDiff)
	{
		miCurDiff--;
        return true;
	}

    mCurDiff = savePos;
    return false;
}

void CImageDiffScorerBase::SaveDiffByScore(CImDiff * pDiff)
{
    POSITION pos = mDiffs.GetHeadPosition();
    int iRank = 1;
    while (pos)
    {
        CImDiff *pCur = mDiffs.GetAt(pos);
        if (pDiff->mScore > pCur->mScore)
        {
            pDiff->miRank = iRank;
            pos = mDiffs.InsertBefore(pos, pDiff);
            mDiffs.GetNext(pos);
            while(pos)
            {
                CImDiff *pCur = mDiffs.GetNext(pos);
                pCur->miRank++;
            }
            return;
        }
        iRank++;
        mDiffs.GetNext(pos);
    }
    // Add last
    pDiff->miRank = iRank;
    mDiffs.AddTail(pDiff);
}
//-----------------------------------------------------------------------------
// CImageDiffResults
//-----------------------------------------------------------------------------
CImageDiffResults::CImageDiffResults(const char *zExcelFileName)
: CImageDiffScorerBase("ImDIffResults")
, msExcelFileName(zExcelFileName)
{
	CFileName fName(zExcelFileName);
	if (!fName.Exist())
		return;

	CString sName = fName.Private();
	if (sName.Right(4) = ".xls")
		sName = sName.Left(sName.GetLength() - 4);
	msName = sName;

	FILE *pf = MyFOpen(zExcelFileName, "r");
	if (!pf)
		return;

	char zBuf[1024];
	int nRead = fscanf_s(pf, "%s", zBuf, (unsigned int)sizeof(zBuf));
	if (nRead > 0)
	{
		if (isdigit(zBuf[0]))
		{
			int iImage = atoi(zBuf);
			CImDiff *pDiff = new CImDiff(iImage, pf);
			mDiffs.AddTail(pDiff);
		}
		else
		{
			char ch = ' ';
			while (fscanf_s(pf, "%c", &ch, (unsigned int)sizeof(ch)) > 0 && ch != '\n')
				;
		}
	}

	int iImage;
	while (fscanf_s(pf, "%d", &iImage) > 0)
	{
		CImDiff *pDiff = new CImDiff(iImage, pf);
		mDiffs.AddTail(pDiff);
	}
	fclose(pf);
	Sort();
}
CImageDiffResults::~CImageDiffResults(void)
{
}
void CImageDiffResults::Sort(void)
{
    CList<class CImDiff *, class CImDiff *> sortedList;

	// Sort from list to list
	while (!mDiffs.IsEmpty())
	{
		POSITION pos = mDiffs.GetHeadPosition();
		POSITION posMax = pos;
		CImDiff *pFirst = mDiffs.GetNext(pos);
		float maxScore = pFirst->mScore;
		while (pos)
		{
			POSITION posNext = pos;
			CImDiff *pNext = mDiffs.GetNext(pos);
			if (pNext->mScore > maxScore)
			{
				posMax = posNext;
				maxScore = pNext->mScore;
			}
		}
		sortedList.AddTail(mDiffs.GetAt(posMax));
		mDiffs.RemoveAt(posMax);
	}

	// Copy from list to list
	POSITION posCopy = sortedList.GetHeadPosition();
	while (posCopy)
	{
		CImDiff *pDiff = sortedList.GetNext(posCopy);
		mDiffs.AddTail(pDiff);
	}
}

