#pragma once
#include "Solution.h"

class AFX_EXT_CLASS CSolutions
{
public:
    CSolutions(void);
    ~CSolutions(void);

private:
    typedef enum EStepType
    {
        STEP_NONE,
        STEP_TRY_SAVED,
        STEP_TRY_REMOTE,
        STEP_RANDOM,
        STEP_OPT,
        STEP_LAST
    } EStepType;

    CList<CSolution*,CSolution*> mList;
    CList<CString*,CString*> mRemoteSolutionsList;
    static const int N_RANDOMS_TO_SAVE = 20;
    static const int N_OPTIMIZED_TO_SAVE = 25;
    CSolution* mpCurrent;
    EStepType meStepType;

    bool CheckNewRandom(float score);
    void Clean(void);
	CString GetMetaDir(void);

public:
    void SetRanking(void);
    void Print(const char *zName = NULL);
    void OnNewTask(void);
    void SelectNextStep(void);
    void OnStepEnd(float score);
    void SetBest(void);
    void SaveAllSolutions(void);
    void LoadSavedSolutions(void);
    CString msfNamePattern;
    bool mbAllTested;
    bool SelectUnTestedSolution(void);
    CString SetSolution(CString & sSet);
    void OnComputeEnd(float score);
    void SaveCurrent(float score);
    FILE *mpfLog;
private:
    bool mbOptimizeCurrentSolution;
public:
    void SetOptimizeCurrent(void);
    bool SaveCurrent(const char * zfName);
    bool Load(const char * zfName);
    bool OnManualTune(float score);
    CString msMetaDir;
    CString msCurDir;
    void SetCase(void);
    void PrepareListOfOtherSolutions(void);
    bool SelectRemoteSolution(void);
    void AddNewCurrentToList(void);
public:
	CString GetCurrentName(void);
public:
	void SaveCurrentToXml(class CXMLDump & xmlDump);
public:
	void UpdateParamsToCurrentSolution(void);

public:
	CString GetBestString(void);
public:
	float mBestScore;
};

extern CSolutions AFX_EXT_CLASS gSolutions;
