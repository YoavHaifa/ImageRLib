#include "StdAfx.h"
#include "GraphicElement.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\MyRegistry.h"
#include "..\yUtils\NameGetDialog.h"
#include "..\yUtils\CsvFile.h"
#include "Position.h"
#include "MetaDataBase.h"

bool CGraphicElement::umbShowMeasurementsInMm = true;
COLORREF CGraphicElement::umDefaultColor = 0xff00ff; // Purple
bool CGraphicElement::umbDisplayStatisticsDefault = false;
int CGraphicElement::umDebug = 0;
CList<CGraphicElement*,CGraphicElement*> CGraphicElement::umToSaveList;
unsigned int CGraphicElement::umGraphicId = 0;

//------------------------------------------------------------------------------------------
CGraphicElementOnDRBase::CGraphicElementOnDRBase(const char *zName)
	: CDependant(zName)
	, miDisp(0)
{
}
CGraphicElementOnDRBase::~CGraphicElementOnDRBase(void)
{
}
void CGraphicElementOnDRBase::PrintExcelHeader(FILE *pf)
{
	fprintf(pf,"Null\t");
}
void CGraphicElementOnDRBase::PrintCsvHeader(CCsvFile &csv)
{
	csv.PrintCell("Null");
}
void CGraphicElementOnDRBase::PrintValue2Excel(FILE *pf, int /*iLine*/, int /*iCol*/)
{
	fprintf(pf,"??\t");
}
void CGraphicElementOnDRBase::PrintValue2Csv(CCsvFile &csv, int /*iLine*/, int /*iCol*/)
{
	csv.PrintCell("??");
}
CMetaDataBase *CGraphicElementOnDRBase::GetData()
{
	return NULL;
}
bool CGraphicElementOnDRBase::GetStatOrDataDependantText(CString &)
{
	return false;
}
//------------------------------------------------------------------------------------------


