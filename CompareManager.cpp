#include "StdAfx.h"
#include "CompareManager.h"
#include "..\yUtils\LogFile.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\DynamicTimer.h"
#include "..\yUtils\DicomCompare.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\MyProgress.h"

#include "SegmentScorer.h"
#include "Position.h"
#include "CompareDlg.h"
#include "Smoother.h"
#include "Segmentation.h"
#include "RadiusImage.h"
#include "CompareResults.h"

int CCompareManager::umnInstances = 0;
CCompareManager *CCompareManager::umpCompareManager = NULL;
CCompareDlg *CCompareManager::umpCompareDlg = NULL;

CString CCompareManager::umsCompareDataDir(_T(""));
CString CCompareManager::umsCompareRootDir(_T(""));
bool CCompareManager::umbStartNewSummary = true;
bool CCompareManager::umbSaveCompareData = true;
bool CCompareManager::umbCompareDicomFields = false;
bool CCompareManager::umbOnlyDiffScorer = false;

CCompareManager::CCompareManager(CMetaDataBase &first, CMetaDataBase &second, 
                    CImageRIFBase *pViewerIFBase, const char *zDataName,
                    CPosition *pPosition,
					CImageDiffScorerBase *pScorer,
					bool mbDelayedStart)
: mFirst(first)
, mSecond(second)
, mnImagePairs(0)
, mpFirstImage(NULL)
, mpSecondImage(NULL)
, mpAbsDiffImage(NULL)
, mpDiffImage(NULL)
, mpFirstEdgeImage(NULL)
, mpSecondEdgeImage(NULL)
, mpRange(NULL)
, mpSmoothRange(NULL)
, mpAuxImage1(NULL)
, mpAuxImage2(NULL)
, mpPosition(pPosition)
, msFirstImage(_T(""))
, msSecondImage(_T(""))
, mpfLog(NULL)
, mpSmoother(NULL)
, mpSegmentation(NULL)
, mpfClientLog(NULL)
, mnPairsDiffer(0)
, mnPairsCompared(0)
, mpConfig(NULL)
, mpConfigRoot(NULL)
, mpConfigCur(NULL)
, mpRadiusImage(NULL)
, mpResults(NULL)
{
    if (umnInstances)
        return;
    umnInstances++;
	umpCompareManager = this;
	mpfLog = CMyWindows::FOpenLogFile("CompareManager");

	//ReadConfig();

	mbUseCTBias = mFirst.IsCtImage();
    mnImagePairs = mFirst.GetNPages();
    mpFirstImage = mFirst.CreateValuesPage("CompFirst");
    mpSecondImage = mFirst.CreateValuesPage("CompSecond");
    mpAbsDiffImage = mFirst.CreateValuesPage("AbsDiff");
    mpDiffImage = (CTValuesImage<int> *)mFirst.CreateValuesPage("CompDiff", DATA_TYPE_INT);

	mFirst.GetCTBias(mBias);
	
    mpRange = mFirst.CreateValuesPage("Range");
    mpSmoothRange = mFirst.CreateValuesPage("SmRange");
    mpAuxImage1 = mFirst.CreateValuesPage("Aux1");
    mpAuxImage2 = mFirst.CreateValuesPage("Aux2");
	mpFirstEdgeImage = mFirst.CreateValuesPage("1stEdge");
	mpSecondEdgeImage = mFirst.CreateValuesPage("2ndEdge");

	mpSmoother = new CSmoother(*mpRange);

	mpSegmentation = new CSegmentation(mpDiffImage);

    if (!mpPosition)
        mpPosition = mFirst.GetPosition();

	if (pScorer)
		mScorers.AddTail(pScorer);
	if (umbOnlyDiffScorer)
	{
		mScorers.AddTail(new CImageDiffScorer("DiffScorer"));
	}
	else
	{
		mScorers.AddTail(new CSegmentScorer("SumDiffScorer"));
		mScorers.AddTail(new CImageDiffScorer("DiffScorer"));
		mScorers.AddTail(new CImageDiffScorer("NewEdge"));
		mScorers.AddTail(new CImageDiffScorer("OldEdge"));
		mScorers.AddTail(new CImageDiffScorer("RelativeScorer"));
		mCurScorerPos = mScorers.GetHeadPosition();
	}
	miCurrent = 1;

	if (!umnScorers)
	{
		umnScorers = (int)mScorers.GetSize();
		umpaSum = new float[umnScorers];
		umpaMax = new float[umnScorers];
		memset(umpaSum, 0, umnScorers*sizeof(umpaSum[0]));
		memset(umpaMax, 0, umnScorers*sizeof(umpaMax[0]));
		umnImages = 0;
		umnCases = 0;
	}

	if (pViewerIFBase)
	{
	    umpCompareDlg = new CCompareDlg(NULL, this, pViewerIFBase, zDataName);
		CMyWindows::CreateThread(StaticStartDlg, this);
		int nSlept = 0;
		while (!umpCompareDlg->mbInitialized && nSlept < 2000)
		{
			Sleep(30);
			nSlept += 30;
		}
	    Sleep(30);

		if (!mbDelayedStart)
			CMyWindows::CreateThread(StaticStartCompareSets, this);
	}
	if (mpfLog)
	{
		fprintf(mpfLog, "<CCompareManager::CCompareManager> \n");
		fprintf(mpfLog, "mFirst %s\n", (const char*)mFirst.Name());
		fprintf(mpfLog, "mSecond %s\n", (const char*)mSecond.Name());
		fflush(mpfLog);
	}
}
CCompareManager::~CCompareManager(void)
{
    while (!mScorers.IsEmpty())
    {
        CImageDiffScorerBase *pScorer = mScorers.GetTail();
		if (pScorer->mbShouldBeDeleted)
			delete pScorer;
        mScorers.RemoveTail();
    }
    if (umnInstances > 0)
        umnInstances--;
	umpCompareManager = NULL;

	if (mpSmoother)
		delete mpSmoother;

    if (mpFirstImage)
        delete mpFirstImage;
    if (mpSecondImage)
        delete mpSecondImage;
    if (mpAbsDiffImage)
        delete mpAbsDiffImage;
    if (mpDiffImage)
        delete mpDiffImage;
    if (mpRange)
        delete mpRange;
    if (mpAuxImage1)
        delete mpAuxImage1;
    if (mpAuxImage2)
        delete mpAuxImage2;

	if (mpSegmentation)
		delete mpSegmentation;

	if (mpConfig)
		delete mpConfig;

	if (mpfLog)
		fclose(mpfLog);
}
bool CCompareManager::ReadConfig(void)
{
	CString sImagesPath(mSecond.GetPath());
	CString sTarget(CFileName::GetPrivate(sImagesPath));
	CString sMetaPath(CFileName::GetPath(sImagesPath));
	if (!CMyWindows::IsDirectory(sMetaPath))
		return false;
	CString sConfigPath(sMetaPath + "Configuration");
	if (!CMyWindows::IsDirectory(sConfigPath))
		return false;
	CFileName fName(sConfigPath,"Target.xml");
	if (!CFileName::Exist(fName))
		return false;

	mpConfig = new CXMLParse(fName);
	mpConfigRoot = mpConfig->GetRoot();
	if (!mpConfigRoot)
		return false;

	CXMLParseNode *pConf = mpConfigRoot->GetFirst("compare");
	while (pConf)
	{
		CString sTo;
		if (pConf->GetValue("to",sTo))
		{
			if (sTo == sTarget)
			{
				mpConfigCur = pConf;
				break;
			}
		}
		pConf = mpConfigRoot->GetNext("compare",pConf);
	}

	return mpConfigCur != NULL;
}
DWORD WINAPI CCompareManager::StaticStartDlg (LPVOID )
{
	if (umpCompareDlg)
		umpCompareDlg->DoModal();
    return 0;
}
DWORD WINAPI CCompareManager::StaticStartCompareSets (LPVOID /* p */)
{
    umpCompareManager->CompareSets();
    return 0;
}
bool CCompareManager::ShouldSaveCompareData(void)
{
	return umbSaveCompareData;
}
void CCompareManager::SetCompareDicomFields(bool flag, const char *zfName)
{
	umbCompareDicomFields = flag;
	if (umbCompareDicomFields && zfName)
		CDicomCompare::ReadConfig(zfName);
}
void CCompareManager::CompareSets(void)
{
	mnPairsCompared = 0;
	mnPairsDiffer = 0;
	//static CEventTracer EvTracer ("CompareSets");
	//CDynamicTimer DynTimer (&EvTracer);

	if (mpfLog)
	{
		fprintf (mpfLog, "<CompareSets>\n");
		fflush(mpfLog);
	}

    mbReady = false;
    if (!mpPosition)
        return;
    if (!mpFirstImage || !mpSecondImage)
        return;


	// Let all scorrers start
	StartScorers();
	
	CMyProgress *pProgress = NULL;
    CProgressCtrl progressCtrl;
    // Create a smooth child progress control.
	if (umpCompareDlg)
	{
	    progressCtrl.Create(WS_CHILD|WS_VISIBLE|PBS_SMOOTH, CRect(100,50,500,70), umpCompareDlg, 1);
		progressCtrl.SetRange((short)mpPosition->miFirst, (short)mpPosition->miLast);
	}
	else
		pProgress = new CMyProgress((short)mpPosition->miFirst, (short)mpPosition->miLast);

	int rangeMin = mRangeMin;
	int rangeMax = mRangeMax;
	if (mbUseCTBias)
	{
		if (mFirst.IsRescaleDefined())
		{
			rangeMin = (int)mFirst.Unscale((float)mRangeMin);
			rangeMax = (int)mFirst.Unscale((float)mRangeMax);
		}
		else
		{
			rangeMin -= mBias;
			rangeMax -= mBias;
		}
	}
	//int bias = 0;
	//if (mFirst.GetBias(bias))
	//{
	//	rangeMin -= bias;
	//	rangeMax -= bias;
	//}
			
	for (int iDiff = mFirst.StartLoopI(); iDiff >= 0; iDiff = mFirst.LoopNext())
    {
		mSecond.AdjustPosition(&mFirst);
		if (mpfLog)
		{
			fprintf (mpfLog, "<CompareSets> %d\n", iDiff);
			fflush(mpfLog);
		}
		bool bNoDiff = true;

		if (umbCompareDicomFields)
		{
			bool bOK = ComparePairDicomFields(iDiff);
			if (mpfLog)
			{
				fprintf (mpfLog, "<ComparePairDicomFields> bOK %s\n", bOK ? "Yes" : "No");
				fflush(mpfLog);
			}
			if (!bOK)
				break;
			continue;
		}

        if (!mFirst.UpdatePageData())
            break;
        if (!mSecond.UpdatePageData())
            break;
		mpFirstImage->CopyRasterFrom(mFirst.GetPageData());
		msFirstImage = mFirst.Name();
		mpSecondImage->CopyRasterFrom(mSecond.GetPageData());
		msSecondImage = mSecond.Name();

		if (mpfLog)
		{
			fprintf(mpfLog, "%d:\n", iDiff);
			fprintf(mpfLog, "%s\n", (const char*)msFirstImage);
			fprintf(mpfLog, "%s\n", (const char*)msSecondImage);
		}

		{
			//static CEventTracer EvTracer ("CComMan_Prep");
			//CDynamicTimer DynTimer (&EvTracer);

			if (!mbOnlyCheckEquality)
			{
				//static CEventTracer EvTracer ("ComputeMinMaxRange66");
				//CDynamicTimer DynTimer (&EvTracer);
				mpRange->ComputeMinMaxRange66(mpFirstImage);
				mpSmoother->Smooth(*mpSmoothRange, *mpRange);
			}

			if (mbUseRange)
			{
				//static CEventTracer EvTracer ("Clip");
				//CDynamicTimer DynTimer (&EvTracer);
				mpFirstImage->Clip(rangeMin,rangeMax);
				mpSecondImage->Clip(rangeMin,rangeMax);
				if (mpfLog)
					fprintf (mpfLog, "Range %d - %d\n", rangeMin,rangeMax);
			}

			if (mbUseRadius && mpRadiusImage)
			{
				//static CEventTracer EvTracer ("Mask Radius");
				//CDynamicTimer DynTimer (&EvTracer);
				mpFirstImage->MaskRadius(mpRadiusImage->GetPRadius(), mRadius);
				mpSecondImage->MaskRadius(mpRadiusImage->GetPRadius(), mRadius);
			}

			{
				//static CEventTracer EvTracer ("ComputeAbsDiff");
				//CDynamicTimer DynTimer (&EvTracer);
				mpAbsDiffImage->ComputeAbsDiff(mpFirstImage, mpSecondImage);
			}

			if (mFirst.IsDataOfType(DATA_TYPE_USHORT))
			{
				//static CEventTracer EvTracer ("ComputeDiff");
				//CDynamicTimer DynTimer (&EvTracer);
				mpDiffImage->ComputeDiff((CTValuesImage<unsigned short> *)mpFirstImage, 
					(CTValuesImage<unsigned short> *)mpSecondImage);
			}
			else if (mFirst.IsDataOfType(DATA_TYPE_SHORT))
			{
				//static CEventTracer EvTracer ("ComputeDiff");
				//CDynamicTimer DynTimer (&EvTracer);
				mpDiffImage->ComputeDiff((CTValuesImage<short> *)mpFirstImage, 
					(CTValuesImage<short> *)mpSecondImage);
			}
			else
			{
				if (pProgress)
					delete pProgress;
				CMyWindows::MessBox("<CCompareManager::CompareSets> Image Type Not Supported", "SW Error");
				return;
			}

			mnPairsCompared++;
			bNoDiff = mpDiffImage->IsAllZero();
			if (bNoDiff)
			{
				if (mpfLog)
					fprintf(mpfLog, "No Diff\n");
				if (mpResults)
					mpResults->OnNoDiff(mpDiffImage);
			}
			else
			{
				mnPairsDiffer++;
				double avg = mpDiffImage->Average();
				if (mpfLog)
					fprintf(mpfLog, "Diff Image Average %f\n", avg);
				if (mpResults)
					mpResults->InspectDiffImage(mpDiffImage);
			}

			if (!mbOnlyCheckEquality)
			{
				{
					//static CEventTracer EvTracer ("ComputeDirectedEdge");
					//CDynamicTimer DynTimer (&EvTracer);
					mpFirstEdgeImage->ComputeDirectedEdge(mpFirstImage,mpAuxImage1);
				}
				{
					//static CEventTracer EvTracer ("ComputeDirectedEdge2");
					//CDynamicTimer DynTimer (&EvTracer);
					mpSecondEdgeImage->ComputeDirectedEdge(mpSecondImage,mpAuxImage2);
				}
			}
			if (mpfLog && (umDebug & 0x20))
			{
				double average = mpAbsDiffImage->Average();
				fprintf (mpfLog, "AbsDiff Avg %.18f\n", average);
				fprintf (mpfLog, "Sum 1 %f\n", mpFirstImage->Sum());
				fprintf (mpfLog, "Sum 2 %f\n", mpSecondImage->Sum());
				if (average == 0)
					fprintf (mpfLog, "AVG ZERO\n");
			}
		}

        if (!ComparePair(iDiff))
		{
			if (mpfLog)
				fprintf(mpfLog, "<ComparePair(%d)> returned false --> break!\n\n", iDiff);
            break;
		}
		if (umpCompareDlg)
	        progressCtrl.SetPos(iDiff);
		else if (pProgress)
			pProgress->SetPos(iDiff);
    }
    mbReady = true;
    Print();

	// Let all scorrers end
	EndScorers();
	if (umpCompareDlg)
	    umpCompareDlg->OnScoresReady();
	if (mpfLog)
	{
		fprintf(mpfLog, "<CompareSets> Loop End\n\n");
		fflush(mpfLog);
	}

	//Creating a dir with Compare results in xls File
	// CreatXlsForCompare();
	SaveScorersToExcel();
	if (pProgress)
		delete pProgress;
}
bool CCompareManager::ComparePairDicomFields(int iImage)
{
	CMyDicom *pDicom1 = mFirst.GetDicomByIndex(iImage);
	if (!pDicom1)
		return false;
	CMyDicom *pDicom2 = mSecond.GetDicomByIndex(iImage);
	if (!pDicom2)
		return false;

	if (mpfLog)
	{
		fprintf (mpfLog, "<ComparePairDicomFields> call CompareVerification\n");
		fflush(mpfLog);
	}
	CDicomCompare dicomCompare(pDicom1, pDicom2);
	if (!dicomCompare.CompareVerification())
		mnPairsDiffer++;
	mnPairsCompared++;
	if (mpfLog)
	{
		fprintf (mpfLog, "<ComparePairDicomFields> after CompareVerification\n");
		fflush(mpfLog);
	}
	return true;
}
bool CCompareManager::ComparePair(int iImage)
{
	static CEventTracer EvTracer ("ComparePair");
	CDynamicTimer DynTimer (&EvTracer);

	PerformSegmentation();

    POSITION pos = mScorers.GetHeadPosition();
	while (pos)
    {
        CImageDiffScorerBase *pScorer = mScorers.GetNext(pos);
        pScorer->CompareImagePair(this, iImage);
    }
	if (mpSegmentation)
		mpSegmentation->Dump(umsCompareDataDir, msFirstImage);
    return true;
}
void CCompareManager::Print(void)
{
	if (umbCompareDicomFields)
	{
		if (mpfClientLog)
		{
			if (mnPairsCompared < 1)
				fprintf(mpfClientLog,"No pairs compared\n");
			else if (mnPairsDiffer > 0)
				fprintf(mpfClientLog,"%d / %d pairs differ\n", mnPairsDiffer, mnPairsCompared);
			else
				fprintf(mpfClientLog,"%d pairs verified\n", mnPairsCompared);
		}
		return;
	}

    CLogFile log("CCompareManager_Print");
    if (!log)
        return;

    POSITION pos = mScorers.GetHeadPosition();
    while (pos)
    {
        CImageDiffScorerBase *pScorer = mScorers.GetNext(pos);
        pScorer->Print(log.mpf);
		if (mpfClientLog)
		{
			fprintf(mpfClientLog, "%s: ", (const char*)pScorer->Name());
			if (pScorer->IsEmpty())
				fprintf(mpfClientLog,"No Difference Found\n");
			else
				fprintf(mpfClientLog,"%d Differences Found\n", pScorer->GetSize());
		}
    }
}
bool CCompareManager::WriteScorersHeaderToExcelFile(const char *zfName, bool bCases)
{
	CString sfName(umsCompareRootDir + zfName);
	if (!bCases && CFileName::Exist(sfName))
		return true;
	FILE *pfExcel = MyFOpen(sfName, "w");
	if (!pfExcel)
		return false;

	POSITION pos = mScorers.GetHeadPosition();
	while(pos)
	{
		CImageDiffScorerBase *pScorer = mScorers.GetNext(pos);
		fprintf (pfExcel, "%s\tSum\t", (const char*)pScorer->Name());
	}
	fprintf (pfExcel, "nImages\t");
	if (bCases)
		fprintf (pfExcel, "Path1\tPath2\n");
	else
		fprintf (pfExcel, "nCases\n");

	fclose(pfExcel);
	return true;
}
bool CCompareManager::SaveScorersSumToExcelFile(const char *zfName, bool bCases)
{
	if (umsCompareDataDir.IsEmpty() || umnScorers < 1)
		return false;

	CString sfName(umsCompareRootDir + zfName);

	FILE *pfSumScores = MyFOpen(sfName, "a");
	if (!pfSumScores)
		return false;

	for (int i = 0; i < umnScorers; i++)
	{
		fprintf (pfSumScores, "%.2f\t%.2f\t", umpaMax[i], umpaSum[i]);
	}
	fprintf (pfSumScores, "%d\t", umnImages);

	if (bCases)
		fprintf (pfSumScores, "%d cases\n", umnCases);
	else
	{
		fprintf (pfSumScores, "%d\t", umnCases);
		fprintf (pfSumScores, "%s\t", (const char*)umsDescription);

		CMyWindows::PrintLocalTime(pfSumScores);
		fprintf (pfSumScores, "\n");
	}
	fclose(pfSumScores);
	return true;
}
bool CCompareManager::SaveScorersSumToExcel(void)
{
	SaveScorersSumToExcelFile("ScoresPerCase.xls", true);
	SaveScorersSumToExcelFile("ScoresPerRun.xls", false);

	ReleaseStaticBuffers();
	return true;
}
bool CCompareManager::SaveScorersToExcel(void)
{
	if (umsCompareDataDir.IsEmpty())
		return false;

	if (mpfLog)
	{
		fprintf(mpfLog, "<SaveScorersToExcel> %s\n\n", (const char*)umsCompareDataDir);
		fflush(mpfLog);
	}

	if (umbStartNewSummary)
	{
		WriteScorersHeaderToExcelFile("ScoresPerCase.xls", true);
		WriteScorersHeaderToExcelFile("ScoresPerRun.xls", false);
	}
	CString sfName(umsCompareRootDir + "ScoresPerCase.xls");
	FILE *pfSumScores = MyFOpen(sfName, "a");

	int iScorer = 0;
	POSITION pos = mScorers.GetHeadPosition();
	while(pos)
	{
		CImageDiffScorerBase *pScorer = mScorers.GetNext(pos);
		pScorer->PrintExcelTable(umsCompareDataDir);
		pScorer->PrintSummaryLineToExcel(umsCompareRootDir,!umbStartNewSummary);
		float sum = pScorer->GetSum();
		float max = pScorer->GetMax();
		if (pfSumScores)
			fprintf (pfSumScores, "%.2f\t%.2f\t", max, sum);
		umpaSum[iScorer] += sum;
		if (max > umpaMax[iScorer])
			umpaMax[iScorer] = max;
		iScorer++;
	}
	umbStartNewSummary = false;
	if (pfSumScores)
	{
		int nImages = mSecond.GetNPages();
		fprintf (pfSumScores, "%d\t", nImages);
		fprintf (pfSumScores, "%s\t", (const char*)mFirst.GetPath());
		fprintf (pfSumScores, "%s\n", (const char*)mSecond.GetPath());
		fclose(pfSumScores);

		umnImages += nImages;
		umnCases++;
	}
	return true;
}
void CCompareManager::StartScorers(void)
{
	POSITION pos = mScorers.GetHeadPosition();
	while (pos)
	{
		CImageDiffScorerBase *pScorer = mScorers.GetNext(pos);
		pScorer->StartScoring();
	}
}
void CCompareManager::EndScorers(void)
{
	POSITION pos = mScorers.GetHeadPosition();
	while (pos)
	{
		CImageDiffScorerBase *pScorer = mScorers.GetNext(pos);
		pScorer->EndScoring();
	}
}
void CCompareManager::AddScorer(CImageDiffScorerBase * pScorer)
{
	mScorers.AddHead(pScorer);
}
void CCompareManager::PerformSegmentation(void)
{
	static CEventTracer EvTracer ("Segmentation");
	CDynamicTimer DynTimer (&EvTracer);

	if (!mpSegmentation)
		return;

	mpDiffImage->Dump();
	mpSegmentation->ComputeSegmentation(mpDiffImage, 3);

}
void CCompareManager::SetClientLog(FILE * pfLog)
{
	mpfClientLog = pfLog;
}
int CCompareManager::GetNDiffs(int *opnImagePairs)
{
	if (opnImagePairs)
		*opnImagePairs = mnPairsCompared;
	return mnPairsDiffer;
}
