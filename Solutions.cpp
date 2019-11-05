#include "StdAfx.h"
#include "Solutions.h"
#include "..\yUtils\LogFile.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\XmlDump.h"
//#include "Separator.h"

CSolutions gSolutions;

CSolutions::CSolutions(void)
: mpCurrent(NULL)
, meStepType(STEP_NONE)
, msfNamePattern(_T("Sol_*.xml"))
, mbAllTested(true)
, mpfLog(NULL)
, mbOptimizeCurrentSolution(false)
, msMetaDir(_T(""))
, msCurDir(_T(""))
, mBestScore(0)
{
    // mpfLog = CMyWindows::FOpenLogFile("Solutions");
}

CSolutions::~CSolutions(void)
{
    while (!mList.IsEmpty())
    {
        delete mList.GetTail();
        mList.RemoveTail();
    }
    while (!mRemoteSolutionsList.IsEmpty())
    {
        delete mRemoteSolutionsList.GetTail();
        mRemoteSolutionsList.RemoveTail();
    }
}
CString CSolutions::GetMetaDir(void)
{
	if (msMetaDir.IsEmpty())
		msMetaDir = CMyWindows::GetLogDir("Solutions") + "\\";
	return msMetaDir;
}
void CSolutions::SetRanking(void)
{
    POSITION firstPos = mList.GetHeadPosition();
    while (firstPos)
        mList.GetNext(firstPos)->InitRanking();

    int n = (int)mList.GetSize();
    for (int iRank = 0; iRank < n; iRank++)
    {
        CSolution *pBestRandom = NULL;
        CSolution *pBestOpt = NULL;
        int iBest = -1;
        int i = 0;
        POSITION pos = mList.GetHeadPosition();
        while (pos)
        {
            CSolution *pSolution = mList.GetNext(pos);
            if (pSolution->miRandom < 0)
            {
                if (!pBestRandom || pBestRandom->GetInitialScore() < pSolution->GetInitialScore())
                    pBestRandom = pSolution;
            }
            if (pSolution->miOptimized < 0)
            {
                if (!pBestOpt || pBestOpt->GetScore() < pSolution->GetScore())
                {
                    pBestOpt = pSolution;
                    iBest = i;
                }
            }
            i++;
        }
        if (pBestRandom)
            pBestRandom->miRandom = iRank;
        if (pBestOpt)
        {
            pBestOpt->miOptimized = iRank;
            if (iRank == 0 && mpfLog)
                fprintf (mpfLog, "<SetRanking> iBest %d ID %d score %f\n", 
                    iBest, pBestOpt->mId, pBestOpt->GetScore());
        }
    }
}

bool CSolutions::CheckNewRandom(float score)
{
    int nBetter = 0;    
    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        CSolution *pSolution = mList.GetNext(pos);
        if (pSolution->GetInitialScore() >= score)
            nBetter++;
    }
    if (nBetter >= N_RANDOMS_TO_SAVE)
        return false;

    SaveCurrent(score);
    return true;
}
void CSolutions::SaveCurrent(float score)
{
    mpCurrent = new CSolution(score);
    if (mpfLog)
        fprintf (mpfLog, "<SaveCurrent> ID %d score %f\n", 
            mpCurrent->mId, mpCurrent->GetScore());
    AddNewCurrentToList();
}

void CSolutions::Print(const char *zName)
{
    CString sfName(msCurDir + "Sols_");
    if (zName)
        sfName += zName;
    else
    {
        char zBuf[64];
        sprintf_s (zBuf, 64, "%02d", (int)mList.GetSize());
        sfName += zBuf;
    }
    sfName += ".xls";
    CLogFile log(sfName);
    if (!log)
        return;

    SetRanking();

    int n = (int)mList.GetSize();
    for (int iRank = 0; iRank < n; iRank++)
    {
        POSITION pos = mList.GetHeadPosition();
        while (pos)
        {
            CSolution *pSolution = mList.GetNext(pos);
            if (pSolution->miOptimized == iRank)
            {
                if (iRank == 0)
                    pSolution->PrintHeaderLine(log.mpf);
                pSolution->Print(log.mpf);
                break;
            }
        }
    }
}

