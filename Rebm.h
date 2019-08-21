#pragma once
#include "Dependant.h"

//  CRebm - Run Encoded Bit Map
//	===========================
//  Runs per line are kept always ordered by insertion policy.

class AFX_EXT_CLASS CRun
{
public:
	int miFirst;
	int mn;
	int miLine;
	//int mFlags; // Collection of ERunFlags
	CRun *mpNext;

	CRun(int iFirst, int n, int iLine)
		: miFirst(iFirst)
		, mn(n)
		, miLine(iLine)
		//, mFlags(0)
		, mpNext(NULL)
	{
	}

	void Print (FILE *pf);
};
class AFX_EXT_CLASS CLineRuns
{
public:
	CRun *mpFirst;
	CRun *mpLast;
	CRun * AddRun(int iFirst, int n, int iLine);
	void DeleteAllRuns(void);
	void Print (FILE *pf);
	void Set(bool *pLine);
	//template <typename T>
	//	void SetRebmLine(T *pLine, T value);
	void SetRebmLine(unsigned int *pLine, unsigned int value);
	void SetRebmLine(short *pLine, short value);
	void SetEdges(bool *pLine, CLineRuns *pPrev, CLineRuns *pNext);
	bool CheckRunFrom(int iCheck, int &n); // Return true id iCheck is in run
	void UpdateXRange(int & xMin, int & xMax);
};

class AFX_EXT_CLASS CRebm 
	: public CDependant
{
public:
	typedef enum ERunChecked
	{
		RUN_CHECKED_PREV_SLICE = 1,
		RUN_CHECKED_NEXT_SLICE = 2
	} ERunChecked;

	CRebm(int nLines, int nCols);
	virtual ~CRebm(void);
	void DeleteAllRuns(void);

	void Print(bool bIndexed = true, const char *zDesc = NULL);
	void AddRun(int iFirst, int n, int iLine);

	void SetEdges (class CBoolImagePointer boolImPtr);
	void SetFull (class CBoolImagePointer boolImPtr);
    virtual void SaveState(class CXMLDump & xmlDump);

	bool GetRect (CRect &rect);
	void InitRectangle(int left, int top, int right, int bottom);
	int GetFirstLine(void){return miFirstLine;}
	int GetLastLine(void){return miLastLine;}
	CLineRuns *mpLines;
    CList<CRun*,CRun*> *mpRunsToNext;
    CList<CRun*,CRun*> *mpRunsToPrev;
	int GetNRuns(void){return mnRuns;}
	bool IsEmpty(void){return mnRuns < 1;}
	static CList<CRun*,CRun*> *GetRunsToCheck(void);

private:
    static CList<CRun*,CRun*> umRunsToCheck;
	int mnLines;
	int mnCols;
	int miFirstLine;
	int miLastLine;
	int mnLinesAllocated;
	int mnRuns;

	bool allocate(int nLines);
};
