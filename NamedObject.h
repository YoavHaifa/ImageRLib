#pragma once
#include "afxtempl.h"

class AFX_EXT_CLASS CNamedObject
{
public:
    CNamedObject(void);
    CNamedObject(const char *zName);
    CNamedObject(const char *zName, int i);
    CNamedObject(CNamedObject &other);
    CNamedObject(class CXMLParseNode *pDRXml);
    virtual ~CNamedObject(void);

	class CNamedObjectGlobalDeleter
	{
	public:
		CNamedObjectGlobalDeleter(void);
		~CNamedObjectGlobalDeleter(void);
		bool mbDoingGlobalDestruction;
	};

	static CNamedObjectGlobalDeleter umDeleter;
    static CList<CNamedObject*,CNamedObject*> umNamedObjectsList;
	static bool IsDoingGlobalDestruction(void);

    virtual void OnChange (void);
    CString Name(void) {return msName;}
    bool NameStartsWith(const char *zPrefix);
    virtual bool Is(const char *zName){return msName == zName;}
    virtual bool IsMetaData(void){return false;}
	virtual bool IsMultiFile() {return false;}

    CString msName;
    int mUId;
    unsigned long miUpdate;
    static unsigned long umCreateId;
    static unsigned long umUpdteId;
    static FILE *umpfUpdatesLog;
	static DWORD umDebug;
    void OnCreate(void);
    virtual bool UpdateYourself(void){return false;}
    virtual bool ShouldUpdate(void){return false;}
    virtual class CMetaData *GetMetaData(void) {return NULL;}

    CString GetClass();
    virtual void SaveState(class CXMLDump & xmlDump);
    bool mbDebug;
    static bool SetDebug(int id);
    int mParseId;
    void SetParseId(class CXMLParseNode * pXmlNode);
    static CNamedObject * GetParsed(class CXMLParseNode * pXmlNode);
    static CNamedObject * GetParsed(class CXMLParseNode * pXmlNode, const char *zName);
    static CNamedObject * GetParsed(int parsedId);

    static CNamedObject * GetNamed(const char *zName);
    static CNamedObject * GetById(int id);
    int miLastDumpId;
    int mDumpCount;
    static CString GetUniqueName(const char * zName);
	virtual void Print(FILE *pf);
};
