#pragma once
#include "afxtempl.h"
#include "..\yUtils\ParametersControl.h"

class AFX_EXT_CLASS CSolution
{
public:
    typedef struct SParamInfo
    {
        float mValue;
        float mInitialValue;
        CString msName;
        int mnOptimizationSteps;
        int mnGoodOptimizationSteps;
        float mOptimizationDelta;
        CParamControlBase *mpPar;

        SParamInfo(CParamControlBase *pPar)
            : mpPar (pPar)
            , mValue(pPar->GetFloatDataValue())
            , msName(pPar->msName)
            , mnOptimizationSteps(0)
            , mnGoodOptimizationSteps(0)
            , mOptimizationDelta(0.0f)
        {
            mInitialValue = mValue;
        }
        void GetInitialValuesFromXml(const char *zName, class CXMLParseNode *pParamXml);
        void Update (CParamControlBase *pPar)
        {
            mValue = pPar->GetFloatDataValue();
            if (!mpPar)
                mpPar = pPar;
        }
        void Update (void)
        {
            if (!mpPar)
                mValue = mpPar->GetFloatDataValue();
        }
        void SaveState(class CXMLDump & xmlDump);

    }SParamInfo;

    CSolution(float score);
    CSolution(const char *zfName);
    ~CSolution(void);

protected:
    CList<SParamInfo*,SParamInfo*> mParamsInfo;
    float mScore;
    float mInitialScore;
    int mnOptimizationSteps;
    int mnGoodOptimizationSteps;
    bool mbTested;
    CParamControlBase *mpCurPar;
    SParamInfo *mpCurInfo;
    static int uNextId;

    SParamInfo *GetParamInfo(const char *zName);

public:
    void UpdateParamsValues(void);
    bool WasTested(void){return mbTested;}
    float GetScore(void) {return mScore;}
    float GetInitialScore(void) {return mInitialScore;}
    void OnNewTask(void);
    int miRandomRun;
    bool CheckForBetterScore(float score);
    void DeleteAllInfo(void);
    int miRandom;
    int miOptimized;
    void InitRanking(void);
    void Print(FILE * pf);
    void PrintHeaderLine(FILE * pf);
    void Activate(void);
    void StartOptimizingStep(void);
    bool OnOptStepEnd(float score);
    CString msName;
    void SaveState(void);
    int mId;
    float mPrevTaskScore;
    bool SaveAs(const char * zfName);
    void SaveState(const char * zName);
    bool OnManualTune(float score);
public:
	void SaveState(class CXMLDump & xmlDump);
	static class CParametersControl *umpParametersControl;
};
