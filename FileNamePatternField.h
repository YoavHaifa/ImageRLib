#pragma once
#include "afxtempl.h"
#include "Position.h"

class AFX_EXT_CLASS CFileNamePatternField
	: public CNamedObject
{
public:
    CFileNamePatternField(void); // For files list
    CFileNamePatternField(const char *Name, int iStart, int iEnd, 
							int step, CFileNamePatternField *pNext, int iField);
	//CFileNamePatternField(class CXMLParseNode *pNode);
    virtual ~CFileNamePatternField(void);

	// Data Members
    CString msPostfix;
	int mnDigits;
	int mMinStep;
	int mMaxStep;
	bool mbLeadingZeros;
	bool mbLeadingBlanks;
    bool mbVerified; // Seen two at list
	bool mbChangingSpan;
	class CPosition *mpPosition;
	class CPosition *mpFieldSecondPosition;

	operator CString(void){return GetName();}
    int GetNFiles(void);
    void SaveState(class CXMLDump & xmlDump);
	int GetInitialImageIndex(void);
	CString GetPattern(void);
	virtual CString GetName(void);
	CString GetLastName(void);
	virtual bool IsList(void){return false;}
	virtual bool ContainsFile(const char * /*zName */){return false;}
	CPosition * GetPosition(void);
	CPosition * GetSecondPosition(void);
	void SetSecondPosition(CPosition *pPos, int nImagesToJump = 0);
	void Restore(void);
	void TryNext(void);
	void TryPrev(void);
	void OnChange(void);
	void SetFirst(void){if (mpPosition) mpPosition->SetFirst();}
	void SetLast(void){if (mpPosition) mpPosition->SetLast();}
	bool SetShorter(void);
	bool SetLonger(void);
	void Print (FILE *pf);
	void SetImagesMatrix(int nImagesInLine);
	bool UseSecondPosition(void);
	void UseFirstPosition(void){mbUseSecondPosition = false;}
	void SetNewPosition(void);

private:
	static int umiCreate;
	bool mbUseSecondPosition;
	int mnImagesInLine;

public:
	int miStart;
	bool HasSecondPosition(void);
	void AddPositionToData(class CMetaDataBase * pData);
};

//------------------------------------------------------------------------------------

class AFX_EXT_CLASS CFileNameListField
	: public CFileNamePatternField
{
public:
    CFileNameListField(const char *Name);
    virtual ~CFileNameListField(void);
    CList<CString*,CString*> mfNames;
	virtual CString GetName(void);
	virtual bool ContainsFile(const char *zName);
	virtual bool IsList(void){return true;}
    void SaveState(class CXMLDump & xmlDump);
	CString msfName;
}; 
