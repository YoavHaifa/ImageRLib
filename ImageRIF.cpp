#include "StdAfx.h"
#include "ImageRIF.h"
#include "..\yUtils\\MyWindows.h"
#include "..\yUtils\\MyRegistry.h"
#include "..\yUtils\\PipeWriter.h"
#include "..\yUtils\\XMLDump.h"
#include "..\yUtils\\XMLParse.h"
#include "..\yUtils\MyDicom.h"
#include "DataRoi.h"
#include "FileNamePattern.h"
#include "GraphicElement.h"
#include "DataCoordinates.h"

// The last place ImageR is looked for (6 at the top of ImageRIF.h)
static const char* const uzDefaultImageR = "c:\\Program Files\\ImageR\\ImageR.exe";

int CImageRIF::umiPipe = 0;
int CImageRIF::umWantedMatrix = 0;
int CImageRIF::umWantedImagesInMatrixLine = 0;
bool CImageRIF::umbEbw = false;
bool CImageRIF::umbZoomDuplicate = false;
bool CImageRIF::umbDisable2DLeafing = false;
bool CImageRIF::umbKeepOpenAfterClientExit = false;
CString CImageRIF::umsCommandLineTail(_T(""));

CImageRIF::CImageRIF(HWND clientWindowHandle, HWND parentHandle, bool bQuiet, int x, int y)
: CImageRIFBase("ImageRIF")
, msViewerPath(uzDefaultImageR)
, msPipeName(_T(""))
, msDebugger(_T(""))
, mpPipeWrite(NULL)
, mpImageRWnd(NULL)
, mpPositionToUpdate(NULL)
, mpPositionToUpdate1(NULL)
, msMVStateFileName(_T(""))
, mpPositionIndex(NULL)
, mpPositionIndex2d(NULL)
, mpfLog(NULL)
, mParentHandle(parentHandle)
, mClientWindowHandle(clientWindowHandle)
{
	GetPath();

    umiPipe++;
    char zPipeName[128];
    sprintf_s (zPipeName, 128, "\\\\.\\pipe\\ir_pipe_%d", umiPipe);
    msPipeName = zPipeName;

	CString sCommandParams;
	CString sCommand;
	if (!msDebugger.IsEmpty())
	{
		sCommand = msDebugger;
		sCommandParams = msViewerPath;
	}
	else
	{
		sCommand = msViewerPath;
		sCommandParams += " -pipe ";
		sCommandParams += msPipeName;
		if (mParentHandle != NULL)
		{
			char zBuf[64];
			sprintf_s(zBuf, " -parent_handle %p", mParentHandle);
			sCommandParams += zBuf;
		}
		if (mClientWindowHandle != NULL)
		{
			char zBuf[64];
			sprintf_s(zBuf, " -client_handle %p", mClientWindowHandle);
			sCommandParams += zBuf;
		}
		if (bQuiet)
			sCommandParams += " -quiet";
		if (umbEbw)
			sCommandParams += " -ebw";
		if (umbZoomDuplicate)
		{
			sCommandParams += " -zoom_dup";
			umbZoomDuplicate = false;
		}
		if (umbDisable2DLeafing)
		{
			sCommandParams += " -disable_2d_leafing";
			umbDisable2DLeafing = false;
		}

		if (x || y)
		{
			char zBuf[64];
			sprintf_s(zBuf, " -screen_pos %d %d", x, y);
			sCommandParams += zBuf;
		}
		if (CFileNamePattern::GetMaxFields() > 1)
			sCommandParams += " -multi";
		if (umWantedMatrix)
		{
			sCommandParams += " -matrix ";
			char zBuf128[128];
			sprintf_s (zBuf128, 128, "%d", umWantedMatrix);
			sCommandParams += zBuf128;
		}
		if (umWantedImagesInMatrixLine)
		{
			sCommandParams += " -n_images_in_matrix_line ";
			char zBuf128[128];
			sprintf_s (zBuf128, 128, "%d", umWantedImagesInMatrixLine);
			sCommandParams += zBuf128;
			umWantedImagesInMatrixLine = 0;
		}
	}
	mImageRSaveDoneMsg = RegisterWindowMessage("ImageRSaveDone");
    mImageRCursorLocationMsg = RegisterWindowMessage("ImageRCursorLocation");
	mImageRLeftMouseUpMsg = RegisterWindowMessage("ImageRLeftMouseUp");
	mInitializationMsg = RegisterWindowMessage("ImageRInitilization");
    mImageRWindowMsg = RegisterWindowMessage("ImageRWindowMsg");
	mImageRKeyboardMsg = RegisterWindowMessage("ImageRKeyboardMsg");

	if (umbKeepOpenAfterClientExit)
		sCommandParams += " -keep_open";

	if (!umsCommandLineTail.IsEmpty())
	{
		sCommandParams += ' ';
		sCommandParams += umsCommandLineTail;
	}
	if (CMyWindows::CreateProcess(sCommand, sCommandParams))
    {
        mpPipeWrite = new CPipeWriter (msPipeName);
    }

#if !doesntWorkAnyway
	Sleep(200);
	GetImageRWnd();
#endif
}