void CSolutions::Clean(void)
{
    SetRanking();
    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        POSITION curPos = pos;
        CSolution *pSolution = mList.GetNext(pos);
        if (pSolution != mpCurrent
            && pSolution->WasTested() 
            && pSolution->miRandom >= N_RANDOMS_TO_SAVE 
            && pSolution->miOptimized >= N_OPTIMIZED_TO_SAVE)
        {
            mList.RemoveAt(curPos);
            pos = mList.GetHeadPosition();
        }
    }
}
void CSolutions::OnNewTask(void)
{
    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        CSolution *pSolution = mList.GetNext(pos);
        pSolution->OnNewTask();
    }
    mbAllTested = false;
}
void CSolutions::SelectNextStep(void)
{
    if (SelectUnTestedSolution())
    {
        meStepType = STEP_TRY_SAVED;
        if (mpfLog)
            fprintf (mpfLog, "\n<SelectNextStep> STEP_TRY_SAVED ID %d\n", mpCurrent->mId);
        return;
    }
    if (!mbOptimizeCurrentSolution && SelectRemoteSolution())
    {
        meStepType = STEP_TRY_REMOTE;
        if (mpfLog)
            fprintf (mpfLog, "\n<SelectNextStep> STEP_TRY_REMOTE ID %d\n", mpCurrent->mId);
        return;
    }

    int randomValue = rand();
    if (!mbOptimizeCurrentSolution && (randomValue % 3 == 1))
    {
        meStepType = STEP_RANDOM;
		CParametersControl::Get()->SetRandom();
        mpCurrent = NULL;
        if (mpfLog)
            fprintf (mpfLog, "\n<SelectNextStep> STEP_RANDOM\n");
    }
    else 
    {
        meStepType = STEP_OPT;
		int nSolutions = (int)mList.GetSize();
        if (!mpCurrent || !mbOptimizeCurrentSolution && (nSolutions > 0))
        {
            int iSol = rand() % nSolutions;
            POSITION pos = mList.FindIndex(iSol);
            mpCurrent = mList.GetAt(pos);
        }
        mpCurrent->StartOptimizingStep();
        if (mpfLog)
            fprintf (mpfLog, "\n<SelectNextStep> STEP_OPT ID %d\n", mpCurrent->mId);
    }
}

void CSolutions::OnStepEnd(float score)
{
	if (score > mBestScore)
		mBestScore = score;

    switch(meStepType)
    {
    case STEP_RANDOM:
        CheckNewRandom(score);
        break;
    case STEP_TRY_REMOTE:
    case STEP_TRY_SAVED:
    case STEP_OPT:
        if (mpCurrent)
        {
            float saveScore = mpCurrent->GetScore();
            if (mpCurrent->OnOptStepEnd(score))
            {
                if (mpfLog)
                    fprintf (mpfLog, "<OnStepEnd> ID %d score %f -> %f\n",
                    mpCurrent->mId, saveScore, mpCurrent->GetScore());
            }
        }
        break;
    default:
        if (mpfLog)
            fprintf (mpfLog, "<OnStepEnd> ID %d score %f UNKNOWN STEP TYPE %d\n",
            mpCurrent ? mpCurrent->mId : -1, score, (int)meStepType);
        break;
    }
    if (mpfLog)
        fflush (mpfLog);
}
void CSolutions::SetBest(void)
{
    CSolution *pBest = NULL;
    CSolution *pBestPrev = NULL;
    float bestScore = -1000000.0f;
    float bestPrevScore = -1000000.0f;

    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        CSolution *pSolution = mList.GetNext(pos);
        if (pSolution->WasTested())
        {
            float score = pSolution->GetScore();
            if (!pBest || (score > bestScore))
            {
                pBest = pSolution;
                bestScore = score;
            }
        }
        else if (!pBest)
        {
            float score = pSolution->mPrevTaskScore;
            if (!pBestPrev || (score > bestPrevScore))
            {
                pBestPrev = pSolution;
                bestPrevScore = score;
            }
        }
    }
    if (!pBest)
        pBest = pBestPrev;
    if (pBest)
    {
        pBest->Activate();
		mBestScore = pBest->GetScore();
        mpCurrent = pBest;
        if (mpfLog)
        {
            fprintf (mpfLog, "<SetBest> ID %d score %f\n", 
                pBest->mId, pBest->GetScore());
            if (pBest == pBestPrev)
                fprintf (mpfLog, "<SetBest> Using old scores... %f\n\n", bestPrevScore);
            fflush(mpfLog);
        }
    }
}

