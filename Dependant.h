#pragma once
#include "namedobject.h"

class AFX_EXT_CLASS CDependant :
    public CNamedObject
{
public:
    CDependant(const char *zName);
    CDependant(const char *zName, int i);
    CDependant(CDependant &other);
    CDependant(class CXMLParseNode *pDRXml);
    virtual ~CDependant(void);

    CList<CNamedObject*,CNamedObject*> mCheckList;

private:
    CList<CDependant*,CDependant*> mDependOnMeList;

public:
    void AddDependant (CDependant *pDependant);
    int RemoveDependant (CDependant *pDependant); // Return number of dependants

    void AddCheck (CNamedObject*pObject);
    void RemoveCheck (CNamedObject*pObject);

    virtual bool ShouldUpdate(void);
    virtual void Bye(CDependant* ) {};
        
    static void OnMousePrint(const char *zFunc, UINT nFlags, CPoint point);

    int GetNDependant(void);
	virtual void OnGraphicChange(class CGraphicElement * /*pGE */){}
};