CImageRIF::~CImageRIF(void)
{
    if (mpPipeWrite)
    {
        mpPipeWrite->WriteText("exit");
        delete mpPipeWrite;
    }
}
bool CImageRIF::FileOpen(const char * zfName)
{
    if (!mpPipeWrite)
        return false;

    mpPipeWrite->WriteText(zfName);
    mpPipeWrite->WriteText("display");
    return true;
}
bool CImageRIF::FileOpenColorer(const char * zfName)
{
    if (!mpPipeWrite)
        return false;

    mpPipeWrite->WriteText(zfName);
    mpPipeWrite->WriteText("display_colorer");
    return true;
}
void CImageRIF::SetSamePositionOnSameSeries(void)
{
    if (!mpPipeWrite)
        return;

    mpPipeWrite->WriteText("set_same_pos_on_same_series");
    return;
}
bool CImageRIF::FileReplaceAt(const char * zfName, int iPlace)
{
    if (!mpPipeWrite)
        return false;

	char zBuf[128];
	sprintf_s(zBuf, 128, "::at%d", iPlace);
    mpPipeWrite->WriteText(zBuf);

    mpPipeWrite->WriteText(zfName);

    mpPipeWrite->WriteText("replace");
    return true;
}
bool CImageRIF::FileOpenAtMiddle(const char * zfName)
{
    if (!mpPipeWrite)
        return false;

    mpPipeWrite->WriteText("::middle");
    mpPipeWrite->WriteText(zfName);
    mpPipeWrite->WriteText("display");
    return true;
}
bool CImageRIF::FileReplaceAtMiddle(const char * zfName, int iPlace)
{
    if (!mpPipeWrite)
        return false;

	char zBuf[128];
	sprintf_s(zBuf, 128, "::at%d", iPlace);
    mpPipeWrite->WriteText(zBuf);
    mpPipeWrite->WriteText("::middle");
    mpPipeWrite->WriteText(zfName);
    mpPipeWrite->WriteText("replace");
    return true;
}
bool CImageRIF::FileOpenAt(const char * zfName, int iPlace)
{
    if (!mpPipeWrite)
        return false;

	char zBuf[128];
	sprintf_s(zBuf, 128, "::at%d", iPlace);
    mpPipeWrite->WriteText(zBuf);

    mpPipeWrite->WriteText(zfName);

    mpPipeWrite->WriteText("display");
    return true;
}
void CImageRIF::Delete(CMyImage &myImage)
{
    if (!mpPipeWrite)
        return;
	if (!myImage.mbDisplayed)
		return;

	CString sName("::");
	sName += myImage.Name();
	mpPipeWrite->WriteText(sName);
    mpPipeWrite->WriteText("delete");
	myImage.mbDisplayed = false;
}
void CImageRIF::DisplayShared(CMyImage * pImage)
{
	if (!pImage->IsShared())
		return;

    if (!pImage->mbDisplayed)
    {
        CString sName ("Mem:");
        sName += pImage->msName;
        FileOpen(sName);
        pImage->mbDisplayed = true;
    }
    else
        Refresh();
}
void CImageRIF::SetColorMap(bool bOn, int iRectange)
{
	if (bOn)
		mpPipeWrite->WriteText("::On");
	else
		mpPipeWrite->WriteText("::Off");
    WriteNumber(iRectange);
    mpPipeWrite->WriteText("colormap");
}
void CImageRIF::DisplayColorMap(const char *zfName, int iRectange)
{
	mpPipeWrite->WriteText(zfName);
    WriteNumber(iRectange);
    mpPipeWrite->WriteText("colormap");
}
void CImageRIF::Bye(CDependant* pDependant)
{
	if (mpfLog)
		fprintf (mpfLog, "Bye from %p %s\n", pDependant, (const char*)pDependant->Name());
    POSITION pos = mGraphics.Find((CGraphicElement *)pDependant);
    if (pos)
	{
        mGraphics.RemoveAt(pos);
		if (mpfLog)
		{
			fprintf (mpfLog, "removing %p %s\n\n", pDependant, (const char*)pDependant->Name());
			fflush(mpfLog);
		}
	}
}
void CImageRIF::AddGraphicElementToWatch(CGraphicElement *pGE)
{
	mGraphics.AddTail(pGE);
	if (mpfLog)
		fprintf (mpfLog, "Add %p %s\n", pGE, (const char*)pGE->Name());
	pGE->AddDependant(this);
}
bool CImageRIF::DisplayGraphic(CGraphicElement *pGE)
{
    CString sPath (CMyWindows::GetLogDir("ImageRInput"));
    if (!CMyWindows::VerifyDirectory(sPath))
    {
        CMyWindows::MessBox("<CImageRIF::DisplayGraphic> Failed to create directory", sPath);
        return false;
    }

	if (pGE->GetSaveToXml())
	{
		pGE->RegisterSaveMsg();
		POSITION pos = mGraphics.Find(pGE);
		if (!pos)
			AddGraphicElementToWatch(pGE);
	}
	if (pGE->mbReportClientOnActivation)
	{
		pGE->RegisterActiveMsg();
		POSITION pos = mGraphics.Find(pGE);
		if (!pos)
			AddGraphicElementToWatch(pGE);
	}

    CString sFileName(sPath += "\\");
    sFileName += pGE->msName;
    {
        CXMLDump xmlDump (sFileName, "Graphic");
        pGE->SaveState(xmlDump);
        sFileName = xmlDump.msName;
    }
    mpPipeWrite->WriteText(sFileName);
    mpPipeWrite->WriteText("display");
    return true;
}
void CImageRIF::Refresh(void)
{
    mpPipeWrite->WriteText("update");
}
void CImageRIF::ForceRefreshAll(void)
{
    mpPipeWrite->WriteText("update_all");
}
void CImageRIF::ForceRefreshShared(void)
{
    mpPipeWrite->WriteText("update_shared");
}
void CImageRIF::DisablePaging(void)
{
    mpPipeWrite->WriteText("disable_paging");
}
void CImageRIF::EnablePaging(void)
{
    mpPipeWrite->WriteText("enable_paging");
}
void CImageRIF::SetCirs(const char *zNamePrefix)
{
	CString sMsg("-cirs ");
	sMsg += zNamePrefix;
    mpPipeWrite->WriteText(sMsg);
}
void CImageRIF::Freeze(void)
{
	static UINT imageRFreezeMsg = 0;
	if (!imageRFreezeMsg)
		imageRFreezeMsg = RegisterWindowMessage("ImageRFreeze");

	CMyWindows::PostMessageToServer(imageRFreezeMsg);
}
void CImageRIF::UnFreeze(void)
{
	static UINT imageRUnFreezeMsg = 0;
	if (!imageRUnFreezeMsg)
		imageRUnFreezeMsg = RegisterWindowMessage("ImageRUnFreeze");

	CMyWindows::PostMessageToServer(imageRUnFreezeMsg);
}
bool CImageRIF::SetViewerSaveMode(void)
{
	static UINT imageRSaveMsg = 0;
	if (!imageRSaveMsg)
		imageRSaveMsg = RegisterWindowMessage("ImageRSave");

	//PostMessage(HWND_BROADCAST, imageRSaveMsg, NULL, NULL);
	//HWND windowHandle = (mImageRWindowHandle != NULL)? mImageRWindowHandle : HWND_BROADCAST;
	//PostMessage(windowHandle, imageRSaveMsg, NULL, NULL);
	CMyWindows::PostMessageToServer(imageRSaveMsg);
	
	return true;
}
void CImageRIF::SetViewerBroadPos()
{
    mpPipeWrite->WriteText("broadcast_position");
}
void CImageRIF::SetViewerBroadPosToFile()
{
	mpPipeWrite->WriteText("broadcast_position_to_file");
}
void CImageRIF::AddMip(void)
{
    mpPipeWrite->WriteText("::Mip");
    mpPipeWrite->WriteText("display");
}