CGraphicElement::CGraphicElement(CPosition *pPosition, const char *zName, COLORREF color)
: CDependant (zName ? zName : "GE")
, mpDataPosition(pPosition)
, mGraphicId(++umGraphicId)
, mGraphicIdClient(mGraphicId)
, mColor (color)
, mnSeenPoints(0)
, mbDisplayNonActiveCursors(false)
, mbActive(false)
, mbValid(true)
, mbDisplayStatisticsOnStatusBar(false)
, mbLockedToPosition(false)
, miPosition(0)
, miPosition2d(-1)
, mbConnectPoints(true)
, mbConnectLastAndFirst(false)
, mbDisplayInactivePoints(false)
, mpDisplayGE(NULL)
, mbDeleteOnDataEclipse(false)
, mbDisplayOnAll(false)
, mbDisplayInSelectedPosition(false)
, mbChangedByUser(false)
, mbSaveToXml(false)
, mOnSaveMsg(0)
, mOnActiveMsg(0)
, miNextSaveFile(0)
, mnSaveFiles(0)
, msText(_T(""))
, miTextPoint(0)
, mbTextOnlyWhileActive(false)
, mbSelectable(true)
, mbReportClientOnActivation(false)
, miWantedContextMenu(GRAPHIC_CONTEXT_MENU)
, mbDisableDrag(false)
, mbNameToText(false)
, mpReportOnChange(NULL)
, mpUpdateAgent(NULL)
, mbConnectPointsPairs(false)
, mbDisplayStatisticsAsText(umbDisplayStatisticsDefault)
, mpfLog(NULL)
, mpOriginalData(NULL)
, mbDisplayOnlyIfPointsInDispRect(false)
, mbContour(false)
, miUpdateSaved(0)
, mListId(0)
, mbFreezed(false)
{
	if (CMyWindows::ApplicationNameDefined())
	{
		CString sReg(CMyWindows::GetApplicationRegistryName());
		sReg += "\\";
		sReg += msName;
		CMyRegistry myReg(sReg, KEY_READ);
		if (myReg)
		{
			myReg.Get("Color", mColor);
		}
	}
	OnConstruct();
}
CGraphicElement::CGraphicElement(class CMyImage *pImage, CXMLParseNode *pGEXml)
: CDependant (pGEXml)
, mColor (umDefaultColor)
, mGraphicId(++umGraphicId)
, mGraphicIdClient(mGraphicId)
, mpDataPosition(NULL)
, mbActive(false)
, mbValid(true)
, mbDisplayStatisticsOnStatusBar(false)
, mbLockedToPosition(false)
, miPosition(0)
, miPosition2d(-1)
, mbConnectPoints(true)
, mbConnectLastAndFirst(false)
, mbDisplayInactivePoints(false)
, mpDisplayGE(NULL)
, mbDeleteOnDataEclipse(false)
, mbDisplayOnAll(false)
, mbDisplayInSelectedPosition(false)
, mbChangedByUser(false)
, mbSaveToXml(false)
, mOnSaveMsg(0)
, mOnActiveMsg(0)
, miNextSaveFile(0)
, mnSaveFiles(0)
, msText(_T(""))
, miTextPoint(0)
, mbTextOnlyWhileActive(false)
, mbSelectable(true)
, mbReportClientOnActivation(false)
, miWantedContextMenu(GRAPHIC_CONTEXT_MENU)
, mbDisableDrag(false)
, mbNameToText(false)
, mpReportOnChange(NULL)
, mpUpdateAgent(NULL)
, mbConnectPointsPairs(false)
, mbDisplayStatisticsAsText(umbDisplayStatisticsDefault)
, mpfLog(NULL)
, mpOriginalData(NULL)
, mbDisplayOnlyIfPointsInDispRect(false)
, mbContour(false)
, miUpdateSaved(0)
, mListId(0)
, mbFreezed(false)
{
	if (pGEXml->msName != "Graphic")
	{
		CXMLParseNode *pRealGEXml = pGEXml->GetFirstDeep("Graphic");
		if (pRealGEXml)
			pGEXml = pRealGEXml;
	}

    pGEXml->GetColor (mColor);

    int positionId;
    if (pGEXml->GetValue("data_position_id", positionId))
        mpDataPosition = (CPosition *)CNamedObject::GetParsed(positionId);


	pGEXml->GetValue("valid", mbValid);

    pGEXml->GetValue("connect_points", mbConnectPoints);
    pGEXml->GetValue("connect_points_pairs", mbConnectPointsPairs);
    pGEXml->GetValue("connect_ends", mbConnectLastAndFirst);
	pGEXml->GetValue("display_points", mbDisplayInactivePoints);
	pGEXml->GetValue("freezed", mbFreezed);
	pGEXml->GetValue("delete_on_data_eclipse", mbDeleteOnDataEclipse);
	pGEXml->GetValue("save_to_xml", mbSaveToXml);
	pGEXml->GetValue("report_client_on_activation", mbReportClientOnActivation);
	pGEXml->GetValue("b_selectable", mbSelectable);
	pGEXml->GetValue("context_menu", miWantedContextMenu);
	pGEXml->GetValue("b_disable_drag", mbDisableDrag);
	pGEXml->GetValue("b_display_statistics", mbDisplayStatisticsAsText);
	pGEXml->GetValue("i_text_point", miTextPoint);


	// Text
	pGEXml->GetValue("text", msText);
	pGEXml->GetValue("i_text_point", miTextPoint);
	pGEXml->GetValue("b_text_only_while_active", mbTextOnlyWhileActive);

	if (mbSaveToXml)
	{
		mnSaveFiles = 32;
		miNextSaveFile = 0;
		RegisterSaveMsg();
	}
	if (mbReportClientOnActivation)
		RegisterActiveMsg();

    InitFromXml(pImage, pGEXml);
	OnConstruct();
}
CGraphicElement::CGraphicElement(CGraphicElement &other)
: CDependant (other.msName)
, mColor (other.mColor)
, mGraphicId(++umGraphicId)
, mGraphicIdClient(mGraphicId)
, mpDataPosition(other.mpDataPosition)
, mbActive(false)
, mbValid(true)
, mbDisplayStatisticsOnStatusBar(false)
, mbLockedToPosition(other.mbLockedToPosition)
, miPosition(other.miPosition)
, miPosition2d(other.miPosition2d)
, mbConnectPoints(other.mbConnectPoints)
, mbConnectPointsPairs(other.mbConnectPointsPairs)
, mbConnectLastAndFirst(other.mbConnectLastAndFirst)
, mbDisplayInactivePoints(other.mbDisplayInactivePoints)
, mpDisplayGE(NULL)
, mbDeleteOnDataEclipse(other.mbDeleteOnDataEclipse)
, mbDisplayOnAll(false)
, mbDisplayInSelectedPosition(false)
, mbChangedByUser(false)
, mbSaveToXml(false)
, mOnSaveMsg(0)
, mOnActiveMsg(0)
, miNextSaveFile(0)
, mnSaveFiles(0)
, msText(other.msText)
, miTextPoint(other.miTextPoint)
, mbTextOnlyWhileActive(other.mbTextOnlyWhileActive)
, mbSelectable(other.mbSelectable)
, mbReportClientOnActivation(other.mbReportClientOnActivation)
, miWantedContextMenu(other.miWantedContextMenu)
, mbDisableDrag(false)
, mbNameToText(false)
, mpReportOnChange(NULL)
, mpUpdateAgent(NULL)
, mbDisplayStatisticsAsText(umbDisplayStatisticsDefault)
, mpfLog(NULL)
, mpOriginalData(NULL)
, mbDisplayOnlyIfPointsInDispRect(false)
, mbContour(false)
, miUpdateSaved(0)
, mListId(0)
, mbFreezed(false)
{
    POSITION pos = other.mDataPoints.GetHeadPosition();
    while (pos)
    {
        CDataCoordinates *pPoint = new CDataCoordinates (*other.mDataPoints.GetNext(pos));
        mDataPoints.AddTail(pPoint);
    }
	OnConstruct();
}
CGraphicElement::~CGraphicElement(void)
{
	if (mpfLog)
	{
		fprintf(mpfLog,"\n<~CGraphicElement> %s n points %d\n", (const char*)msName, (int)mDataPoints.GetSize());
		fclose(mpfLog);
	}
	DeleteDataPoints();
}
void CGraphicElement::OnConstruct(void)
{
	if (umDebug)
	{
		mpfLog = CMyWindows::FOpenLogFile("Graphic",msName);
	}
}
bool CGraphicElement::UpdateYourself(void)
{
	if (!mpUpdateAgent)
		return false;
	return mpUpdateAgent->UpdateYourself();
}
void CGraphicElement::DeleteDataPoints(void)
{
    while (mDataPoints.GetSize() > 0)
    {
        delete mDataPoints.GetTail();
        mDataPoints.RemoveTail();
    }
}
void CGraphicElement::SaveState(CXMLDump & xmlDump)
{
    CXMLDumpScope graph("Graphic",xmlDump);
    CNamedObject::SaveState(xmlDump);
    if (mDumpCount)
        return;

	xmlDump.Write("graphic_id", mGraphicId);
	xmlDump.Write("graphic_id_client", mGraphicIdClient);
	if (!mbValid)
        xmlDump.Write("valid", mbValid);
    if (mbLockedToPosition)
	{
        xmlDump.Write("position", miPosition);
		if (miPosition2d >= 0)
			xmlDump.Write("position_2d", miPosition2d);
	}
    if (mpDataPosition)
        xmlDump.Write("data_position_id", mpDataPosition->mUId);

    if (!mbConnectPoints)
        xmlDump.Write("connect_points", mbConnectPoints);
    if (mbConnectPointsPairs)
        xmlDump.Write("connect_points_pairs", mbConnectPointsPairs);
    if (!mbSelectable)
        xmlDump.Write("b_selectable", mbSelectable);
    if (mbDisplayOnAll)
        xmlDump.Write("display_on_all", mbDisplayOnAll);
    if (mbDisplayInSelectedPosition)
        xmlDump.Write("display_in_selected_position", mbDisplayInSelectedPosition);
    if (mbConnectLastAndFirst)
        xmlDump.Write("connect_ends", mbConnectLastAndFirst);
	if (mbDisplayInactivePoints)
		xmlDump.Write("display_points", mbDisplayInactivePoints);
	if (mbFreezed)
		xmlDump.Write("freezed", mbFreezed);
	xmlDump.Write("delete_on_data_eclipse", mbDeleteOnDataEclipse);
	if (mbDisableDrag)
        xmlDump.Write("b_disable_drag", mbDisableDrag);
	if (mbDisplayStatisticsAsText)
	{
        xmlDump.Write("b_display_statistics", mbDisplayStatisticsAsText);
		xmlDump.Write("i_text_point", miTextPoint);
	}

    xmlDump.SaveColor(mColor);

	if (!msDataName.IsEmpty())
		xmlDump.Write("data_name", msDataName);

	if (mbSaveToXml)
		xmlDump.Write("save_to_xml", mbSaveToXml);
	if (mbReportClientOnActivation)
		xmlDump.Write("report_client_on_activation", mbReportClientOnActivation);
	if (miWantedContextMenu != GRAPHIC_CONTEXT_MENU)
		xmlDump.Write("context_menu", miWantedContextMenu);

	if (mpUpdateAgent)
		xmlDump.Write("update_agent", mpUpdateAgent->Name());

    int nPoint = (int)mDataPoints.GetSize();
    xmlDump.Write("n_points", nPoint);

	// Text
	if (!msText.IsEmpty())
	{
		xmlDump.Write("text", msText);
		if (miTextPoint)
			xmlDump.Write("i_text_point", miTextPoint);
		if (mbTextOnlyWhileActive)
			xmlDump.Write("b_text_only_while_active", mbTextOnlyWhileActive);
	}

    POSITION pos = mDataPoints.GetHeadPosition();
    while (pos)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
        pPoint->SaveState(xmlDump);
    }
	if (mbSaveToXml)
	{
		int nToSave = (int)mAppearances.GetSize();
		int nSaved = 0;
		int i = 0;
		while (nSaved < nToSave)
		{
			pos = mAppearances.GetHeadPosition();
			while (pos)
			{
				CGraphicElementOnDRBase *pAppearance = mAppearances.GetNext(pos);
				if (pAppearance->miDisp == i)
				{
					pAppearance->SaveStateForGE(xmlDump);
					nSaved++;
					break;
				}
			}
			i++;
		}
	}
}
bool CGraphicElement::InitFromXml(CMyImage *pImage, CXMLParseNode *pGraphXml)
{
	mpGraphXml = pGraphXml;
	bool bChange = false;
	if (pGraphXml->msName != "Graphic")
	{
		CXMLParseNode *pNode = pGraphXml->GetFirstDeep("Graphic");
		if (pNode)
			pGraphXml = pNode;
	}
    if (pGraphXml->GetValue("position", miPosition))
	{
        mbLockedToPosition = true;
		pGraphXml->GetValue("position_2d", miPosition2d);
	}
    else
        mbLockedToPosition = false;
	pGraphXml->GetValue("graphic_id_client", mGraphicIdClient);

    CXMLParseNode *pAllXml = pGraphXml->GetDFS("display_on_all");
    if (pAllXml)
        pAllXml->GetValue(mbDisplayOnAll);
    CXMLParseNode *pInSelected = pGraphXml->GetDFS("display_in_selected_position");
    if (pInSelected)
		pInSelected->GetValue(mbDisplayInSelectedPosition);

    CXMLParseNode *pPointXml = pGraphXml->GetDFS("data_coo");
    POSITION pos = mDataPoints.GetHeadPosition();
    while (pPointXml)
    {
        CDataCoordinates *pPoint;
        if (pos)
            pPoint = mDataPoints.GetNext(pos);
        else
        {
            pPoint = new CDataCoordinates (*pImage);
            mDataPoints.AddTail(pPoint);
			bChange = true;
        }

        bChange |= pPoint->InitFromXml(pPointXml);
        pPointXml = pGraphXml->GetNextDFS("data_coo", &pPointXml);
    }
	if (bChange)
		OnChange();
	mpGraphXml = NULL;
	return bChange;
}
void CGraphicElement::InitPosition(CPosition *pDataPosition)
{
    mpDataPosition = pDataPosition;
}
void CGraphicElement::OnSetActive(void)
{
	if (mbActive)
		return;

    mbActive = true;
    mbDisplayStatisticsOnStatusBar = true;
	if (mOnActiveMsg)
	{
		//PostMessage(HWND_BROADCAST, mOnActiveMsg, mUId, NULL);
		CMyWindows::PostMessageToClient(mOnActiveMsg, mUId, NULL);
	}
}
void CGraphicElement::OnResetActive(void)
{
    mbActive = false;
    mbDisplayStatisticsOnStatusBar = true;
}
bool CGraphicElement::DeleteDataPointNear(CDataCoordinates & dataCoo)
{
    float bestDist = 1000000.0f;
    POSITION bestPos = NULL;

    POSITION pos = mDataPoints.GetHeadPosition();
    while (pos)
    {
        POSITION curPos = pos;
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
        float dx = pPoint->fx - dataCoo.fx;
        float dy = pPoint->fy - dataCoo.fy;
        float dist = dx * dx + dy * dy;
        if (dist < bestDist)
        {
            bestDist = dist;
            bestPos = curPos;
        }
    }
    if (bestPos)
    {
        mDataPoints.RemoveAt(bestPos);
        return true;
    }
    return false;
}

