#pragma once
// CompareDlg.h : header file
//
#include "..\yUtils\MyDialogEx.h"
#include "MyImage.h"
#include "resource.h"
#include "DataRoi.h"

/////////////////////////////////////////////////////////////////////////////
// CCompareDlg dialog

class AFX_EXT_CLASS CCompareDlg : public CMyDialogEx
{
// Construction
public:
	CCompareDlg(CWnd* pParent, class CCompareManagerBase *pCompare, 
                class CImageRIFBase *pViewerIFBase, const char *zDataName);   
	// standard constructor

	~CCompareDlg(void);

// Dialog Data
	//{{AFX_DATA(CCompareDlg)
	enum { IDD = IDD_COMPARE_DIALOG };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CCompareDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	void DisplayData();
	void set_float_param(int Idc, float Value);

	// Generated message map functions
	//{{AFX_MSG(CCompareDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnDeltaposSpinDiff(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeltaposSpinScorer(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	class CCompareManagerBase *mpCompare;
	class CImageDiffScorerBase *mpCurScorer;
	class CImDiff *mpScoreData;
    CString msDataName;
    CImageRIFBase *mpViewerIFBase;

public:
    void OnScoresReady(void);
    afx_msg void OnBnClickedCheckAutoWindow();
    afx_msg void OnBnClickedCheckAutoCenter();
    bool mbAutoWindow;
    bool mbAutoCenter;
    bool mbGraphicAnnotation;
    void DisplayGraphicAnnotation(void);
    afx_msg void OnBnClickedCheckLocalizer();
	bool mbInitialized;
	bool InitViewer(void);
	afx_msg void OnDeltaposSpinCase(NMHDR *pNMHDR, LRESULT *pResult);
	bool OnNewCase(void);
protected:
	bool mbViewerInitializedByMe;
public:
	CString msfSourceImage;
	CString msfReferenceImage;
	afx_msg void OnDeltaposSpinCaseSelector(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnBnClickedButtonCompare();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.