void CImageRIF::UpdateObject(int id)
{
    WriteNumber(id);
    mpPipeWrite->WriteText("update");
}


void CImageRIF::AddDiff(void)
{
    mpPipeWrite->WriteText("::Diff");
    mpPipeWrite->WriteText("display");
}

void CImageRIF::RemoveGraphics(const char * zName)
{
    WriteSpecialName(zName);
    mpPipeWrite->WriteText("remove_graphics");
}
void CImageRIF::RemoveGraphics(class CGraphicElement &ge)
{
	WriteSpecialName(ge.Name());
    mpPipeWrite->WriteText("remove_graphics");
}
void CImageRIF::DisableGraphics(const char * zName)
{
    WriteSpecialName(zName);
    mpPipeWrite->WriteText("disable_graphics");
}
void CImageRIF::EnableGraphics(const char * zName)
{
    WriteSpecialName(zName);
    mpPipeWrite->WriteText("enable_graphics");
}
void CImageRIF::SetPosition(const char * sDataName, int iImage)
{
    WriteSpecialName(sDataName);
    WriteNumber(iImage);
    mpPipeWrite->WriteText("set_position");
}
void CImageRIF::SetRelativePosition(const char * sDataName, int iImage)
{
    WriteSpecialName(sDataName);
    WriteNumber(iImage);
    mpPipeWrite->WriteText("set_relative_position");
}
void CImageRIF::SetPosition2d(const char * sDataName, int iDir, int iImage)
{
	if (!mpPipeWrite)
		return;
    WriteSpecialName(sDataName);
    WriteNumber(iDir);
    WriteNumber(iImage);
    mpPipeWrite->WriteText("set_position_2d");
}
void CImageRIF::SetDisplayCenter(const char * zDataName, CFloatCoordinates &dataCenterCoo)
{
    WriteSpecialName(zDataName);
    WriteNumber((int)dataCenterCoo.fx);
    WriteNumber((int)dataCenterCoo.fy);
    mpPipeWrite->WriteText("set_display_center");
}
void CImageRIF::SetAutoWindow(const char * zDataName, class CFloatCoordinates &dataCenterCoo)
{
    WriteSpecialName(zDataName);
    WriteNumber((int)dataCenterCoo.fx);
    WriteNumber((int)dataCenterCoo.fy);
    mpPipeWrite->WriteText("set_auto_window");
}
void CImageRIF::SetNewWindow(const char * zDataNameOrIndex)
{
    WriteSpecialName(zDataNameOrIndex);
    mpPipeWrite->WriteText("set_new_window");
}
void CImageRIF::SetFrame(const char * zDataName)
{
    WriteSpecialName(zDataName);
    mpPipeWrite->WriteText("set_frame");
}
void CImageRIF::SetCurrentDR(int iDR)
{
    WriteNumber(iDR);
    mpPipeWrite->WriteText("set_current_dr");
}
void CImageRIF::WriteSpecialName(const char * zName)
{
	if (!mpPipeWrite)
		return;

    CString sName(_T("::"));
    sName += zName;
    mpPipeWrite->WriteText(sName);
}
void CImageRIF::WriteNumber(int value)
{
	if (!mpPipeWrite)
		return;

    char zBuf[128];
    sprintf_s (zBuf, 128, "::%d", value);
    mpPipeWrite->WriteText(zBuf);
}
void CImageRIF::WriteNumber(float value)
{
	if (!mpPipeWrite)
		return;

    char zBuf[128];
    sprintf_s (zBuf, 128, "::%f", value);
    mpPipeWrite->WriteText(zBuf);
}
bool CImageRIF::GetGraphicMessage(UINT message, WPARAM wParam, LPARAM lParam, bool &obChange, CGraphicElement **ppGE)
{
	POSITION pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicElement *pGE = mGraphics.GetNext(pos);
		if (pGE->WaitsMsg(message, lParam))
		{
			CString sName(pGE->GetSaveName((int)wParam));
			sName += ".GraphicElement.xml";
			if (CFileName::Exist(sName))
			{
				//CLogFile log("GetGraphicMessage_ParseXML");
				//if (log)
				//{
				//	fprintf(log.mpf,"Name: %s\n", (const char*)sName);
				//}
				CXMLParse xmlParse (sName);
				CXMLParseNode *pRoot = xmlParse.GetRoot();
				if (pRoot)
				{
					obChange = pGE->InitFromXml(NULL, pRoot);
					if (obChange && ppGE)
						*ppGE = pGE;
					return true;
				}
			}
		}
	}
	return false;
}
bool CImageRIF::GetGraphicActiveMessage(UINT message, CGraphicElement **ppGE)
{
	POSITION pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicElement *pGE = mGraphics.GetNext(pos);
		if (pGE->WaitsActiveMsg(message))
		{
			*ppGE = pGE;
			return true;
		}
	}
	return false;
}
bool CImageRIF::GetPositionMessage(UINT message, WPARAM wParam, LPARAM /*lParam*/, bool &obChange)
{
	int iPosDim = -1;
	for (int iDim = 0; iDim < CPosition::MAX_DIMENSIONS; iDim++)
	{
		if (message == CPosition::umaPositionMsg[iDim])
		{
			iPosDim = iDim;
			break;
		}
	}

	if (iPosDim < 0)
		return false;

	CPosition *pPosition = NULL;
	int iWantedImage = (int)wParam;

	if (iPosDim == 0)
	{
		if (mpPositionIndex)
		{
			if (*mpPositionIndex != iWantedImage)
			{
				obChange = true;
				*mpPositionIndex = iWantedImage;
			}
			return true;
		}
		pPosition = mpPositionToUpdate;
	}
	else if (iPosDim == 1)
	{
		if (mpPositionIndex2d)
		{
			if (*mpPositionIndex2d != iWantedImage)
			{
				obChange = true;
				*mpPositionIndex2d = iWantedImage;
			}
			return true;
		}
		pPosition = mpPositionToUpdate1;
	}

	if (!pPosition)
		return false;

	int iCurrent = pPosition->miCurrent;
	if (iWantedImage != iCurrent)
	{
		pPosition->SetCurrent(iWantedImage);
		obChange = true;
	}
    return true;
}
bool CImageRIF::LogGraphicMessage(FILE *pf, UINT message, LPARAM lParam)
{
	POSITION pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicElement *pGE = mGraphics.GetNext(pos);
		if (pGE->WaitsMsg(message, lParam))
		{
			fprintf (pf, "  Save Done to %s", (const char*)pGE->Name());
			return true;
		}
	}
	return false;
}
bool CImageRIF::LogMessage(FILE *pf, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == mImageRSaveDoneMsg)
		fprintf (pf, "  mImageRSaveDoneMsg");
	else if (message == CPosition::umaPositionMsg[0])
		fprintf (pf, "  mImageRPositionMsg0");
	else if (message == CPosition::umaPositionMsg[1])
		fprintf (pf, "  mImageRPositionMsg1");
	else if (message == mImageRCursorLocationMsg)
		fprintf (pf, "  mImageRCursorLocationMsg");
	else if (message == mImageRLeftMouseUpMsg)
		fprintf (pf, "  mImageRLeftMouseUpMsg");
	else if (message == mImageRWindowMsg)
		fprintf (pf, "  mImageRWindowMsg");
	else if (message == mImageRKeyboardMsg)
		fprintf (pf, "  mImageRKeyboardMsg");
	else if (!LogGraphicMessage(pf, message, lParam))
		return false;

	if (wParam)
		fprintf (pf, "   wParam %5d", (int)wParam);
	if (lParam)
		fprintf (pf, "   lParam %5d", (int)lParam);
	fprintf (pf, "\n");
	return true;
}
void CImageRIF::Hide(void)
{
	if (GetImageRWnd())
		ShowWindow(mpImageRWnd->m_hWnd, SW_SHOWMINIMIZED);
		//SendMessage(mpImageRWnd->m_hWnd, 12345/*WM_HIDE*/, NULL, NULL);
}
void CImageRIF::Show(void)
{
	if (GetImageRWnd())
		ShowWindow(mpImageRWnd->m_hWnd, SW_SHOWNORMAL);
}
CWnd *CImageRIF::GetImageRWnd(void)
{
	if (!mpImageRWnd)
		mpImageRWnd = CWnd::FindWindow(NULL,"ImageRApp");
	if (mpImageRWnd)
		return mpImageRWnd;
	return NULL;
}
void CImageRIF::SetTopMost(int x, int y, bool bMove)
{
	if (!GetImageRWnd())
		return;

	if (bMove)
		mpImageRWnd->SetWindowPos(&CWnd::wndTopMost, x,y,0,0, SWP_NOSIZE);
	else
		mpImageRWnd->SetWindowPos(&CWnd::wndTopMost, 0,0,0,0, SWP_NOMOVE|SWP_NOSIZE);
		//ShowWindow(mpImageRWnd->m_hWnd, SW_SHOWMINIMIZED);
}
void CImageRIF::SetTop(int x, int y, bool bMove)
{
	if (!GetImageRWnd())
		return;

	if (bMove)
		mpImageRWnd->SetWindowPos(&CWnd::wndTop, x,y,0,0, SWP_NOSIZE);
	else
		mpImageRWnd->SetWindowPos(&CWnd::wndTop, 0,0,0,0, SWP_NOMOVE|SWP_NOSIZE);
		//ShowWindow(mpImageRWnd->m_hWnd, SW_SHOWMINIMIZED);
}
bool CImageRIF::FindUnderApplication(CString & osPath)
{
	const CString sAppPath(CMyWindows::GetApplicationPath());
	static const char* const uazDirs[] = { "ImageRBin", "ImageR", "ImageRDebug" };
	for (const char* zDir : uazDirs)
	{
		const CString sPath(sAppPath + zDir + "\\ImageR.exe");
		if (CFileName::Exist(sPath))
		{
			osPath = sPath;
			return true;
		}
	}
	return false;
}

