#include "StdAfx.h"
#include "DataVolume.h"
#include "Rebm.h"
#include "Position.h"
#include "MetaDataBase.h"
#include "DataCursor.h"

CDataVolume::CDataVolume(CMetaDataBase *pData, const char *zName)
: CDependant(zName)
, mpData(pData)
, mapRebms(NULL)
, mnLayers(0)
, mpPage(NULL)
, mpfLog(NULL)
, mnCols(pData->GetNCols())
, mnLines(pData->GetNLinesInPage())
, mbComputing(false)
, miFirstSlice(0)
, miLastSlice(0)
{
	mpfLog = CMyWindows::FOpenLogFile("CDataVolume");

	CPosition *pPosition = pData->GetPosition();
	if (!pPosition)
		return;

	mnLayers = pPosition->GetNFiles();
	mapRebms = new CRebm *[mnLayers];
	memset (mapRebms, 0, sizeof(mapRebms[0]) * mnLayers);

	/*
	int startX = 60;
	int startY = 90;
	int nFull = mnLayers / 3;
	for (int i = 0; i < nFull; i++)
	{
		mapRebms[i] = new CRebm(mnLines, mnCols);
		mapRebms[i]->InitRectangle(startX,startY, startX+20+i*2, startY+20+4*i);
	} */

	mpPage = mpData->CreatePage("DataVolPage");
}
CDataVolume::~CDataVolume(void)
{
	if (mapRebms)
	{
		for (int i = 0; i < mnLayers; i++)
		{
			if (mapRebms[i])
				delete mapRebms[i];
		}
		delete mapRebms;
	}
}
CRebm *CDataVolume::GetRebm(int iRelativeIndex)
{
	if (!mapRebms)
		return nullptr;
	if (iRelativeIndex < 0 || iRelativeIndex >= mnLayers)
		return nullptr;
	return mapRebms[iRelativeIndex];
}
CRebm &CDataVolume::GetRebmRef(int iRelativeIndex)
{
	if (!mapRebms)
	{
		CMyWindows::MessBox("!mapRebms", "GetRebmRef ERROR");
		exit(1);
	}
	if (iRelativeIndex < 0 || iRelativeIndex >= mnLayers)
	{
		CMyWindows::MessBox("Bad Index", "GetRebmRef ERROR");
		exit(1);
	}
	if (!mapRebms[iRelativeIndex])
	{
		mapRebms[iRelativeIndex] = new CRebm(mnLines, mnCols);
		if (iRelativeIndex > 0)
			mapRebms[iRelativeIndex]->mpRunsToPrev = new CList<CRun*,CRun*>;
		if (iRelativeIndex + 1 < mnLayers)
			mapRebms[iRelativeIndex]->mpRunsToNext = new CList<CRun*,CRun*>;
	}

	return *(mapRebms[iRelativeIndex]);
}
void CDataVolume::Init(class CDataCursor *pCursor)
{
	ClearAll();
	CPosition *pPosition = mpData->GetPosition();
	if (!pPosition)
		return;

	mbComputing = true;
	mSeed = *pCursor->GetFirstDataCoo();
	//mSeed.fx += 20.0f;
	miSeedSlice = pPosition->GetCurrent();
	int iCurrentRel = pPosition->GetCurrentRelative();
	mpData->GetPageDataByIndex(mpPage, miSeedSlice);
	if (mpfLog)
	{
		float value = mpPage->GetFloatValue((int)mSeed.fy, (int)mSeed.fx);
		fprintf (mpfLog, "<CDataVolume::Init> seed [x %f y %f] iCurrent %d rel %d value %f\n",
			mSeed.fx, mSeed.fy, miSeedSlice, iCurrentRel, value);
	}

	mpPage->FindEdgeNear(mSeed, mpfLog);
	if (mpfLog)
	{
		float value = mpPage->GetFloatValue((int)mSeed.fy, (int)mSeed.fx);
		fprintf (mpfLog, "<FindEdgeNear> seed [x %f y %f] value %f\n",
			mSeed.fx, mSeed.fy, value);
	}
	miFirstSlice = iCurrentRel;
	miLastSlice = iCurrentRel;

	mThreshold = mpPage->InitRebm(mSeed, GetRebmRef(iCurrentRel));

	// Expand volume to all other slices

	ExpandWave(true);
	int nWaves = 1;
	bool bForward = false;
	while (ExpandWave(bForward) && (nWaves < 100))
	{
		bForward = !bForward;
		nWaves++;
	}

	mbComputing = false;
}
bool CDataVolume::ExpandWave(bool bForward)
{
	bool bExpanded = false;
	int iFirstToCheck, iStep;
	if (bForward)
	{
		iFirstToCheck = miFirstSlice;
		iStep = 1;
	}
	else
	{
		iFirstToCheck = miLastSlice;
		iStep = -1;
	}
	if (mpfLog)
	{
		fprintf (mpfLog, "<ExpandWave> %s first %d step %d\n",
			bForward ? "FORWARD" : "BACKWARD", iFirstToCheck, iStep);
	}

	CPosition *pPosition = mpData->GetPosition();
	for (int iLayer = iFirstToCheck; iLayer >= 0 && iLayer < mnLayers; iLayer += iStep)
	{
		int iNextRelative = iLayer +  iStep;
		if (iNextRelative < 0 || iNextRelative >= mnLayers)
			break;

		CList<class CRun*,class CRun*> *pRuns = bForward ? 
			GetRebmRef(iLayer).mpRunsToNext : GetRebmRef(iLayer).mpRunsToPrev;
		if (pRuns && !pRuns->IsEmpty())
		{
			int iNextSlice = pPosition->miFirst + pPosition->mStep * iNextRelative;
			if (!mpData->GetPageDataByIndex(mpPage, iNextSlice))
				break;

			int nPrev = GetRebmRef(iNextRelative).GetNRuns();
			bool bNew = mpPage->ExpandRebm(GetRebmRef(iNextRelative), pRuns, mThreshold);
			if (bNew)
			{
				if (iNextRelative < miFirstSlice)
					miFirstSlice = iNextRelative;
				if (iNextRelative > miLastSlice)
					miLastSlice = iNextRelative;
				if (mpfLog)
				{
					fprintf (mpfLog, "<ExpandRebm> new for %4d (runs %4d --> %4d)\n", iNextRelative,
						nPrev, GetRebmRef(iNextRelative).GetNRuns());
				}
				bExpanded = true;
			}
		}
	}

	if (mpfLog)
	{
		fprintf (mpfLog, "<ExpandWave> return %s\n\n", bExpanded ? "TRUE" : "FALSE");
		fflush (mpfLog);
	}
	return bExpanded;
}
void CDataVolume::ClearAll(void)
{
	miFirstSlice = mnLayers;
	miLastSlice = -1;

	if (!mapRebms)
		return;

	for (int iLayer = 0; iLayer < mnLayers; iLayer++)
	{
		if (mapRebms[iLayer])
			mapRebms[iLayer]->DeleteAllRuns();
	}
}