void CGraphicElement::LockToCurrentPosition(void)
{
    if (mpDataPosition)
    {
        miPosition = mpDataPosition->miCurrent;
        mbLockedToPosition = true;
    }
}
void CGraphicElement::LockToPosition(int iPosition)
{
    miPosition = iPosition;
    mbLockedToPosition = true;
}
void CGraphicElement::LockToPosition2d(int iPosition, int iPosition2d)
{
    miPosition = iPosition;
    miPosition2d = iPosition2d;
    mbLockedToPosition = true;
}
class CDataCoordinates * CGraphicElement::GetFirstDataCoo(void)
{
    if (mDataPoints.GetSize() < 1)
        return NULL;
    return mDataPoints.GetHead();
}
class CDataCoordinates * CGraphicElement::GetSecondDataCoo(void)
{
    if (mDataPoints.GetSize() < 2)
        return NULL;
	POSITION pos = mDataPoints.GetHeadPosition();
	mDataPoints.GetNext(pos);
    return mDataPoints.GetNext(pos);
}
CDataCoordinates * CGraphicElement::GetDataCoo(int iWanted)
{
    if (mDataPoints.GetSize() < iWanted)
        return NULL;
	POSITION pos = mDataPoints.GetHeadPosition();
	int i = 0;
	while (pos)
	{
		CDataCoordinates * pDataCoo = mDataPoints.GetNext(pos);
		if (i == iWanted)
			return pDataCoo;
		i++;
	}
    return NULL;
}
bool CGraphicElement::SetDataPointCoo(int i, float fx, float fy)
{
	CDataCoordinates *pCoo = GetDataCoo(i);
	if (!pCoo)
		return false;

	pCoo->fx = fx;
	pCoo->fy = fy;
	return true;
}
void CGraphicElement::SetOn(class CMyImage * pImage)
{
    POSITION pos = mDataPoints.GetHeadPosition();
    while (pos)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
        pPoint->SetOn(pImage);
    }
}