bool CImageRIF::FindByRegistry(CMyRegistry & reg, CString & osPath)
{
	CString sPath;
	if (!reg || !reg.Get("ImageR", sPath) || sPath.IsEmpty() || !CFileName::Exist(sPath))
		return false;
	osPath = sPath;
	return true;
}

CString CImageRIF::FindImageR(void)
{
	CString sPath;
	if (FindUnderApplication(sPath))
		return sPath;
	CMyRegistry myReg("SOFTWARE\\ImageR", KEY_READ);
	if (FindByRegistry(myReg, sPath))
		return sPath;
	if (CFileName::Exist(uzDefaultImageR))
		return uzDefaultImageR;
	return "";
}

// msViewerPath: FindImageR(), or the default if none exists. True: under the application dir.
bool CImageRIF::GetPath(void)
{
	CString sAppPath(CMyWindows::GetApplicationPath());

    CMyRegistry myReg("SOFTWARE\\ImageR", KEY_READ);
    if (myReg)
	{
		CString sPath;
		if (FindByRegistry(myReg, sPath))
		{
			CMyRegistry myRegW("SOFTWARE\\ImageR", KEY_WRITE);
			myRegW.Set("Client",sAppPath);
		}
		int debug = 0;
		myReg.Get("Debug", debug);
		if (debug)
			mpfLog = CMyWindows::FOpenLogFile("ImageRIF");
		if (mpfLog)
		{
			for (int iDim = 0; iDim < CPosition::MAX_DIMENSIONS; iDim++)
				fprintf(mpfLog, "CPosition::umaPositionMsg[%d] = %d\n", iDim, CPosition::umaPositionMsg[iDim]);
		}

		bool bDebugger = false;
		myReg.Get("bDebugger", bDebugger);
		if (bDebugger)
			myReg.Get("Debugger", msDebugger);
	}

	const CString sFound(FindImageR());
	if (!sFound.IsEmpty())
		msViewerPath = sFound;
	CString sUnderApplication;
	return FindUnderApplication(sUnderApplication);
}

