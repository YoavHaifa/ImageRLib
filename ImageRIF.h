//-------------------------------------------------------------
// ImageRIF.h
// ==========
// ImageR InterFace - for client applications that use ImageR
// 
// ImageR will be loaded according to the following order:
// 1) If under the application dir there is "ImageRBin\ImageR.exe"
// 2) If under the application dir there is "ImageR\ImageR.exe"
// 3) If under the application dir there is "ImageRDebug\ImageR.exe"
// 4) If in the application XML there is a value for "ImageR"
//		And it points to some file - this file will be loaded
// 5) If in the application registry there is a value for "ImageR"
//		And it points to some file - this file will be loaded
// 6) Finally, "c:\Program Files\ImageR\ImageR.exe"
//-------------------------------------------------------------

#pragma once

#include "afxtempl.h"
#include "TSharedImage.h"
#include "ImageRIFBase.h"

class AFX_EXT_CLASS CImageRIF : public CImageRIFBase
{
public:
    CImageRIF(HWND clientWindowHandle = 0, HWND parentWindowHandle = 0, bool bQuiet = false, int x = 0, int y = 0);
    virtual ~CImageRIF(void);

	// The ImageR.exe that CImageRIF() would start, by the order at the top of this file (it starts
	// nothing). Empty if none exists. The application dir: CMyWindows::GetApplicationPath().
	static CString FindImageR(void);

private:
	// ImageRBin, ImageR or ImageRDebug under the application dir (1-3 at the top of this file)
	static bool FindUnderApplication(CString & osPath);
	// The "ImageR" value of the application XML or the registry (4-5), if that file exists
	static bool FindByRegistry(class CMyRegistry & reg, CString & osPath);

    static int umiPipe;
    CString msViewerPath;
    CString msPipeName;
	CString msDebugger;

    class CPipeWriter *mpPipeWrite;

    CList<class CGraphicElement*,class CGraphicElement*> mGraphics;

	CWnd *mpImageRWnd;
	CWnd *GetImageRWnd(void);

	class CPosition *mpPositionToUpdate;
	class CPosition *mpPositionToUpdate1;
	int *mpPositionIndex;
	int *mpPositionIndex2d;
	HWND mParentHandle;
	HWND mClientWindowHandle;
	//HWND mImageRWindowHandle;
	static bool umbEbw;
	static bool umbZoomDuplicate;
	static bool umbDisable2DLeafing;
	static bool umbKeepOpenAfterClientExit;
	static CString umsCommandLineTail;

public:
    // Messages
    UINT mImageRSaveDoneMsg;
    UINT mImageRCursorLocationMsg;
    UINT mImageRLeftMouseUpMsg;
	UINT mInitializationMsg;
	UINT mImageRWindowMsg;
	UINT mImageRKeyboardMsg;

    // Instructions to the Viewer
    virtual bool FileOpen(const char * zfName);
    virtual bool FileOpenAt(const char * zfName, int iPlace); // First is 1 !!!
    virtual bool FileReplaceAt(const char * zfName, int iPlace); // First is 1 !!!
	// At the middle image, with the window of that image (an older ImageR: at the first image)
	bool FileOpenAtMiddle(const char * zfName);
	bool FileReplaceAtMiddle(const char * zfName, int iPlace); // First is 1 !!!
	bool FileOpenColorer(const char * zfName);
	void SetSamePositionOnSameSeries(void);

	void Delete(CMyImage &myImage);
    void DisplayShared(class CMyImage * pImage);
	void DisplayColorMap(const char *zfName,
		int iRectange = -1); // index of 1st rectangle is 0, -1 means default - current rectange
	void SetColorMap(bool flag, 
		int iRectange = -1); // index of 1st rectangle is 0, -1 means default - current rectange

    void AddGraphicElementToWatch(class CGraphicElement *pGE);
    virtual bool DisplayGraphic(class CGraphicElement *pGE);
    virtual void Refresh(void);
    virtual void ForceRefreshAll(void);
    virtual void ForceRefreshShared(void);
    virtual void DisablePaging(void);
    virtual void EnablePaging(void);

	virtual void Bye(CDependant *pObject);
    void SetCirs(const char *zNamePrefix);

