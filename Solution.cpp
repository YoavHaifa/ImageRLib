#include "StdAfx.h"
#include "Solution.h"
#include "Solutions.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\FileName.h"

int CSolution::uNextId = 0;
CParametersControl *CSolution::umpParametersControl = NULL;

void CSolution::SParamInfo::GetInitialValuesFromXml(const char *zName, class CXMLParseNode *pParamXml)
{
    msName = zName;
    CXMLParseNode *pValueNode = pParamXml->GetFirst("value");
    if (pValueNode)
        pValueNode->GetValue(mValue);
    mInitialValue = mValue;
}
void CSolution::SParamInfo::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope scope("param", xmlDump);
    xmlDump.Write("name", msName);
    xmlDump.Write("value",mValue);
    if (mInitialValue != mValue)
        xmlDump.Write("initial_value", mInitialValue);
    if (mnOptimizationSteps)
        xmlDump.Write("n_optimization_steps",mnOptimizationSteps);
    if (mnGoodOptimizationSteps)
        xmlDump.Write("n_good_optimization_steps",mnGoodOptimizationSteps);
}
//-------------------------------------------------------------------
//-------------------------------------------------------------------
CSolution::CSolution(float score)
: mbTested(false)
, miRandomRun(0)
, miRandom(-1)
, miOptimized(-1)
, mpCurPar(NULL)
, mpCurInfo(NULL)
, msName(_T(""))
, mId(++uNextId)
, mPrevTaskScore(0)
{
    OnNewTask();
    CheckForBetterScore(score);
}
CSolution::CSolution(const char *zfName)
: mbTested(false)
, miRandomRun(0)
, miRandom(-1)
, miOptimized(-1)
, mpCurPar(NULL)
, mpCurInfo(NULL)
, msName(_T(""))
, mId(++uNextId)
, mPrevTaskScore(0)
{
    OnNewTask();
    UpdateParamsValues();

    CXMLParse xmlParse (zfName);
    CXMLParseNode *pRoot = xmlParse.GetRoot();
    if (pRoot)
    {
        CXMLParseNode *pScoreXml = pRoot->GetFirst("score");
        if (pScoreXml)
            pScoreXml->GetValue(mPrevTaskScore);

        CXMLParseNode *pNameFirstNode = pRoot->GetFirst("name");
        if (pNameFirstNode)
			pNameFirstNode->GetValue(msName);

        CXMLParseNode *pParamXml = pRoot->GetFirst("param");
        while (pParamXml)
        {
            CXMLParseNode *pNameNode = pParamXml->GetFirst("name");
            if (pNameNode)
            {
                CString sName;
                pNameNode->GetValue(sName);
                SParamInfo *pInfo = GetParamInfo(sName);
                if (pInfo)
                    pInfo->GetInitialValuesFromXml(sName, pParamXml);
            }
            pParamXml = pRoot->GetNext("param", pParamXml);
        }
    }
}
CSolution::~CSolution(void)
{
    DeleteAllInfo();
}

void CSolution::OnNewTask(void)
{
	if (!umpParametersControl)
		umpParametersControl = CParametersControl::Get();

    if (mbTested)
        mPrevTaskScore = mScore;
    mScore = -1000.0f;
    mInitialScore = -1000.0f;
    mnOptimizationSteps = 0;
    mnGoodOptimizationSteps = 0;
    mbTested = false;
}

bool CSolution::CheckForBetterScore(float score)
{
    if (mbTested && mScore >= score)
        return false;

    if (!mbTested)
    {
        mbTested = true;
        mInitialScore = score;
    }
    mScore = score;
    UpdateParamsValues();
    return true;
}
void CSolution::UpdateParamsValues()
{
    POSITION pos = umpParametersControl->GetHeadPos();
    while (pos)
    {
        CParamControlBase *pParam = umpParametersControl->GetNext(pos);
        SParamInfo *pInfo = GetParamInfo(pParam->msName);
        if (!pInfo)
        {
            pInfo = new SParamInfo(pParam);
            mParamsInfo.AddTail(pInfo);
        }
        pInfo->Update(pParam);
    }
}
CSolution::SParamInfo *CSolution::GetParamInfo(const char *zName)
{
    POSITION pos = mParamsInfo.GetHeadPosition();
    while (pos)
    {
        SParamInfo *pInfo = mParamsInfo.GetNext(pos);
        if (pInfo->msName == zName)
            return pInfo;
    }
    return NULL;
}

void CSolution::DeleteAllInfo(void)
{
    while (!mParamsInfo.IsEmpty())
    {
        SParamInfo *pInfo = mParamsInfo.GetTail();
        delete pInfo;
        mParamsInfo.RemoveTail();
    }
}

void CSolution::InitRanking(void)
{
    miRandom = -1;
    miOptimized = -1;
}

