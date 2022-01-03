#include "StdAfx.h"
#include "PositionSync.h"
#include "Position.h"

CPositionSync gPosSync;

void CPositionSync::SignUp(class CPosition* pPos)
{
	mList.AddTail(pPos);
}

void CPositionSync::Bye(class CPosition* pPosToRemove)
{
	POSITION pos = mList.GetHeadPosition();
	POSITION prevPos = pos;
	while (pos)
	{
		CPosition* pPos = mList.GetNext(pos);
		if (pPos == pPosToRemove)
		{
			mList.RemoveAt(prevPos);
			break;
		}
		prevPos = pos;
	}
}

void CPositionSync::Syn(class CPosition* pUpdatedPos)
{
	if (!pUpdatedPos || !pUpdatedPos->mbSync)
		return;

	int iRelPos = pUpdatedPos->GetCurrentRelative();
	POSITION pos = mList.GetHeadPosition();
	while (pos)
	{
		CPosition* pPos = mList.GetNext(pos);
		if ((pPos != pUpdatedPos) && (pPos->mbSync))
		{
			if (pPos->miDimension == pUpdatedPos->miDimension)
			{
				pPos->TrySetRelative(iRelPos);
			}
		}
	}
}