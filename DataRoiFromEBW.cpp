#include "StdAfx.h"
#include "DataRoiFromEBW.h"
#include "LinesTable.h"
#include "..\yUtils\XMLParse.h"

CDataRoiFromEBW::CDataRoiFromEBW(const char *zName, COLORREF color, const char *zfName)
: CDataRoi(NULL, zName, color)
, msFileName(zfName)
, mpLinesTable(NULL)
, mMinX(0)
, mMaxX(0)
, mMinY(0)
, mMaxY(0)
{
	mbConnectLastAndFirst = true;

	if (!zfName)
		return;

	CXMLParse xmlParse(zfName);
	CXMLParseNode *pRoot = xmlParse.GetRoot();
	if (!pRoot)
		return;

	/*CXMLParseNode *pLinesNode = pRoot->GetDFS("lines_table");
	if (pLinesNode)
	{
		mpLinesTable = new CLinesTable(pLinesNode);
		mpLinesTable->GetXRange(mMinX, mMaxX);
		mpLinesTable->GetYRange(mMinY, mMaxY);
	}
	mpLinesTable->Print("After Parse from XML"); */

	CXMLParseNode *pNLinesNode = pRoot->GetDFS("n_lines");
	if (pNLinesNode)
		pNLinesNode->GetValue(mnLines);

	InitFromXml(NULL, pRoot);
	OnChange();
	if (mpLinesTable)
		mpLinesTable->Print("After AdjustToGE on CDataRoiFromEBW construct");
}

CDataRoiFromEBW::~CDataRoiFromEBW(void)
{
}
void CDataRoiFromEBW::OnChange (void)
{
	if (mnLines > 0)
	{
		if (!mpLinesTable)
			mpLinesTable = new CLinesTable;

		mpLinesTable->AdjustToGE(mnLines, this);
		mpLinesTable->GetXRange(mMinX, mMaxX);
		mpLinesTable->GetYRange(mMinY, mMaxY);
	}

	CDataRoi::OnChange();
}
bool CDataRoiFromEBW::GetCenter(int &outX, int &outY)
{
	if (!mpLinesTable)
		return false;

	outX = (mMinX + mMaxX) / 2;
	outY = (mMinY + mMaxY) / 2;
	if (outX < 0)
	{
		CMyWindows::MessBox("Illegal CDataRoiFromEBW", "SW Error");
	}
	return true;
}
bool CDataRoiFromEBW::GetSize(int &outSizeX, int &outSizeY)
{
	if (!mpLinesTable)
		return false;

	outSizeX = mMaxX - mMinX + 1;
	outSizeY = mMaxY - mMinY + 1;
	return true;
}
void CDataRoiFromEBW::Print(FILE * pf)
{
	CLogFile log;
	if (!pf)
	{
		CString sLogName(Name());
		sLogName += "_DataRoiFromEBW";
		log.Open(sLogName);
		pf = log.mpf;
	}

	if (pf)
	{
		CDataRoi::Print(pf);
		if (mpLinesTable)
			mpLinesTable->Print("DataRoiPrint->LinesTable", pf);
		else
			CMyWindows::MessBox("<CDataRoiFromEBW::Print> No Lines Table", "SW Error");
	}
}
