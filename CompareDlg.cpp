// CompareDlg.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "CompareDlg.h"
#include "CompareManagerBase.h"
#include "ImageDiffScorerBase.h"
#include "ImageRIF.h"
#include "ImDiff.h"
#include "FileNamePattern.h"
#include "CompareManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CCompareDlg dialog


CCompareDlg::CCompareDlg(CWnd* pParent, class CCompareManagerBase *pCompare, 
                         CImageRIFBase *pViewerIFBase, const char *zDataName)
	: CMyDialogEx(CCompareDlg::IDD, pParent)
    , mpCompare(pCompare)
    , mpCurScorer(NULL)
    , mpScoreData(NULL)
    , mpViewerIFBase(pViewerIFBase)
    , msDataName(zDataName)
    , mbAutoWindow(true)
    , mbAutoCenter(true)
    , mbGraphicAnnotation(true)
	, mbInitialized(false)
	, mbViewerInitializedByMe(false)
	, msfSourceImage(_T(""))
	, msfReferenceImage(_T(""))
{

	//{{AFX_DATA_INIT(CCompareDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

CCompareDlg::~CCompareDlg(void)
{
	if (mbViewerInitializedByMe)
		delete mpViewerIFBase;
}
void CCompareDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CCompareDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CCompareDlg, CDialog)
	//{{AFX_MSG_MAP(CCompareDlg)
	ON_NOTIFY(UDN_DELTAPOS, IDC_COMPARE_SPIN_DIFF, OnDeltaposSpinDiff)
	ON_NOTIFY(UDN_DELTAPOS, IDC_COMPARE_SPIN_SCORER, OnDeltaposSpinScorer)
	//}}AFX_MSG_MAP
    ON_BN_CLICKED(IDC_CHECK_AUTO_WINDOW, OnBnClickedCheckAutoWindow)
    ON_BN_CLICKED(IDC_CHECK_AUTO_CENTER, OnBnClickedCheckAutoCenter)
    ON_BN_CLICKED(IDC_CHECK_LOCALIZER, OnBnClickedCheckLocalizer)
	ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_CASE, &CCompareDlg::OnDeltaposSpinCase)
	ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_CASE_SELECTOR, &CCompareDlg::OnDeltaposSpinCaseSelector)
	ON_BN_CLICKED(IDC_BUTTON_COMPARE, &CCompareDlg::OnBnClickedButtonCompare)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CCompareDlg message handlers
//-----------------------------------------------------------------------

/////////////////////////////////////////////////////////////////////////////
// CCompareDlg message handlers

BOOL CCompareDlg::OnInitDialog() 
{
    CDialog::OnInitDialog();

	SetCheck(IDC_CHECK_AUTO_WINDOW,mbAutoWindow);
	SetCheck(IDC_CHECK_AUTO_CENTER,mbAutoCenter);
	SetCheck(IDC_CHECK_LOCALIZER,mbGraphicAnnotation);
	SetCheck(IDC_CHECK_COMPARE_RANGE,mpCompare->mbUseRange);
	SetCheck(IDC_CHECK_CT_BIAS,mpCompare->mbUseCTBias);

	mbInitialized = true;
	DisplayData();

	if (!mpViewerIFBase)
		InitViewer();

	SetParameter(IDC_EDIT_RANGE_FROM, mpCompare->mRangeMin);
	SetParameter(IDC_EDIT_RANGE_TILL, mpCompare->mRangeMax);
	SetParameter(IDC_EDIT_BIAS, mpCompare->mBias);

    return TRUE;  // return TRUE unless you set the focus to a control
                // EXCEPTION: OCX Property Pages should return FALSE
}

//-----------------------------------------------------------------------
//
//void CCompareDlg::SetCheck(int Idc, bool bCheck)
//{
//    CButton *pWnd=(CButton *)GetDlgItem(Idc);
//	if (pWnd)
//	    pWnd->SetCheck(bCheck ? BST_CHECKED : BST_UNCHECKED);
//}
//-----------------------------------------------------------------------

void CCompareDlg::set_float_param(int Idc, float Value)
{
  char zText[64];
  sprintf_s (zText, 64, "%.2f", Value);
  CWnd *pWnd = GetDlgItem (Idc);
  pWnd->SetWindowText (zText);
}

//-----------------------------------------------------------------------


void CCompareDlg::OnDeltaposSpinDiff(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_UPDOWN* pNMUpDown = (NM_UPDOWN*)pNMHDR;
	
    bool bChange = false;
	if (pNMUpDown->iDelta > 0)
        bChange = mpCurScorer->SelectNextDiff();
	else
        bChange = mpCurScorer->SelectPrevDiff();

    if (bChange)
    {
        mpScoreData = mpCurScorer->GetCurImDiff();
    	DisplayData();
	    *pResult = 0;
    }
}

