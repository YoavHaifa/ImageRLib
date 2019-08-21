#pragma once
#include "afxtempl.h"
#include "Position.h"
#include "FileNamePatternField.h"


class AFX_EXT_CLASS CFileNamePattern : public CNamedObject
{
public:
    CFileNamePattern(void);
    CFileNamePattern(const char *zfName, CMetaDataBase *pData);
    virtual ~CFileNamePattern(void);

    bool Init(/*const char *zPattern, int iInitial*/);

    CString GetName(void);
    CString GetLastName(void);

    operator CString(void);
	bool IsEmpty(void) {return mFields.IsEmpty() && msPrefix.IsEmpty();}
    void CreatePattern(const char * zfName);
	static void DisableFilesArray(void);
	static void DisableMultiLevelFilesArray(void);
	static void EnableMultiLevelFilesArray(int nFields, bool bCrossDir = true);
	static int GetMaxFields(void);
	static void SetNImagesInMatrixLine(int nImages);
	void SplitPosition(class CMetaDataBase *pData, int nImagesInGroup);
	static int umSpecialPosition;
	void SetNewPosition(void);
	static void SetDebug(DWORD debug);
	static void SetSingleFileMode(bool flag);
	static bool SetLookForDoubleLeaf(bool flag);
	static void SetAutoCorrect(bool flag);

private:
	CString msOriginalName;
	CString msLastExistingName;
	bool mbLastGetNameBounced;
	static bool umbGetNameRevertOnNonExisting;

	static DWORD umMaxFields;
	static DWORD umMaxStep;
	static DWORD umImagesInMatrixLine;
	static bool umbAllowDirectoryInPattern;
	static bool umbLookForDoubleLeaf;
	static bool umbSingleFileMode;

    bool TryStep(int step);

	void AddField(const char * zfName, int iStart, int iEnd, int iCurrent, int step, int iField);
	bool CheckNumericNameRangeValue(const CString &sPre, const CString &sPost,
                                          const char *zFormat, int iTry);
    void CheckNumericNameRange(const char * zfName, int iStart, int iEnd);
    void CreatePattern(const char * zfName, int maxFields);
	void ClearPattern(void);
	void AddListField(const char * zfName);

	// Data Members
    CList<class CFileNamePatternField*,class CFileNamePatternField*> mFields;
    static CList<class CFileNamePattern*,class CFileNamePattern*> umPatterns;

	class CFileNamePatternField* mpCurrentField;
    CString msPrefix;
	CPosition *mpPositionIfNoField;
	bool OnLineLeftRight(bool bNext);
    void CheckRange(void);
	bool mbMultiLeafInSameField;

public:
	static DWORD umDebug;
	static void ReadRegistry(void);
	int GetNPositions(void){return (int)mFields.GetSize();}
    bool VerifyName(int i);
    int GetNFiles(void);
    bool CheckForExtraPattern(void);

    void SaveState(class CXMLDump & xmlDump);
    bool Verify(bool mbAllowSingle = false);

    int GetStepAt(int iField);
    int GetLastAt(int iField);
    int GetCurrentAtPosition(int iField);
    bool SetPosition(int iField, int iPos);
    void SetCurrent(int iFile);
    void SetDir(int iDir);

	static bool TryNumericPattern(const char *zPattern);
    bool CreatePatternFromDatFile(const char * zfName);
	int GetNDirs(void);
	int Relative2AbsoluteDir(int iRelativeDir);
	bool IsMultiFile(void);
	int GetInitialImageIndex(void);
	CString GetPattern(void);
	CFileNamePatternField * GetField(int iField);
	CPosition * GetPosition(int iField = 0);
	CString GetFileNameOfPage(int iPage);
	bool TryNext(CFileNamePatternField * pField);
	bool TryPrev(CFileNamePatternField * pField);
	CString GetFormat(int nDigits, bool bLeadingZeros);
	static void SavePattern(CFileNamePattern * pPattern);
	static void ReleasePattern(CFileNamePattern * pPattern);
	static FILE *umpfLog;
	static int countConst;
	static void SetNextFileUseSpecialPos(int iPos);
	int mFieldIndexSubtract;
	void SetFieldIndexSubtract(int n){mFieldIndexSubtract = n;}
	void ConnectToPositions(CMetaDataBase * pData);
	bool IsList(void);
	bool ContainsFile(const char *zName);
	bool HasSeconPosition(void);
	CPosition * GetSeconPosition(void);
	void SetSeconPosition(CPosition *pPos);
	void SetPositionOfData(class CMetaDataBase * pData);
	CPosition * SetSecondLeafingIndex(void);
	void LookForDoubleLeaf(class CMetaDataBase *pData);
	static int umHorizontalLeafStep;
	void Print(FILE *pf);
};