bool CGraphicElement::IsLike(const CGraphicElement & other)const
{
    if (mDataPoints.GetSize() != other.mDataPoints.GetSize())
        return false;

    POSITION pos = mDataPoints.GetHeadPosition();
    POSITION posOther = other.mDataPoints.GetHeadPosition();
    while (pos && posOther)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
        CDataCoordinates *pOtherPoint = other.mDataPoints.GetNext(posOther);
        if (!pPoint->IsLike (*pOtherPoint))
            return false;
    }
    return true;
}
CGraphicElement & CGraphicElement::operator =(CGraphicElement &other)
{
    // Copy
    POSITION pos = mDataPoints.GetHeadPosition();
    POSITION posOther = other.mDataPoints.GetHeadPosition();
    while (pos && posOther)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
        CDataCoordinates *pOtherPoint = other.mDataPoints.GetNext(posOther);
        *pPoint = *pOtherPoint;
    }

    // Delete extra points
    int n = (int)other.mDataPoints.GetSize();
    while (mDataPoints.GetSize() > n)
    {
        CDataCoordinates *pPoint = mDataPoints.RemoveTail();
        delete pPoint;
    }

    // Add missing points
    while (posOther)
    {
        CDataCoordinates *pOtherPoint = other.mDataPoints.GetNext(posOther);
        CDataCoordinates *pPoint = new CDataCoordinates(*pOtherPoint);
        mDataPoints.AddTail(pPoint);
    }

    return *this;
}
CString CGraphicElement::GetFirstPointString(void)
{
    if (mDataPoints.IsEmpty())
        return CString("[--]");
    CDataCoordinates *pPoint = mDataPoints.GetHead();
    char zBuf[128];
    sprintf_s (zBuf, 128, "[%3d,%3d]", (int)pPoint->fx, (int)pPoint->fy);
    return CString(zBuf);
}
void CGraphicElement::SaveAllOnChange (void)
{
	while (!umToSaveList.IsEmpty())
	{
		CGraphicElement *pGE = umToSaveList.GetHead();
		pGE->SaveOnChange();
		umToSaveList.RemoveHead();
	}
}
void CGraphicElement::SaveToDir(const char* zDir)
{
	CString sfName(zDir);
	sfName += "\\";
	sfName += msName;

	CXMLDump xmlDump(sfName, "GraphicElement");
	SaveState(xmlDump);
}
void CGraphicElement::SaveOnChange (void)
{
	if (miUpdate <= miUpdateSaved)
		return;

	miUpdateSaved = miUpdate;

	mbChangedByUser = false;
	CString sSaveFile(GetSaveName(miNextSaveFile, true));
	if (!sSaveFile.IsEmpty())
	{
		{
			CXMLDump xmlDump(sSaveFile,"GraphicElement");
			SaveState(xmlDump);
		}
		WPARAM wParam = miNextSaveFile++;
		LPARAM lParam = mGraphicIdClient;
		//PostMessage(HWND_BROADCAST, mOnSaveMsg, wParam, NULL);
		CMyWindows::PostMessageToClient(mOnSaveMsg, wParam, lParam);

		if (miNextSaveFile >= mnSaveFiles)
			miNextSaveFile = 0;
	}
}
void CGraphicElement::OnChange (void)
{
    if (mbSaveToXml && mbChangedByUser)
    {
		umToSaveList.AddTail(this);
    }
    CNamedObject::OnChange();
	if (mpReportOnChange)
		mpReportOnChange->OnGraphicChange(this);
}
bool CGraphicElement::RegisterSaveMsg()
{
	if (mOnSaveMsg)
		return false;

	CString sMsgName("ImageRSave");
	sMsgName += msName;
	mOnSaveMsg = RegisterWindowMessage(sMsgName);
	return true;
}
bool CGraphicElement::RegisterActiveMsg()
{
	if (mOnActiveMsg)
		return false;

	CString sMsgName("ImageRActive");
	sMsgName += msName;
	mOnActiveMsg = RegisterWindowMessage(sMsgName);
	return true;
}
CString CGraphicElement::GetSaveName(int iFile, bool bCreateDir)
{
	CString sSaveDir(CMyWindows::GetLogDir());
	sSaveDir += "\\Graphics";
	if (bCreateDir)
	{
		if (!CMyWindows::VerifyDirectory(sSaveDir))
			return CString("");
	}
	sSaveDir += "\\";
	sSaveDir += msName;
	if (bCreateDir)
	{
		if (!CMyWindows::VerifyDirectory(sSaveDir))
			return CString("");
	}

	char zBuf[128];
	sprintf_s(zBuf, 128, "\\Save_%d", iFile);
	CString sSaveFile(sSaveDir + zBuf);
	return sSaveFile;
}
void CGraphicElement::Print(FILE * pf)
{
	if (!pf)
		return;
	CNamedObject::Print(pf);
    POSITION pos = mDataPoints.GetHeadPosition();
	int i = 0;
    while (pos)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
		fprintf (pf, "Point(%d):  x %6.2f  y %6.2f\n", ++i, pPoint->fx, pPoint->fy);
    }
}
void CGraphicElement::SetLowRes(float factor)
{
    POSITION pos = mDataPoints.GetHeadPosition();
    while (pos)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
		pPoint->fx /= factor;
		pPoint->fy /= factor;
    }
}