//-----------------------------------------------------------------------

void CCompareDlg::DisplayData()
{
	if (!mbInitialized)
		return;

    if (!mpCompare->mbReady)
        return;

    if (!mpCurScorer || !mpScoreData)
        return;

	SetText(IDC_EDIT_CASE_SELECTOR, mpCompare->GetCaseSelectorName());
	SetText(IDC_EDIT_COMPARE_SCORER, mpCurScorer->Name());
  
	SetText(IDC_EDIT_COMPARE_CASE, mpCompare->GetCaseText());

	char zBuf[128];
	int nRanks = mpCurScorer->GetSize();
	sprintf_s(zBuf,sizeof(zBuf),"%d/%d", mpScoreData->miRank, nRanks);
	SetText(IDC_EDIT_COMPARE_RANK, zBuf);

	SetParameter(IDC_EDIT_COMPARE_IMAGE, mpScoreData->miImage);
	SetParameter(IDC_EDIT_COMPARE_X, mpScoreData->mx);
	SetParameter(IDC_EDIT_COMPARE_Y, mpScoreData->my);

	set_float_param(IDC_EDIT_COMPARE_SCORE, mpScoreData->mScore);

	SetParameter(IDC_EDIT_RANGE_FROM, mpCompare->mRangeMin);
	SetParameter(IDC_EDIT_RANGE_TILL, mpCompare->mRangeMax);
	SetParameter(IDC_EDIT_BIAS, mpCompare->mBias);

	if (mpViewerIFBase)
	{
        mpViewerIFBase->SetRelativePosition(msDataName, mpScoreData->miImage);

        CFloatCoordinates dataCoo((float)mpScoreData->mx, (float)mpScoreData->my);
        if (mbAutoCenter)
            mpViewerIFBase->SetDisplayCenter(msDataName, dataCoo);
        if (mbAutoWindow)
            mpViewerIFBase->SetAutoWindow(msDataName, dataCoo);
        if (mbGraphicAnnotation)
            DisplayGraphicAnnotation();
        mpViewerIFBase->Refresh();
		//mpImageView->set_common_cursor(mpScoreData->x, mpScoreData->y+15, mpScoreData->iImage);
	}
}

//-----------------------------------------------------------------------

void CCompareDlg::OnDeltaposSpinScorer(NMHDR* pNMHDR, LRESULT* pResult) 
{
    if (!mpCompare->mbReady)
        return;

	NM_UPDOWN* pNMUpDown = (NM_UPDOWN*)pNMHDR;
	
	if (pNMUpDown->iDelta > 0)
        mpCurScorer = mpCompare->SelectNextScorer();
	else
        mpCurScorer = mpCompare->SelectPrevScorer();

    mpScoreData = mpCurScorer->GetCurImDiff();
	DisplayData();
	*pResult = 0;
}
void CCompareDlg::OnDeltaposSpinCase(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);

	bool bChanged = false;
	if (pNMUpDown->iDelta > 0)
        bChanged = mpCompare->SelectNextCase();
	else
        bChanged = mpCompare->SelectPrevCase();

	if (bChanged)
		OnNewCase();
	*pResult = 0;
}
void CCompareDlg::OnDeltaposSpinCaseSelector(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
	bool bChanged = false;
	if (pNMUpDown->iDelta > 0)
        bChanged = mpCompare->SelectNextCaseSelector();
	else
        bChanged = mpCompare->SelectPrevCaseSelector();
	if (bChanged)
		OnNewCase();
	*pResult = 0;
}

//-----------------------------------------------------------------------

void CCompareDlg::OnScoresReady(void)
{
    if (mpCompare)
	    mpCurScorer = mpCompare->GetCurScorer();
    if (mpCurScorer)
    	mpScoreData = mpCurScorer->GetCurImDiff();
    DisplayData();
}

void CCompareDlg::OnBnClickedCheckAutoWindow()
{
	mbAutoWindow = IsChecked(IDC_CHECK_AUTO_WINDOW);
    //CButton *pWnd=(CButton *)GetDlgItem(IDC_CHECK_AUTO_WINDOW);
    //int ChkState=pWnd->GetCheck();
    //mbAutoWindow = (ChkState == BST_CHECKED);
}