void CSolution::Print(FILE * pf)
{
    fprintf (pf, "%d", mId);
    fprintf (pf, "\t%d", miOptimized+1);
    fprintf (pf, "\t%.3f", mScore);
    fprintf (pf, "\t%d", miRandom+1);
    fprintf (pf, "\t%.3f", mInitialScore);
    fprintf (pf, "\t%.3f", mPrevTaskScore);
    fprintf (pf, "\t%d\t%d", mnGoodOptimizationSteps, mnOptimizationSteps);

    POSITION pos = umpParametersControl->GetHeadPos();
    while (pos)
    {
        CParamControlBase *pParam = umpParametersControl->GetNext(pos);
        SParamInfo *pInfo = GetParamInfo(pParam->msName);
        if (pInfo)
            fprintf (pf, "\t%.2f", pInfo->mValue);
    }
    fprintf (pf, "\n");
}

void CSolution::PrintHeaderLine(FILE * pf)
{
    fprintf (pf, "Id\trank\tscore");
    fprintf (pf, "\tiRank\tiScore");
    fprintf (pf, "\tpScore");
    fprintf (pf, "\tngOpt\tnOpt");

    POSITION pos = umpParametersControl->GetHeadPos();
    while (pos)
    {
        CParamControlBase *pParam = umpParametersControl->GetNext(pos);
        fprintf (pf, "\t%s", (const char*)pParam->msName);
    }
    fprintf (pf, "\n");
}

void CSolution::Activate(void)
{
    POSITION pos = mParamsInfo.GetHeadPosition();
    while (pos)
    {
        SParamInfo *pInfo = mParamsInfo.GetNext(pos);
        umpParametersControl->SetValueFromFloat (pInfo->msName, pInfo->mValue);
    }
}

void CSolution::StartOptimizingStep(void)
{
    Activate();
    int iPar = rand() % (int)mParamsInfo.GetSize();
    POSITION pos = mParamsInfo.FindIndex(iPar);
    mpCurInfo = mParamsInfo.GetAt(pos);
    if (mbTested && mpCurInfo && mpCurInfo->mpPar)
    {
        mpCurPar = mpCurInfo->mpPar;
        mpCurPar->SetRandom();
    }
}

bool CSolution::OnOptStepEnd(float score)
{
    bool mbOptizing = mbTested;
    if (mbTested)
    {
        mnOptimizationSteps++;
        if (mpCurInfo)
            mpCurInfo->mnOptimizationSteps++;
    }

    if (CheckForBetterScore(score))
    {
        if (mbOptizing)
        {
            if (mpCurInfo)
                mpCurInfo->mnGoodOptimizationSteps++;
            mnGoodOptimizationSteps++;
        }
        SaveState();
        return true;
    }
    
    // Restore all parameters as before optimizing step
    if (mbOptizing)
        Activate();
    return false;
}
bool CSolution::OnManualTune(float score)
{
    if (CheckForBetterScore(score))
    {
        SaveState();
        return true;
    }
    return false;
}

void CSolution::SaveState(void)
{
    CString sName(gSolutions.msCurDir);
    if (msName.IsEmpty())
    {
        char zBuf[128];
        sprintf_s (zBuf, 128, "Sol_%03d", miOptimized);
        sName += zBuf;
    }
    else
        sName += msName;
    SaveState(sName);
}
void CSolution::SaveState(const char * zName)
{
    CXMLDump xmlDump(zName, "Solution");
    if (!xmlDump)
        return;

	SaveState(xmlDump);

}
bool CSolution::SaveAs(const char * zfName)
{
    CFileName fName(zfName);
    msName = fName.Private();
    SaveState(zfName);
    return true;
}

void CSolution::SaveState(class CXMLDump & xmlDump)
{
    xmlDump.Write("id", mId);
    if (!msName.IsEmpty())
        xmlDump.Write("name", msName);
    if (!mbTested)
        xmlDump.Write("b_tested", mbTested);

    xmlDump.Write("iOpt", miOptimized);
    xmlDump.Write("score", mScore);
    xmlDump.Write("iInitial", miRandom);
    if (mInitialScore != mScore)
        xmlDump.Write("initial_score", mInitialScore);
    if (mnOptimizationSteps)
        xmlDump.Write("n_opt", mnOptimizationSteps);
    if (mnGoodOptimizationSteps)
        xmlDump.Write("n_good_opt", mnGoodOptimizationSteps);
    xmlDump.Write("n_pars", (int)mParamsInfo.GetSize());

    POSITION pos = mParamsInfo.GetHeadPosition();
    while (pos)
    {
        SParamInfo *pInfo = mParamsInfo.GetNext(pos);
        pInfo->SaveState (xmlDump);
    }
}
