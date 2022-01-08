#pragma once
#include "afxtempl.h"

class CPositionSync
{
public:
    void SignUp(class CPosition* pPos);
    void Syn(class CPosition* pUpdatedPos);
    void Bye(class CPosition* pPosToRemove);


private:
    CList<class CPosition *, class CPosition*> mList;

};

extern CPositionSync gPosSync;