bool CGraphicElement::InformDataOnLUp(void)
{
	bool bChanged = false;
	POSITION pos = mDataToGetLUp.GetHeadPosition();
	while (pos)
	{
		bChanged |= mDataToGetLUp.GetNext(pos)->OnLButtonUp(this);
	}
	return bChanged;
}
void CGraphicElement::SetName(const char *zName)
{
	msName = zName;
	if (mbNameToText)
		msText = msName;
}
void CGraphicElement::Shift(float dx, float dy)
{
    POSITION pos = mDataPoints.GetHeadPosition();
    while (pos)
    {
        CDataCoordinates *pPoint = mDataPoints.GetNext(pos);
		pPoint->fx += dx;
		pPoint->fy += dy;
    }
}
bool CGraphicElement::EditContextMenu(CMenu * /* pMenu */)
{
	return false;
}
void CGraphicElement::AddPoint(float x, float y)
{
    CDataCoordinates *pPoint = new CDataCoordinates (x, y);
    mDataPoints.AddTail(pPoint);
}
void CGraphicElement::VerifySize(int n)
{
	while (mDataPoints.GetSize() < n)
		AddPoint(0,0);

	while (mDataPoints.GetSize() > n)
	{
		delete mDataPoints.GetTail();
		mDataPoints.RemoveTail();
	}
}
void CGraphicElement::ToggleDisplayStatistics(void)
{
	mbDisplayStatisticsAsText = !mbDisplayStatisticsAsText;
}
void CGraphicElement::ToggleFreezed()
{
	mbFreezed = !mbFreezed;
}
CString CGraphicElement::GetIdString(void)
{
	CString s;
	s.Format("%s%d", (const char*)GetNamePrefix(), GetPrintId());
	return s;
}
bool CGraphicElement::GetStatOrDataDependantText(class CMetaData *pData, CString &s, class CGraphicElementOnDR *pGEOnDR)
{
	if (mbDisplayStatisticsAsText)
	{
		CString sStat;
		if (GetStatisticsString(pData, sStat, pGEOnDR))
		{
			s.Format("%s %s", (const char*)GetIdString(), (const char*)sStat);
			return true;
		}
	}

	return GetDataDependantText(pData, s);
}
bool CGraphicElement::GetStatisticsStringForStatus(CMetaData *pData, CString &s, class CGraphicElementOnDR *pGEOnDR)
{
    if (!pData)
        return false;

    if (!mbDisplayStatisticsOnStatusBar)
    {
        if (mbActive)
            s = " ";
        return mbActive;
    }
    mbDisplayStatisticsOnStatusBar = false;
	return GetStatisticsString(pData, s, pGEOnDR);
}
void CGraphicElement::ReadRegistry(CMyRegistry &myReg)
{
	myReg.Get("b_graphic_display_statistics", umbDisplayStatisticsDefault);
	myReg.Get("GraphicDebug", umDebug);
}
bool CGraphicElement::SaveToFile(void)
{
	CString sClass(GetClass());
	CString sNewName(msName);
	CString sPrompt(_T("Set "));
	sPrompt += sClass;
	sPrompt += " name";

	if (!CNameGetDialog::GetStringValue(sPrompt, sNewName))
		return false;

	CString sSavedName = msName;
	msName = sNewName;
	CXMLDump dumpFile ("Graphic", sClass + "_" + msName, "Graphic");
	SaveState(dumpFile);
	msName = sSavedName;
	return true;
}
void CGraphicElement::SetOriginalData(CMetaDataBase *pData)
{
	if (!mpOriginalData)
		mpOriginalData = pData;
}
void CGraphicElement::AddAppearance(CGraphicElementOnDRBase *pGEOnDr)
{
	mAppearances.AddTail(pGEOnDr);
}
void CGraphicElement::RemoveAppearance(CGraphicElementOnDRBase *pGEOnDr)
{
	POSITION pos = mAppearances.GetHeadPosition();
	while (pos)
	{
		POSITION prevPos = pos;
		CGraphicElementOnDRBase *pCurGEOnDr = mAppearances.GetNext(pos);
		if (pCurGEOnDr == pGEOnDr)
		{
			mAppearances.RemoveAt(prevPos);
			break;
		}
	}
}
CString CGraphicElement::GetNamePrefix(void)
{
	return CString(_T("G"));
}