void CSolutions::SaveAllSolutions(void)
{
    CMyWindows::DeleteFiles(msCurDir + msfNamePattern);
    SetRanking();

    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        CSolution *pSolution = mList.GetNext(pos);
        pSolution->SaveState();
    }
}

void CSolutions::LoadSavedSolutions(void)
{
    int nLoaded = 0;
    CFileFind finder;
    BOOL bFilesFound = finder.FindFile (msCurDir + msfNamePattern);

    while (bFilesFound)
    {
        char zfName[256];
        bFilesFound = finder.FindNextFile();
        strcpy_s (zfName, 256, finder.GetFilePath());
		mList.AddTail(new CSolution(zfName));
        nLoaded++;
    }

	if (mList.IsEmpty())
	{
		CString sDefault (GetMetaDir() + "Sol_default.Solution.xml");
		if (CFileName::Exist(sDefault))
			mList.AddTail(new CSolution(sDefault));
	}

    if (!mList.IsEmpty())
	{
        mbAllTested = false;
		SelectUnTestedSolution();
	}
}

bool CSolutions::SelectUnTestedSolution(void)
{
    if (mbAllTested)
        return false;

    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        CSolution *pSolution = mList.GetNext(pos);
        if (!pSolution->WasTested())
        {
            mpCurrent = pSolution;
            mpCurrent->Activate();
            return true;
        }
    }
    mbAllTested = true;
    Print("OnAllTested");
    return false;
}

CString CSolutions::SetSolution(CString & sSet)
{
    int iRank = atoi(sSet) - 1;
    if (iRank < 0 || iRank >= mList.GetSize())
        return CString();

    SetRanking();
    POSITION pos = mList.GetHeadPosition();
    while (pos)
    {
        CSolution *pSol = mList.GetNext(pos);
        if (pSol->miOptimized == iRank)
        {
            pSol->Activate();
            mpCurrent = pSol;
            return sSet;
        }
    }
    return CString();
}

void CSolutions::OnComputeEnd(float score)
{
    mbOptimizeCurrentSolution = false;

    if (mpCurrent)
        mpCurrent->OnOptStepEnd(score);
    else
        SaveCurrent(score);

    SetRanking();
    {
        static int count = 0;
        char zBuf[64];
        sprintf_s (zBuf, 64, "OnComputeEnd_%02d", ++count);
        Print(zBuf);
    }

    //gpDlg->SetSolutionRank(mpCurrent->miOptimized, (int)mList.GetSize());
    if (mpfLog)
    {
        fprintf (mpfLog, "<OnComputeEnd> ID %d rank %d / %d \n", 
            mpCurrent->mId, mpCurrent->miOptimized, (int)mList.GetSize());
        fflush (mpfLog);
    }
}


void CSolutions::SetOptimizeCurrent(void)
{
    mbOptimizeCurrentSolution = true;
    if (mpfLog && mpCurrent)
        fprintf (mpfLog, "\n<SetOptimizeCurrent> ID %d initial score %f\n", mpCurrent->mId, mpCurrent->GetScore());
}

bool CSolutions::SaveCurrent(const char * zfName)
{
    if (!mpCurrent)
    {
        CMyWindows::MessBox("No Current Solution", "Save Error");
        return false;
    }
    mpCurrent->SaveAs(zfName);
    return true;
}

bool CSolutions::Load(const char * zfName)
{
	if (CFileName::Exist(zfName))
	{
		mpCurrent = new CSolution(zfName);
		mList.AddTail(mpCurrent);
		mpCurrent->Activate();
		return true;
	}

	return false;
}
bool CSolutions::OnManualTune(float score)
{
    if (mpCurrent)
        return mpCurrent->OnManualTune(score);
    static int count = 0;
    if (!count++)
        CMyWindows::MessBox("<CSolutions::OnManualTune> No current solution", "Warning");
    return false;
}

