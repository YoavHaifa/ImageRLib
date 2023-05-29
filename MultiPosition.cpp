#include "StdAfx.h"
#include "MultiPosition.h"
#include "Position.h"
#include "MetaDataBase.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\XMLParse.h"

CMultiPosition::CMultiPosition(CMetaDataBase *pData)
: mpData(pData)
, mpCurrentPosition(NULL)
, miLoop(-1)
, msType(_T("General"))
{
}
CMultiPosition::~CMultiPosition(void)
{
	Clear();
}
void CMultiPosition::Clear(void)
{
	while (!mPositionsList.IsEmpty())
	{
		delete mPositionsList.GetTail();
		mPositionsList.RemoveTail();
	}
}
int CMultiPosition::GetNDataUnits(void)
{
	int nUnits = 1;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		nUnits *= pPos->GetNFiles();
	}
	return nUnits;
}
void CMultiPosition::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope scope ("multi_position", xmlDump);
	xmlDump.Write("type",msType);
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->SaveState(xmlDump);
	}
}
void CMultiPosition::RestoreState(CXMLParseNode* pMultiPos)
{
	CXMLParseNode* pPosNode = pMultiPos->GetFirst("position");
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos && pPosNode)
	{
		CPosition* pPos = mPositionsList.GetNext(pos);
		pPos->SetFromXml(pPosNode);
		pPosNode = pMultiPos->GetNext("position", pPosNode);
	}
}
int CMultiPosition::GetRelativePosition(void)
{
	int multiplier = 1;
	int iRelative = 0;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		int iLocal = (pPos->miCurrent - pPos->miFirst) / pPos->mStep;
		iRelative += iLocal * multiplier;
		multiplier *= pPos->GetNFiles();
	}
	return iRelative;
}
int CMultiPosition::ComputeRelativePosition(int iPos0, int iPos1, int iPos2, int iPos3)
{
	int multiplier = 1;
	int iRelative = 0;
	int iPos = 0;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		int iCurrent = pPos->miCurrent;
		switch (iPos)
		{
		case 0:
			if (iPos0 >= 0)
				iCurrent = iPos0;
			break;
		case 1:
			if (iPos1 >= 0)
				iCurrent = iPos1;
			break;
		case 2:
			if (iPos2 >= 0)
				iCurrent = iPos2;
			break;
		case 3:
			if (iPos3 >= 0)
				iCurrent = iPos3;
			break;
		}
		int iLocal = (iCurrent - pPos->miFirst) / pPos->mStep;
		iRelative += iLocal * multiplier;
		multiplier *= pPos->GetNFiles();
		iPos++;
	}
	return iRelative;
}
bool CMultiPosition::SetRelativePosition(int iRelative)
{
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		int n = pPos->GetNFiles();
		int iCurrent = iRelative % n;
		if (!pPos->SetRelative(iCurrent))
			return false;
		iRelative /= n;
	}
	return true;
}
bool CMultiPosition::SetCurrentPosition(int iCurrent, int iPos)
{
	CPosition *pPos = GetPosition(iPos);
	if (!pPos)
		return false;

	return pPos->SetCurrent(iCurrent);
}
void CMultiPosition::Add(CPosition * pPosition, int iAt)
{
	// Connect to previous
	if (!mPositionsList.IsEmpty())
	{
		if (iAt < 0)
		{
			CPosition *pLast = mPositionsList.GetTail();
			pLast->SetNextDim(pPosition);
		}
		else if (iAt > 0)
		{
			CPosition *pPrev = GetPosition(iAt - 1);
			if (pPrev)
			{
				pPosition->SetNextDim(pPrev->GetNextDim());
				pPrev->SetNextDim(pPosition);
			}
		}
	}

	if (iAt < 0 || iAt >= mPositionsList.GetSize())
	{
		mPositionsList.AddTail(pPosition);
	}
	else if (iAt == 0)
	{
		pPosition->SetNextDim(mPositionsList.GetHead());
		mPositionsList.AddHead(pPosition);
	}
	else
	{
		int count = 0;
		POSITION pos = mPositionsList.GetHeadPosition();
		while (pos)
		{
			mPositionsList.GetNext(pos);
			if (count++ == iAt)
			{
				mPositionsList.InsertBefore(pos, pPosition);
				break;
			}
		}
	}

	mpData->AddCheck(pPosition);
	FixDimensions();
}
bool CMultiPosition::SetAt(int i, CPosition * pPosition)
{
	if (!pPosition)
		return false;

	if (i >= mPositionsList.GetSize())
	{
		Add(pPosition);
		return true;
	}

	CPosition *pPrev = NULL;
	int count = 0;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		POSITION curPos = pos;
		CPosition *pCurPos = mPositionsList.GetNext(pos);
		if (count++ == i)
		{
			if (pCurPos == pPosition)
				return false; // It is already there
			
			mpData->RemoveCheck(pCurPos);
			delete pCurPos;

			mPositionsList.SetAt(curPos, pPosition);
			mpData->AddCheck (pPosition);
			if (pPrev)
				pPrev->SetNextDim(pPosition);
			FixDimensions();
			return true;
		}
		pPrev = pCurPos;
	}
	return false;
}
CPosition * CMultiPosition::GetPosition(void)
{
	if (mPositionsList.IsEmpty())
		return NULL;
	return mPositionsList.GetHead();
}
CPosition * CMultiPosition::GetPosition(int i)
{
	if (mPositionsList.IsEmpty())
		return NULL;

	int count = 0;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pCurPos = mPositionsList.GetNext(pos);
		if (count++ == i)
			return pCurPos;
	}
	return NULL;
}
bool CMultiPosition::HasPosition(void)
{
	return !mPositionsList.IsEmpty();
}
bool CMultiPosition::Verify(const char* zAt)
{
	if (mPositionsList.GetSize() > 10)
	{
		CString s(zAt);
		CMyWindows::MessBox(s + " Positions List Corrupted", "SW Error");
		return false;
	}
	if (mPositionsList.IsEmpty())
	{
		CString s(zAt);
		CMyWindows::MessBox(s + " Positions List Empty", "SW Error");
		return false;
	}
	return true;
}
int CMultiPosition::StartLoopI(void)
{
	if (!Verify("CMultiPosition_StartLoopI"))
	{
		miLoop = -1;
		return -1;
	}

	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->StartLoop();
	}
	miLoop = 0;
	return miLoop;
}
int CMultiPosition::StartReverseLoopI(void)
{
	if (mPositionsList.IsEmpty())
		miLoop = -1;
	else
	{
		POSITION pos = mPositionsList.GetHeadPosition();
		while (pos)
		{
			CPosition *pPos = mPositionsList.GetNext(pos);
			pPos->StartReverseLoop();
		}
		miLoop = 0;
	}
	return miLoop;
}
int CMultiPosition::LoopNext(int maxLevels)
{
	if (mPositionsList.IsEmpty())
	{
		miLoop = -1;
		return miLoop;
	}
	CPosition *pFirstPos = mPositionsList.GetHead();
	if (pFirstPos->LoopNext(maxLevels))
	{
		miLoop++;
		return miLoop;
	}
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->EndLoop();
	}
	miLoop = -1;
	return miLoop;
}
int CMultiPosition::LoopPrev(void)
{
	if (mPositionsList.IsEmpty())
	{
		miLoop = -1;
		return miLoop;
	}
	CPosition *pFirstPos = mPositionsList.GetHead();
	if (pFirstPos->LoopPrev())
	{
		miLoop++;
		return miLoop;
	}
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->EndLoop();
	}
	miLoop = -1;
	return miLoop;
}
bool CMultiPosition::Scroll(int iDim, bool bForward, bool *pbPropagate)
{
	if (iDim >= mPositionsList.GetSize())
		return false;

	CPosition *pPosition = GetPosition(iDim);
	if (!pPosition)
		return false;

	bool bChanged = false;
	if (bForward)
		bChanged = pPosition->Next();
	else
		bChanged = pPosition->Prev();

	if (bChanged && pbPropagate)
		*pbPropagate = pPosition->mbPropagate;
	return bChanged;
}
void CMultiPosition::PropagateLeaf(CMultiPosition &other, int iDim)
{
	if (mPositionsList.IsEmpty())
		return;
	if (msType != other.msType)
		return;

	if (mPositionsList.GetSize() == other.mPositionsList.GetSize())
	{
		CPosition *pOtherPos = other.GetPosition(iDim);
		if (!pOtherPos)
			return;
		int iRelative = pOtherPos->GetCurrentRelative();
		CPosition *pMyPosition = GetPosition(iDim);
		pMyPosition->TrySetRelative(iRelative);
	}
}
void CMultiPosition::PropagateMultiPos(CMultiPosition &other)
{
	if (mPositionsList.IsEmpty() || other.mPositionsList.IsEmpty())
		return;
	if (msType != other.msType)
		return;

	POSITION pos = mPositionsList.GetHeadPosition();
	POSITION opos = other.mPositionsList.GetHeadPosition();
	while (pos && opos)
	{
		CPosition *pMyPosition = mPositionsList.GetNext(pos);
		CPosition *pOtherPos = other.mPositionsList.GetNext(opos);
		int iRelative = pOtherPos->GetCurrentRelative();
		pMyPosition->TrySetRelative(iRelative);
	}
}
void CMultiPosition::AdjustPosition(CMultiPosition &other)
{
	if (mPositionsList.IsEmpty())
		return;
	if (msType != other.msType)
		return;

	int iDim = 0;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pMyPosition = mPositionsList.GetNext(pos);
		CPosition *pOtherPos = other.GetPosition(iDim++);
		if (!pOtherPos)
			break;
		int iRelative = pOtherPos->GetCurrentRelative();
		pMyPosition->TrySetRelative(iRelative);
	}
}
void CMultiPosition::SetLike(CMultiPosition &other)
{
	Clear();
	int iDim = 0;
	CPosition *pOtherPos = other.GetPosition(iDim++);
	while (pOtherPos)
	{
		CPosition *pNew = new CPosition(*pOtherPos);
		Add(pNew);
		pOtherPos = other.GetPosition(iDim++);
	}
}
void CMultiPosition::AddFirst(class CPosition *pPosition)
{
	if (!mPositionsList.IsEmpty())
		pPosition->SetNextDim(mPositionsList.GetHead());

	mPositionsList.AddHead(pPosition);
	mpData->AddCheck(pPosition);
	FixDimensions();
}
void CMultiPosition::SaveCurrentPosition(void)
{
	if (mPositionsList.IsEmpty())
		return;

	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->SaveCurrentPosition();
	}
}
void CMultiPosition::RestoreSavedPosition(void)
{
	if (mPositionsList.IsEmpty())
		return;

	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->RestoreSavedPosition();
	}
}
int CMultiPosition::GetNDimensions(void)
{
	return (int)mPositionsList.GetSize();
}
void CMultiPosition::FixDimensions(void)
{
	if (mPositionsList.IsEmpty())
		return;

	int iDim = 0;
	POSITION pos = mPositionsList.GetHeadPosition();
	while (pos)
	{
		CPosition *pPos = mPositionsList.GetNext(pos);
		pPos->miDimension = iDim++;
		pPos->OnChange();
	}
}
void CMultiPosition::SetSyncPosition()
{
	if (mPositionsList.IsEmpty())
		return;
		
	CPosition *pPos = mPositionsList.GetHead();
	if (pPos->AllowsSync())
		pPos->mbSync = true;
}