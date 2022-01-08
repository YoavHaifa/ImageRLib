#include "StdAfx.h"
#include "Dependant.h"
#include ".\dependant.h"

CDependant::CDependant(const char *zName)
: CNamedObject(zName)
{
}
CDependant::CDependant(const char *zName, int i)
: CNamedObject(zName, i)
{
}
CDependant::CDependant(CDependant &other)
: CNamedObject(other)
{
}
CDependant::CDependant(class CXMLParseNode *pDRXml)
: CNamedObject(pDRXml)
{
}
CDependant::~CDependant(void)
{
	if (IsDoingGlobalDestruction())
		return;

    POSITION pos = mDependOnMeList.GetHeadPosition();
    while (pos)
    {
        CDependant *pDependant = mDependOnMeList.GetNext(pos);
        pDependant->Bye(this);
    }
}
void CDependant::AddCheck (CNamedObject *pObject)
{
    if (pObject)
    {
        if (!mCheckList.Find(pObject))
            mCheckList.AddTail (pObject);
    }
}
void CDependant::AddDependant (CDependant *pDependant)
{
    if (pDependant)
        mDependOnMeList.AddTail(pDependant);
}
void CDependant::RemoveCheck (CNamedObject *pObject)
{
    POSITION pos = mCheckList.Find(pObject);
    if (pos)
        mCheckList.RemoveAt(pos);
}
int CDependant::RemoveDependant (CDependant *pDependant)
{
    POSITION pos = mDependOnMeList.Find(pDependant);
    if (pos)
        mDependOnMeList.RemoveAt(pos);
    return (int)mDependOnMeList.GetSize();
}
int CDependant::GetNDependant(void)
{
    return (int)mDependOnMeList.GetSize();
}

bool CDependant::ShouldUpdate(void)
{
    if (!miUpdate)
    {
        if (umpfUpdatesLog)
        {
            fprintf (umpfUpdatesLog, "Initialize --> %s(%d)\n", 
                (const char *)msName, mUId);
            fflush (umpfUpdatesLog);
        }
        return true;
    }

    POSITION pos = mCheckList.GetHeadPosition();
    while (pos)
    {
        CNamedObject *pObject = mCheckList.GetNext(pos);
        if (pObject->miUpdate > miUpdate || pObject->ShouldUpdate())
        {
            if (umpfUpdatesLog)
            {
                fprintf (umpfUpdatesLog, "%s(%d) %d --> %s(%d) %d\n", 
                    (const char *)pObject->msName, pObject->mUId, pObject->miUpdate,
                    (const char *)msName, mUId, miUpdate);
                fflush (umpfUpdatesLog);
            }
            return true;
        }
        if (umpfUpdatesLog && (umDebug & 0x20))
        {
            fprintf (umpfUpdatesLog, "%s(%d) %d <<< %s(%d) %d\n", 
                (const char *)pObject->msName, pObject->mUId, pObject->miUpdate,
                (const char *)msName, mUId, miUpdate);
            fflush (umpfUpdatesLog);
        }
    }
    return false;
}
void CDependant::OnMousePrint(const char *zFunc, UINT nFlags, CPoint point)
{
    if (!umpfUpdatesLog)
        return;
    fprintf (umpfUpdatesLog, "\n<%s> [%d,%d]", zFunc, point.x, point.y);
    if (nFlags & MK_LBUTTON)
        fprintf (umpfUpdatesLog, " MK_LEFT");
    if (nFlags & MK_RBUTTON)
        fprintf(umpfUpdatesLog, " MK_RIGHT");
    if (nFlags & MK_MBUTTON)
        fprintf(umpfUpdatesLog, " MK_MIDDLE");
    if (nFlags & MK_CONTROL)
        fprintf (umpfUpdatesLog, " MK_CTRL");
    if (nFlags & MK_SHIFT)
        fprintf (umpfUpdatesLog, " MK_SHIFT");
    fprintf (umpfUpdatesLog, "\n");
    fflush (umpfUpdatesLog);
}