void CSolutions::SetCase()
{
	msCurDir = GetMetaDir();

	CString sVersion(CMyWindows::GetApplicationVersion());
	if (!sVersion.IsEmpty())
	{
		msCurDir += sVersion;
		msCurDir += "_";
	}
	CString sCase(CMyWindows::GetApplicationCase());
	if (!sCase.IsEmpty())
		msCurDir += sCase;

    CMyWindows::VerifyDirectory(msCurDir);
    msCurDir += "\\";

	if (mList.IsEmpty()) // i.e. unless solution was specifically loaded for "-once" runs
	{
	    LoadSavedSolutions();
		Print("OnLoad");
		PrepareListOfOtherSolutions();
	}
}

void CSolutions::PrepareListOfOtherSolutions(void)
{
    CString msDirPattern (GetMetaDir() + "*");
    CFileFind dirFinder;
    BOOL bDirFound = dirFinder.FindFile (msDirPattern);

    while (bDirFound)
    {
        bDirFound = dirFinder.FindNextFile();
        CString sDirName = dirFinder.GetFilePath();
        if (CMyWindows::IsDirectory(sDirName) && (sDirName != msCurDir))
        {
            CString msPattern(sDirName += "\\");
            msPattern += msfNamePattern;
            CFileFind fileFinder;
            BOOL bFound = fileFinder.FindFile (msPattern);
            while (bFound)
            {
                bFound = fileFinder.FindNextFile();
                CString sfName = fileFinder.GetFilePath();
                mRemoteSolutionsList.AddTail(new CString(sfName));
            }
        }
    }

    int n = 0;
    if (mpfLog)
    {
        fprintf (mpfLog, "\n<PrepareListOfOtherSolutions>\n");
        fprintf (mpfLog, "Dir Pattern: %s\n", (const char*)msDirPattern);
        POSITION pos = mRemoteSolutionsList.GetHeadPosition();
        while (pos)
        {
            fprintf (mpfLog, "%3d: %s\n", ++n, (const char *)*mRemoteSolutionsList.GetNext(pos));
        }
        fprintf (mpfLog, "\n");
        fflush (mpfLog);
    }
}

bool CSolutions::SelectRemoteSolution(void)
{
    if (mRemoteSolutionsList.IsEmpty())
        return false;

    if (mList.GetSize() > 20)
    {
        if (rand() % 2 == 0)
            return false;
    }

    int nRemote = (int)mRemoteSolutionsList.GetSize();
    POSITION pos = mRemoteSolutionsList.FindIndex(rand() % nRemote);
    if (!pos)
        return false;

    CString *psName = mRemoteSolutionsList.GetAt(pos);
    if (mpfLog)
        fprintf (mpfLog, "<SelectRemoteSolution> %s\n", (const char*)*psName);
    mpCurrent = new CSolution(*psName);
    AddNewCurrentToList();
    mRemoteSolutionsList.RemoveAt(pos);
    delete psName;
    mpCurrent->Activate();
    return true;
}

void CSolutions::AddNewCurrentToList(void)
{
    mList.AddTail(mpCurrent);
    if (mList.GetSize() > N_RANDOMS_TO_SAVE + N_OPTIMIZED_TO_SAVE)
    {
        Clean();
        Print("OnClean");
    }
}
CString CSolutions::GetCurrentName(void)
{
	if (mpCurrent)
		return mpCurrent->msName;
	return CString("NoCurrentSolution");
}

void CSolutions::SaveCurrentToXml(class CXMLDump & xmlDump)
{
	if (mpCurrent)
	{
		CXMLDumpScope scope ("solution", xmlDump);
		mpCurrent->SaveState(xmlDump);
	}
}

void CSolutions::UpdateParamsToCurrentSolution(void)
{
	if (mpCurrent)
		mpCurrent->UpdateParamsValues();
}

CString CSolutions::GetBestString(void)
{
	char zBuf[256];
	sprintf_s (zBuf, 256, " Best %.3f", mBestScore);
	return CString(zBuf);
}
