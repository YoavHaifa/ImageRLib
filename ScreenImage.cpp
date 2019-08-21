// Author:  Ovidiu Cucu
// Website: http://www.codexpert.ro/

#include "StdAfx.h"
#include "ScreenImage.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\MyFileDialog.h"

/****************************************************************************************
 Function:   CScreenImage::CaptureRect
 Purpose:    captures a screen rectangle
 Parameters: rect: screen rectangle to be captured
 Return:     non-zero value if successful
****************************************************************************************/
BOOL CScreenImage::CaptureRect(const CRect& rect)
{
   // detach and destroy the old bitmap if any attached
   CImage::Destroy();
   
   // create a screen and a memory device context
   HDC hDCScreen = ::CreateDC(_T("DISPLAY"), NULL, NULL, NULL);
   HDC hDCMem = ::CreateCompatibleDC(hDCScreen);
   // create a compatible bitmap and select it in the memory DC
   HBITMAP hBitmap = 
      ::CreateCompatibleBitmap(hDCScreen, rect.Width(), rect.Height());
   HBITMAP hBmpOld = (HBITMAP)::SelectObject(hDCMem, hBitmap);

   // bit-blit from screen to memory device context
   // note: CAPTUREBLT flag is required to capture layered windows
   DWORD dwRop = SRCCOPY | CAPTUREBLT;
   BOOL bRet = ::BitBlt(hDCMem, 0, 0, rect.Width(), rect.Height(), 
                        hDCScreen, 
                        rect.left, rect.top, dwRop);
   // attach bitmap handle to this object
   Attach(hBitmap);

   // restore the memory DC and perform cleanup
   ::SelectObject(hDCMem, hBmpOld);
   ::DeleteDC(hDCMem);
   ::DeleteDC(hDCScreen);

   return bRet;
}

/****************************************************************************************
 Function:   CScreenImage::CaptureScreen
 Purpose:    captures the whole screen
 Parameters: none
 Return:     non-zero value if successful
****************************************************************************************/
BOOL CScreenImage::CaptureScreen()
{
   CRect rect(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
   return CaptureRect(rect);
}

/****************************************************************************************
 Function:   CScreenImage::CaptureWindow
 Purpose:    captures a window
 Parameters: hWnd - the window handle
 Return:     non-zero value if successful
****************************************************************************************/
BOOL CScreenImage::CaptureWindow(HWND hWnd)
{
   BOOL bRet = FALSE;
   if(::IsWindow(hWnd))
   {
      CRect rect;
      ::GetWindowRect(hWnd, rect);
      bRet = CaptureRect(rect);
   }
   return bRet;
}

//------------------------------------------------------------------------
// 
//------------------------------------------------------------------------

CScreenImageIF::CScreenImageIF(bool bReportError)
	: mbReportError(bReportError)
{
}
CScreenImageIF::~CScreenImageIF()
{
}
bool CScreenImageIF::CaptureWindow(HWND hWnd)
{
	bool bOK = true;
	try
	{
		mImage.CaptureWindow(hWnd);
	}
	catch (...)
	{
		if (mbReportError)
			CMyWindows::MessBox("<mImage.CaptureWindow> failed","SW Error");
		bOK = false;
	}
	return bOK;
}
bool CScreenImageIF::Save(const char *zfName)
{
	CString sfName(zfName);
	if (sfName.IsEmpty())
	{
		CMyFileDialog dlg(CMyFileDialog::FD_SAVE, "Saved File Name");
		dlg.SetFilter("Image File", "*.jpg;*.bmp");
		dlg.SetDefaultExtention("jpg");
		if (dlg.DoModal())
		{
			sfName = dlg.mSelectedFileName;
		}
		else
			return false;
	}

	HRESULT res = mImage.Save(sfName);
	if (res == S_OK)
		return true;
		 
	if (mbReportError)
	{
		CString s(_T("<CScreenImageIF::Save> Failed: "));
		s += sfName;
		CMyWindows::MessBox(s,"SW Error");
	}
	return false;
}