    bool SetViewerSaveMode(void);
	void SetViewerBroadPos();
	void SetViewerBroadPosToFile();
	void AddMip(void);
    void UpdateObject(int id);
    virtual void AddDiff(void);
    void RemoveGraphics(const char * zName);
	void RemoveGraphics(class CGraphicElement &ge);
    void DisableGraphics(const char * zName);
    void EnableGraphics(const char * zName);
    virtual void SetPosition(const char * sDataName, int iImage);
    virtual void SetRelativePosition(const char * sDataName, int iImage);
    virtual void SetPosition2d(const char * sDataName, int iDir, int iImage);
    virtual void SetDisplayCenter(const char * zDataName, class CFloatCoordinates &dataCenterCoo);
    virtual void SetAutoWindow(const char * zDataName, class CFloatCoordinates &dataCenterCoo);

    virtual void SetNewWindow(const char * zDataNameOrIndex); 
		// SetNewWindow - Causes the specific data to use special window 
		// Can accept index instead of name, using "1" for the first display rectangle.

	void Freeze(void);
	void UnFreeze(void);
	virtual void DisablePaint(void);
	virtual void EnablePaint(void);
	virtual void DeleteAll(void);


    void WriteSpecialName(const char * zName);
    void WriteNumber(int value);
    void WriteNumber(float value);
	void SetFrame(const char* zDataName);
	void SetCurrentDR(int iDR);

	bool LogMessage(FILE *pf, UINT message, WPARAM wParam, LPARAM lParam);
	bool LogGraphicMessage(FILE *pf, UINT message, LPARAM lParam);
	bool GetGraphicMessage(UINT message, WPARAM wParam, LPARAM lParam, bool &obChange, CGraphicElement **ppGE = NULL);
	bool GetGraphicActiveMessage(UINT message, CGraphicElement **ppGE);
	bool GetPositionMessage(UINT message, WPARAM wParam, LPARAM lParam, bool &obChange);
	void Hide(void);
	void Show(void);
	void SetTopMost(int x = 0, int y = 0, bool bMove = false);
	void SetTop(int x = 0, int y = 0, bool bMove = false);
	bool GetPath(void);
	CString msMVStateFileName;

	bool GetSaveStateFileName(CString & sfName);
	void SetPositionToUpdate(class CPosition *pPosition, bool bBroadcast = true);
	void SetPositionToUpdate1(class CPosition *pPosition);
	static int umWantedMatrix;
	static int umWantedImagesInMatrixLine;

	void SetVertical(void); // Instruct ImageR to place images vertically - default is horizontally
	void SetNColumns(int nColumns); // Set number of images to be displayed in each row, 
						// Causing ImageR to show images vertically (if 1) or in a matrix.

	void NextFileUseSpecialPos(void);
	bool DisplayReconCenter(class CMyDicom *pDicom);
	void SetTitle(const char * zTitle);
	void SetIndicesToUpdatePosition2d(int &iPos, int&iPos2d);
	static void SetNumberOfWantedImagesInMatrixLine(int nWantedImages);
	FILE *mpfLog;

	void SetImageRWindowHandle(HWND imageRWindowHandle);
	HWND GetImageRWindowHandle();
	static void SetEbwMode(void);
	static void SetZoomDuplicate(void);
	static void Disable2DLeafing(void);
	// ImageR started after this call stays open when this program exits (-keep_open)
	static void SetKeepOpenAfterClientExit(void);

	void SetWindow(int center, int width, 
		int iRectange = -1); // index of 1st rectangle is 0, -1 means default - current rectange
	void SetWindowRange(int minVal, int maxVal,  // Define expected dynamic range
		int iRectange = -1); // index of 1st rectangle is 0, -1 means default - current rectange
	void AutoFocusWindow(int iRectange = -1);
	void GetWindow(int iRectange = -1); // -1 means default - current rectange
	void SetZoom(float zoomFactor);
	void SetStatusText(const char *zText, int iField); // Status bar fields are numbered 0-7
	void SetCursorBroadcast(int iRectange = -1); // -1 means default - current rectange
	static void SetCommandLineTail(const char * zCommand);
	void SetBroadcastLeftMouseUp();

	void SaveState(const char* zfName);

	// Special functions to load saved viewer state - with new data
	void SetReplaceRoot(const char* zOrigRoot, // The data root when the state was saved
		const char* zNewRoot); // New data root for loading all data files
	void LoadStateAndReplace(const char* zfStateName, // name of the saved ImageR state file
		const char* zfReplaceName); // New data directory to load in the first rectangle
	void LoadStateAndReplace2(const char* zfStateName, // name of the saved ImageR state file
		const char* zfReplaceName1, 
		const char* zfReplaceName2); // New data directory to load in the first rectangle

		
};
