#include "StdAfx.h"
#include ".\namedobject.h"
//#include "Dependant.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\XMLParse.h"
#include <typeinfo>

unsigned long CNamedObject::umCreateId = 0;
unsigned long CNamedObject::umUpdteId = 0;
FILE *CNamedObject::umpfUpdatesLog = NULL;
CList<CNamedObject*,CNamedObject*> CNamedObject::umNamedObjectsList;
CNamedObject::CNamedObjectGlobalDeleter CNamedObject::umDeleter;
DWORD CNamedObject::umDebug = 0;

CNamedObject::CNamedObjectGlobalDeleter::CNamedObjectGlobalDeleter(void)
	: mbDoingGlobalDestruction(false)
{
}
CNamedObject::CNamedObjectGlobalDeleter::~CNamedObjectGlobalDeleter(void)
{
	/*
	mbDoingGlobalDestruction = true;
	if (CNamedObject::umpfUpdatesLog)
	{
		fprintf (CNamedObject::umpfUpdatesLog, "\n");
		int i = 0;
		POSITION pos = CNamedObject::umNamedObjectsList.GetHeadPosition();
		while (pos)
		{
			CNamedObject *p = CNamedObject::umNamedObjectsList.GetNext(pos);
			fprintf (CNamedObject::umpfUpdatesLog, "CNamedObjectGlobalDeleter %d: %s(%d) %p\n", 
				++i, (const char *)p->msName, p->mUId, p);
		}
		fprintf (CNamedObject::umpfUpdatesLog, "\n");
	}

	static int nErr = 0;
	while (!CNamedObject::umNamedObjectsList.IsEmpty())
	{
		int n = (int)CNamedObject::umNamedObjectsList.GetSize();
		CNamedObject *p = CNamedObject::umNamedObjectsList.GetHead();
		if (p->mUId < 0)
		{
			if (CNamedObject::umpfUpdatesLog)
			{
				fprintf (CNamedObject::umpfUpdatesLog, "\nCNamedObjectGlobalDeleter Bad Id: (%d) %p (n %d)\n", 
					p->mUId, p, n);
				fflush (CNamedObject::umpfUpdatesLog);
			}
			nErr++;
			CNamedObject::umNamedObjectsList.RemoveHead();
		}
		else
		{
			if (CNamedObject::umpfUpdatesLog)
			{
				fprintf (CNamedObject::umpfUpdatesLog, "\nCNamedObjectGlobalDeleter Destroy: %s(%d) %p (n %d)\n",
					(const char *)p->msName, p->mUId, p, n);
				fflush (CNamedObject::umpfUpdatesLog);
			}
			delete p;
		}
	}
	*/
}
bool CNamedObject::IsDoingGlobalDestruction(void)
{
	return umDeleter.mbDoingGlobalDestruction;
}
CNamedObject::CNamedObject(void)
: msName(_T(""))
, mUId(++umCreateId)
, miUpdate(0)
, mbDebug(false)
, mParseId(0)
, miLastDumpId(0)
, mDumpCount(0)
{
    OnCreate();
}
CNamedObject::CNamedObject(const char *zName)
: msName(zName)
, mUId(++umCreateId)
, miUpdate(0)
, mbDebug(false)
, mParseId(0)
, miLastDumpId(0)
, mDumpCount(0)
{
    OnCreate();
}
CNamedObject::CNamedObject(const char *zName, int i)
: msName(zName)
, mUId(++umCreateId)
, miUpdate(0)
, mbDebug(false)
, mParseId(0)
, miLastDumpId(0)
, mDumpCount(0)
{
	msName.Format("%s%d",zName,i);
    OnCreate();
}
CNamedObject::CNamedObject(CNamedObject &other)
: msName(other.msName)
, mUId(++umCreateId)
, miUpdate(0)
, mbDebug(other.mbDebug)
, mParseId(0)
, miLastDumpId(0)
, mDumpCount(0)
{
    OnCreate();
}
CNamedObject::CNamedObject(class CXMLParseNode *pXmlNode)
: msName(pXmlNode->GetFirstDeepString("name","parsed_name_not_found"))
, mUId(++umCreateId)
, miUpdate(0)
, mbDebug(false)
, mParseId(0)
, miLastDumpId(0)
, mDumpCount(0)
{
    OnCreate();
    SetParseId(pXmlNode);
}
CNamedObject::~CNamedObject(void)
{
    POSITION pos = umNamedObjectsList.Find(this);
    if (pos)
        umNamedObjectsList.RemoveAt(pos);
    if (umpfUpdatesLog)
    {
        fprintf (umpfUpdatesLog, "Destroy: %s(%d) %p (pos %p)\n", 
			(const char *)msName, mUId, this, pos);
        fflush (umpfUpdatesLog);
    }
}
void CNamedObject::OnCreate(void)
{
    if (!umpfUpdatesLog && umDebug)
        umpfUpdatesLog = CMyWindows::FOpenAppLogFile ("_Update");

    if (umpfUpdatesLog)
    {
        fprintf (umpfUpdatesLog, "\nCreate: %s(%d) %p\n", (const char *)msName, mUId, this);
        fflush (umpfUpdatesLog);
    }
	else
	{
		/*
		static FILE *pf = NULL;
		if (!pf)
			pf = CMyWIndows::FOpenLogFile("CNamedObject_OnCreate");
		if (pf)
		{
			fprintf (pf, "\nCreate: %s(%d) this %p\n", (const char *)msName, mUId, this);
			fflush (pf);
		}
		*/
	}
    umNamedObjectsList.AddTail(this);
}
bool CNamedObject::NameStartsWith(const char *zPrefix)
{
	size_t len = strlen(zPrefix);
	return strncmp(msName, zPrefix, len) == 0;
}
void CNamedObject::OnChange (void) 
{
    miUpdate = ++umUpdteId;
    if (umpfUpdatesLog)
        fprintf (umpfUpdatesLog, "%s(%d) -> %d\n", (const char *)msName, mUId, miUpdate);
}
CString CNamedObject::GetClass()
{
    CString sClass (typeid(*this).name());
    if (sClass.Left(6) == "class ")
        sClass = sClass.Right(sClass.GetLength() - 6);
    return sClass;
}
void CNamedObject::SaveState(CXMLDump & xmlDump)
{
    CXMLDumpScope graph("Object",xmlDump);

    CString sClass (GetClass());
    sClass.Replace('<','_');
    sClass.Replace('>','_');
    xmlDump.Write("class",sClass);
    xmlDump.Write("name",(const char *)msName);
    xmlDump.Write("id",mUId);
	if (umDebug)
		xmlDump.Write("i_update",(int)miUpdate);
    if (mParseId)
        xmlDump.Write("parsed_id",mParseId);

    if (miLastDumpId == xmlDump.mId)
        xmlDump.Write("dump_count", ++mDumpCount);
    else
    {
        mDumpCount = 0;
        miLastDumpId = xmlDump.mId;
    }
}
void CNamedObject::Print(FILE *pf)
{
	fprintf (pf, "<CNamedObject> class %s name %s\n", (const char*)GetClass(), (const char*)msName);
	fprintf (pf, "<CNamedObject> id %d miUpdate %d\n", mUId, miUpdate);
    if (mParseId)
		fprintf (pf, "<CNamedObject> mParseId %d\n", mParseId);
}
bool CNamedObject::SetDebug(int id)
{
    POSITION pos = umNamedObjectsList.GetHeadPosition();
    while (pos)
    {
        CNamedObject *p = umNamedObjectsList.GetNext(pos);
        if (p->mUId == id)
        {
            p->mbDebug = !p->mbDebug;
            return true;
        }
    }
    return false;
}
void CNamedObject::SetParseId(CXMLParseNode * pXmlNode)
{
    CXMLParseNode *pObject = pXmlNode->GetFirstDeep("Object");
	if (pObject)
	{
	    int id;
		if (pObject->GetValue("id", id))
			mParseId = id;
	}
}
CNamedObject * CNamedObject::GetParsed(CXMLParseNode * pXmlNode, const char *zName)
{
    int id;
    if (!pXmlNode->GetValue(zName, id))
        return NULL;
    return GetParsed(id);
}
CNamedObject * CNamedObject::GetParsed(CXMLParseNode * pXmlNode)
{
	if (!pXmlNode)
		return NULL;

    CXMLParseNode *pObject = pXmlNode->GetFirstDeep("Object");
    if (!pObject)
        return NULL;

    int dumpCount;
    if (!pObject->GetValue("dump_count", dumpCount))
        return NULL;

    int id;
    if (!pObject->GetValue("id", id))
        return NULL;
    return GetParsed(id);
}
CNamedObject * CNamedObject::GetParsed(int parsedId)
{
    POSITION pos = umNamedObjectsList.GetHeadPosition();
    while (pos)
    {
        CNamedObject *pObject = umNamedObjectsList.GetNext(pos);
        if (pObject->mParseId == parsedId)
            return pObject;
    }
    return NULL;
}
CNamedObject * CNamedObject::GetNamed(const char *zName)
{
    POSITION pos = umNamedObjectsList.GetHeadPosition();
    while (pos)
    {
        CNamedObject *pObject = umNamedObjectsList.GetNext(pos);
        if (pObject->msName == zName)
            return pObject;
    }
    return NULL;   
}
CNamedObject * CNamedObject::GetById(int id)
{
    POSITION pos = umNamedObjectsList.GetHeadPosition();
    while (pos)
    {
        CNamedObject *pObject = umNamedObjectsList.GetNext(pos);
        if (pObject->mUId == id)
            return pObject;
    }
    return NULL;   
}
CString CNamedObject::GetUniqueName(const char * zName)
{
    static int count = 0;
    count++;
    char zBuf[256];
    sprintf_s (zBuf, 256, "%s_th%d_%d", zName, GetCurrentThreadId(), count);
    return CString(zBuf);
}
