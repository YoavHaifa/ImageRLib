#pragma once
#include "NamedObject.h"

class AFX_EXT_CLASS CPosition :
    public CNamedObject
{
public:
    CPosition(const char *zName, CPosition *pInit = NULL);
    CPosition(class CXMLParseNode *pPositionXml);
    CPosition(CPosition &other);
    ~CPosition(void);

    int miFirst;
    int miLast;
    int miInitial;
    int miCurrent;
	int miDimension; // In multi dimensional space
	int mStep;
    bool mbLastChangeHorizontal;
	bool mbStayInLimits;
	bool mbJustChecking;
	FILE *mpfLog;

    void SetLeafRange(int iFirst, int iLast);
    virtual bool TryNext(void);
    virtual bool TryPrev(void);
    virtual bool Next(void);
    virtual bool Prev(void);
    virtual bool First(void);
    virtual bool Last(void);
    virtual bool LineLeft(void){return false;}
    virtual bool LineRight(void){return false;}
	void SetFirst(void); // Set current to be first
	void SetLast(void); // Set current to be last
	void SetFirst(int iNewFirst);
	void SetLast(int iNewLast);
	void SetNotLast();

    virtual bool UseSpecialGoto(void){return false;}
    virtual void OnViewGotopage(void){}

    virtual CString GetText(void);
    virtual int GetTextSize(void);
    virtual void SaveState(class CXMLDump & xmlDump);
    virtual void SetFromXml(class CXMLParseNode * pPositionXml);
    bool SetCurrent(int i);
    bool TrySetCurrent(int i);
    bool TrySetRelative(int iRelative);
    virtual void OnChange (void);

	void Print (FILE *pf);
	int GetNFiles(void);
	void SetNFiles(int n);

	void SetSpecial(void);
	void SetNextDim(CPosition *pNext){mpNextPos = pNext;}
	CPosition *GetNextDim(void){return mpNextPos;}
	static const int MAX_DIMENSIONS = 10;
	static UINT umaPositionMsg[MAX_DIMENSIONS];
	static int umaLastPositionSent[MAX_DIMENSIONS];
	static bool umbCyclicLeafing;

private:
	bool mbInitialized;
	bool mbSpecial;
	CPosition *mpNextPos; // For multi-dimension leafing
	int miSavedCurrentForLoop;
	int miSavedCurrent;
	bool mbFirstSeen;
	bool mbLastSeen;

	static inline bool umbBroadcast = false;
	static inline bool umbBroadcastToFile = false;
	static void PrintFirstImage(void);
	static void PrintLastImage(void);

public:
	static void SetBroadcast(void);
	static void SetBroadcastToFile(void);
	static void RegisterMessage(int iDimension);
	int GetCurrent(void){return miCurrent;}
	int GetNext(void){return miCurrent + mStep;}
	int GetCurrentRelative(void);
	int Relative2Index(int iRelative);
	int ClipAndSetCurrent(int iWanted);
	int GetMiddle(void);

	bool StartLoop(void);
	bool StartReverseLoop(void);
	bool EndLoop(void);
	bool LoopNext(int maxLevels = -1);
	bool LoopPrev(void);
	bool SetRelative(int iRelative);
	void SaveCurrentPosition(void);
	void RestoreSavedPosition(void);
	void InitForCheckRange(void);
	bool SelectSubset(int & oiFirst, int & oiLast, int & step);
	bool mbPropagate;
	bool mbSync;
	virtual bool AllowsSync();
};
