// Author:  Ovidiu Cucu
// Website: http://www.codexpert.ro/

#pragma once

#include <atlimage.h>

class CScreenImage : public CImage
{
public:
    BOOL CaptureRect(const CRect& rect) throw();
    BOOL CaptureScreen() throw();
    BOOL CaptureWindow(HWND hWnd) throw();
};

class AFX_EXT_CLASS CScreenImageIF
{
public:
	CScreenImageIF(bool bReportError = true);
	~CScreenImageIF();
	bool CaptureWindow(HWND hWnd);
	bool Save(const char *zfName = NULL);
		// If file name is not defined - opens dialog box
	bool mbReportError;

private:
	CScreenImage mImage;
};

