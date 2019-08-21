// MyImage.h : main header file for the MyImage DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CMyImageApp
// See MyImage.cpp for the implementation of this class
//

class CMyImageApp : public CWinApp
{
public:
	CMyImageApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
