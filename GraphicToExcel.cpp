#include "StdAfx.h"
#include "GraphicToExcel.h"
#include "GraphicElement.h"
#include "MetaDataBase.h"
#include "..\yUtils\NameGetDialog.h"
#include "..\yUtils\CsvFile.h"


CGraphicToExcel::CGraphicToExcel(CGraphicElement *pGE)
	: mpGE(pGE)
	, mpMask(NULL)
	, mnLines(0)
	, mnCols(0)
	, miPos(-1)
	, mbValid(false)
	, miLine(0)
	, miCol(0)
	, mbFinished(false)
	, mpMaskRaster(NULL)
	, mnPrinted(0)
{
}
CGraphicToExcel::~CGraphicToExcel(void)
{
	if (mpMask)
		delete mpMask;
}
bool CGraphicToExcel::Init(void)
{
	// Prepare sorted appearances list
	SortAppearances();

	// Init Mask
	CGraphicElementOnDRBase *pApearance = mOrderedAppearances.GetHead();
	CMetaDataBase *pData = pApearance->GetData();
	mnLines = pData->GetNLinesInPage();
	mnCols = pData->GetNCols();
	miPos = pData->GetCurrentPosition();

    mpMask = new CTImage<bool>("Roi");
	if (!mpMask->SetSize (mnLines, mnCols))
        return false;
    if (!mpGE->SetDataMask(*mpMask))
		return false;
	mpMaskRaster = mpMask->GetData();

	// Prepare Data
	POSITION pos = mOrderedAppearances.GetHeadPosition();
	while (pos)
	{
		CGraphicElementOnDRBase *pCurGEOnDr = mOrderedAppearances.GetNext(pos);
		CMetaDataBase *pNewData = pCurGEOnDr->GetData();
		if (!pNewData->PrepareForDataPrint())
			return false;
	}

	mbValid = true;
	return true;
}
void CGraphicToExcel::SortAppearances(void)
{
	int n = (int)mpGE->mAppearances.GetSize();
	int nSorted = 0;
	int iDR = 0;
	while (nSorted < n)
	{
		POSITION pos = mpGE->mAppearances.GetHeadPosition();
		while (pos)
		{
			CGraphicElementOnDRBase *pCurGEOnDr = mpGE->mAppearances.GetNext(pos);
			if (pCurGEOnDr->miDisp == iDR)
			{
				mOrderedAppearances.AddTail(pCurGEOnDr);
				nSorted++;
			}
		}
		iDR++;
	}
}
void CGraphicToExcel::PrintTitleLine(CCsvFile &csv)
{
	csv.PrintCell("line");
	csv.PrintCell("col");
	POSITION pos = mOrderedAppearances.GetHeadPosition();
	while (pos)
	{
		CGraphicElementOnDRBase *pCurGEOnDr = mOrderedAppearances.GetNext(pos);
		pCurGEOnDr->PrintCsvHeader(csv);
	}
}
void CGraphicToExcel::PrintSecondTitleLine(CCsvFile &csv)
{
	CString sId = mpGE->GetIdString();
	csv.PrintCell(sId + "/Y");
	csv.PrintCell(sId + "/X");

	POSITION pos = mOrderedAppearances.GetHeadPosition();
	while (pos)
	{
		CGraphicElementOnDRBase *pCurGEOnDr = mOrderedAppearances.GetNext(pos);
		CString s;
		s.Format("%s/%d", (LPCTSTR)sId, pCurGEOnDr->miDisp + 1);
		csv.PrintCell(s);
	}
}
void CGraphicToExcel::PrintEmptyLine(CCsvFile &csv)
{
	csv.PrintCell(" ");
	csv.PrintCell(" ");
	POSITION pos = mOrderedAppearances.GetHeadPosition();
	while (pos)
	{
		mOrderedAppearances.GetNext(pos);
		csv.PrintCell(" ");
	}
}
void CGraphicToExcel::NextPixel(void)
{
	if (miCol + 1 < mnCols)
	{
		miCol++;
		mpMaskRaster++;
	}
	else if (miLine + 1 < mnLines)
	{
		miLine++;
		miCol = 0;
		mpMaskRaster++;
	}
	else
		mbFinished = true;
}
bool CGraphicToExcel::PrintNextLine(CCsvFile &csv)
{
	// Look for next to print
	while (!mbFinished && !*mpMaskRaster)
		NextPixel();

	if (mbFinished)
		PrintEmptyLine(csv);
	else
	{
		csv.PrintCell(miLine);
		csv.PrintCell(miCol);

		POSITION pos = mOrderedAppearances.GetHeadPosition();
		while (pos)
		{
			CGraphicElementOnDRBase *pCurGEOnDr = mOrderedAppearances.GetNext(pos);
					pCurGEOnDr->PrintValue2Csv(csv, miLine, miCol);
		}
		mnPrinted++;
		NextPixel();
	}

	return !mbFinished;
}
void CGraphicToExcel::PrintSummaryLines(CCsvFile &csv)
{
	CString sId = mpGE->GetIdString();
	csv.PrintCell(mpGE->GetIdString());
	CString s;
	s.Format("%d pixels printed", mnPrinted);
	csv.PrintCell(s);
	csv.EndLine();

	POSITION pos = mOrderedAppearances.GetHeadPosition();
	while (pos)
	{
		CString sNew;
		CGraphicElementOnDRBase *pCurGEOnDr = mOrderedAppearances.GetNext(pos);
		if (pCurGEOnDr->GetStatOrDataDependantText(s))
		{
			csv.PrintCell(sId);
			csv.PrintCell(pCurGEOnDr->miDisp + 1);
			csv.PrintCell(sNew);
			csv.EndLine();
		}
	}
	csv.EndLine();
}