void CCompareDlg::OnBnClickedCheckAutoCenter()
{
	mbAutoCenter = IsChecked(IDC_CHECK_AUTO_CENTER);
    //CButton *pWnd=(CButton *)GetDlgItem(IDC_CHECK_AUTO_CENTER);
    //int ChkState=pWnd->GetCheck();
    //mbAutoCenter = (ChkState == BST_CHECKED);
}
void CCompareDlg::OnBnClickedCheckLocalizer()
{
	mbGraphicAnnotation = IsChecked(IDC_CHECK_LOCALIZER);
    //CButton *pWnd=(CButton *)GetDlgItem(IDC_CHECK_LOCALIZER);
    //int ChkState=pWnd->GetCheck();
    //mbGraphicAnnotation = (ChkState == BST_CHECKED);
}
void CCompareDlg::DisplayGraphicAnnotation(void)
{
    CDataRoi roi (NULL, "DiffLocator", 0xff0000);
    CDataCoordinates diffLocation;
    diffLocation.fx = (float)mpScoreData->mx;
    diffLocation.fy = (float)mpScoreData->my;
    
    roi.InitEllipse(diffLocation, 20);
    roi.SetDisplayOnAll(true);
    roi.SetCircle();
    roi.SetFixedCenter();
    mpViewerIFBase->DisplayGraphic(&roi);
}
bool CCompareDlg::InitViewer(void)
{
	if (mpViewerIFBase)
		return true;
	if (!mpScoreData)
		return true;

	mpViewerIFBase = new CImageRIF(NULL, NULL, false, 0, 360);
	mbViewerInitializedByMe = true;

	if (mpCompare->GetSourceFileName(mpScoreData->msfImage1, msfSourceImage))
		if (msfSourceImage != mpScoreData->msfImage1)
			mpViewerIFBase->FileOpen(msfSourceImage);

	mpViewerIFBase->FileOpen(mpScoreData->msfImage1);

	if (mpCompare->GetReferenceFileName(mpScoreData->msfImage1, msfReferenceImage))
		if (msfReferenceImage != mpScoreData->msfImage1)
			mpViewerIFBase->FileOpen(msfReferenceImage);

	mpViewerIFBase->FileOpen(mpScoreData->msfImage2);
	mpViewerIFBase->AddDiff();

	CFileNamePattern fNamePattern(mpScoreData->msfImage1, NULL);
	msDataName = fNamePattern.GetPattern();

	DisplayData();
	return true;
}
bool CCompareDlg::OnNewCase(void)
{
	if (!mpViewerIFBase || !mpCompare)
		return false;

    if (mpCompare)
	    mpCurScorer = mpCompare->GetCurScorer();
    if (mpCurScorer)
    	mpScoreData = mpCurScorer->GetCurImDiff();

	mpViewerIFBase->DisablePaint();
	mpViewerIFBase->DeleteAll();
	int iDisplay = 1;
	if (mpCompare->GetSourceFileName(mpScoreData->msfImage1, msfSourceImage))
		if (msfSourceImage != mpScoreData->msfImage1)
			mpViewerIFBase->FileOpenAt(msfSourceImage, iDisplay++);

	mpViewerIFBase->FileOpenAt(mpScoreData->msfImage1, iDisplay++);

	if (mpCompare->GetReferenceFileName(mpScoreData->msfImage1, msfReferenceImage))
		if (msfReferenceImage != mpScoreData->msfImage1)
			mpViewerIFBase->FileOpenAt(msfReferenceImage, iDisplay++);

	mpViewerIFBase->FileOpenAt(mpScoreData->msfImage2, iDisplay++);
	mpViewerIFBase->AddDiff();

	CFileNamePattern fNamePattern(mpScoreData->msfImage1, NULL);
	msDataName = fNamePattern.GetPattern();
	mpViewerIFBase->EnablePaint();
	DisplayData();
	

	return true;
}
void CCompareDlg::OnBnClickedButtonCompare()
{
	// Get Parameters From Dialog
	mpCompare->mbUseRange = IsChecked(IDC_CHECK_COMPARE_RANGE);
	mpCompare->mbUseCTBias = IsChecked(IDC_CHECK_CT_BIAS);

	GetParameter(IDC_EDIT_RANGE_FROM, mpCompare->mRangeMin);
	GetParameter(IDC_EDIT_RANGE_TILL, mpCompare->mRangeMax);
	GetParameter(IDC_EDIT_BIAS, mpCompare->mBias);

	Disable(IDC_CHECK_COMPARE_RANGE);
	Disable(IDC_CHECK_CT_BIAS);
	Disable(IDC_EDIT_RANGE_FROM);
	Disable(IDC_EDIT_RANGE_TILL);
	Disable(IDC_EDIT_BIAS);
	Disable(IDC_BUTTON_COMPARE);

	CMyWindows::CreateThread(CCompareManager::StaticStartCompareSets, NULL);
}