bool CImageRIF::GetSaveStateFileName(CString & sfName)
{
    static int saveIndex = 1;
    char zBuf[256];
    sprintf_s (zBuf, 256, "%s\\ImageRSave.%d.xml", (const char*)CMyWindows::GetLogDir("ImageR"), saveIndex);
	if (CFileName::Exist(zBuf))
	{
		msMVStateFileName = zBuf;
		sfName = zBuf;
		saveIndex++;
		return true;
	}
	return false;
}

void CImageRIF::SetVertical(void)
{
    if (mpPipeWrite)
		mpPipeWrite->WriteText("vertical");
}
void CImageRIF::SetPositionToUpdate(class CPosition *pPosition, bool bBroadcast)
{
	mpPositionToUpdate = pPosition;
	if (bBroadcast)
		SetViewerBroadPos();
	CPosition::RegisterMessage(0);
}
void CImageRIF::SetPositionToUpdate1(class CPosition *pPosition)
{
	mpPositionToUpdate1 = pPosition;
	CPosition::RegisterMessage(1);
	//SetViewerBroadPos();
}

void CImageRIF::SetNColumns(int nColumns)
{
    if (!mpPipeWrite)
		return;
    WriteNumber(nColumns);
	mpPipeWrite->WriteText("n_columns");
}