//-------------------------------------------------------------------
// CGraphicsToExcel
//-------------------------------------------------------------------
	
CGraphicsToExcel::CGraphicsToExcel(CGraphicElement *pGE)
	: msLogName(_T(""))
	, mpFirstGE(NULL)
	, mpFirstG2E(NULL)
{
	if (pGE)
		Add(pGE);
}
CGraphicsToExcel::~CGraphicsToExcel(void)
{
}
void CGraphicsToExcel::Add(class CGraphicElement *pGE)
{
	CGraphicToExcel *pG2E = new CGraphicToExcel(pGE);
	if (!mpFirstGE)
	{
		mpFirstGE = pGE;
		mpFirstG2E = pG2E;
	}
	mGraphics.AddTail(pG2E);
}
bool CGraphicsToExcel::PrepareLogName(void)
{
	CString sClass(mpFirstGE->GetClass());
	CString sPrompt(_T("Set "));
	sPrompt += sClass;
	sPrompt += " name";

	char zfName[256];
	sprintf_s(zfName,sizeof(zfName),"%s_im%d_", (LPCTSTR)mpFirstGE->msName, mpFirstG2E->miPos);
	CString sNewName(zfName);

	if (!CNameGetDialog::GetStringValue(sPrompt, sNewName))
		return false;

	msLogName = sClass + "_" + sNewName;
	return true;
}
bool CGraphicsToExcel::Print(void)
{
	int nInitialized = 0;
	POSITION pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicToExcel *pGraphic = mGraphics.GetNext(pos);
		if (pGraphic->Init())
			nInitialized++;
	}
	if (nInitialized < 1)
		return false;

	if (!PrepareLogName())
		return false;

	CCsvFile csv ("GraphicData", msLogName);
	if (!csv)
		return false;

	// Print all titles
	pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicToExcel *pGraphic = mGraphics.GetNext(pos);
		if (pGraphic->mbValid)
			pGraphic->PrintTitleLine(csv);
	}
	csv.EndLine();

	pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicToExcel *pGraphic = mGraphics.GetNext(pos);
		if (pGraphic->mbValid)
			pGraphic->PrintSecondTitleLine(csv);
	}
	csv.EndLine();

	// Print all lines
	bool bTryMore = true;
	while (bTryMore)
	{
		bTryMore = false;
		pos = mGraphics.GetHeadPosition();
		while (pos)
		{
			CGraphicToExcel *pGraphic = mGraphics.GetNext(pos);
			if (pGraphic->mbValid)
			{
				if (pGraphic->PrintNextLine(csv))
					bTryMore = true;
			}
		}
		csv.EndLine();
	}

	// Print all summaries
	csv.EndLine();
	pos = mGraphics.GetHeadPosition();
	while (pos)
	{
		CGraphicToExcel *pGraphic = mGraphics.GetNext(pos);
		if (pGraphic->mbValid)
			pGraphic->PrintSummaryLines(csv);
	}
	csv.Close();
	CMyWindows::MessBox(csv.Name(),"Data Saved");
	return true;
}