void CImageRIF::NextFileUseSpecialPos(void)
{
    if (!mpPipeWrite)
		return;
	static int count = 0;
	count++;
    WriteNumber(count);
	mpPipeWrite->WriteText("next_file_use_special_pos");
}

void CImageRIF::SetTitle(const char * zTitle)
{
	if (!mpPipeWrite)
		return;
	CString sTitle("::");
	sTitle += zTitle;
	mpPipeWrite->WriteText(sTitle);
	mpPipeWrite->WriteText("set_title");
}
void CImageRIF::SetIndicesToUpdatePosition2d(int &iPos, int&iPos2d)
{
	mpPositionIndex = &iPos;
	mpPositionIndex2d = &iPos2d;
	CPosition::RegisterMessage(0);
	CPosition::RegisterMessage(1);
}
void CImageRIF::SetNumberOfWantedImagesInMatrixLine(int nWantedImages)
{
	umWantedImagesInMatrixLine = nWantedImages;
}
void CImageRIF::SetImageRWindowHandle(HWND imageRWindowHandle)
{
	CMyWindows::SetServerWindowHandle(imageRWindowHandle);
}
void CImageRIF::SetEbwMode(void)
{
	umbEbw = true;
}
void CImageRIF::SetZoomDuplicate(void)
{
	umbZoomDuplicate = true;
}
void CImageRIF::Disable2DLeafing(void)
{
	umbDisable2DLeafing = true;
}
void CImageRIF::SetKeepOpenAfterClientExit(void)
{
	umbKeepOpenAfterClientExit = true;
}
HWND CImageRIF::GetImageRWindowHandle()
{
	return CMyWindows::GetServerWindowHandle();
}
void CImageRIF::SetWindow(int center, int width, int iRectange)
{
    if (!mpPipeWrite)
		return;
    WriteNumber(center);
    WriteNumber(width);
    WriteNumber(iRectange);
	mpPipeWrite->WriteText("set_window");
}
void CImageRIF::SetWindowRange(int minVal, int maxVal, int iRectange)
{
    if (!mpPipeWrite)
		return;
    WriteNumber(minVal);
    WriteNumber(maxVal);
    WriteNumber(iRectange);
	mpPipeWrite->WriteText("set_window_range");
}
void CImageRIF::AutoFocusWindow(int iRectange)
{
	SetWindow(0,-1,iRectange);
}
void CImageRIF::SetStatusText(const char *zText, int iField)
{
    if (!mpPipeWrite)
		return;
	WriteSpecialName(zText);
	WriteNumber(iField);
	mpPipeWrite->WriteText("set_status");
}
void CImageRIF::GetWindow(int iRectange)
{
    WriteNumber(iRectange);
	mpPipeWrite->WriteText("get_window");
}
void CImageRIF::SetCursorBroadcast(int iRectange)
{
    WriteNumber(iRectange);
	mpPipeWrite->WriteText("set_cursor_broadcast");
}
void CImageRIF::SetZoom(float zoomFactor)
{
    if (!mpPipeWrite)
		return;
    WriteNumber(zoomFactor);
	mpPipeWrite->WriteText("set_zoom");
}
void CImageRIF::DisablePaint()
{
    if (!mpPipeWrite)
		return;
	mpPipeWrite->WriteText("disable_paint");
}
void CImageRIF::EnablePaint()
{
    if (!mpPipeWrite)
		return;
	mpPipeWrite->WriteText("enable_paint");
}
void CImageRIF::DeleteAll(void)
{
    if (!mpPipeWrite)
		return;
	mpPipeWrite->WriteText("delete_all");
}

void CImageRIF::SetCommandLineTail(const char * zCommand)
{
	umsCommandLineTail = zCommand;
}
void CImageRIF::SetBroadcastLeftMouseUp()
{
    if (!mpPipeWrite)
		return;
	mpPipeWrite->WriteText("broadcast_left_mouse_up");
}
void CImageRIF::SaveState(const char* zfName)
{
	WriteSpecialName(zfName);
	mpPipeWrite->WriteText("save_state");
}
void CImageRIF::SetReplaceRoot(const char* zOrigRoot, // The data root when the state was saved
	const char* zNewRoot) // New data root for loading all data files
{
	mpPipeWrite->WriteText(zOrigRoot);
	mpPipeWrite->WriteText(zNewRoot);

	mpPipeWrite->WriteText("set_replace_root");
}
void CImageRIF::LoadStateAndReplace(const char* zfStateName, const char* zfReplaceName)
{
	mpPipeWrite->WriteText(zfReplaceName);
	mpPipeWrite->WriteText(zfStateName);

	mpPipeWrite->WriteText("load_state_and_replace");
}
void CImageRIF::LoadStateAndReplace2(const char* zfStateName, const char* zfReplaceName1, const char* zfReplaceName2)
{
	mpPipeWrite->WriteText(zfReplaceName1);
	mpPipeWrite->WriteText(zfReplaceName2);
	mpPipeWrite->WriteText(zfStateName);

	mpPipeWrite->WriteText("load_state_and_replace2");
}
