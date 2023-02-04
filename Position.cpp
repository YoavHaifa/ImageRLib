#include "StdAfx.h"
#include "Position.h"
#include "MetaDataBase.h"
#include "FileNamePattern.h"
#include "..\yUtils\MyMath.h"
#include "..\yUtils\MyWindows.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\XMLParse.h"
#include "..\yUtils\NameGetDialog.h"
#include "resource.h"
#include "PositionSync.h"

static FILE *upfLog = NULL;
static bool ubDebugPosition = false;
bool CPosition::umbBroadcast = true;
bool CPosition::umbBroadcastToFile = false;
UINT CPosition::umaPositionMsg[MAX_DIMENSIONS] = {0};
int CPosition::umaLastPositionSent[MAX_DIMENSIONS] = { -10000 };
bool CPosition::umbCyclicLeafing = false;

static void InitLogFile(void)
{
	if (upfLog)
		return;
	CFileNamePattern::ReadRegistry();
	if (!CFileNamePattern::umDebug)
		return;
	CString sName(CMyWindows::GetApplicationName());
	sName += "_Position";
	if (CFileNamePattern::umDebug & 0x4)
	{
		char zBuf[128];
		sprintf_s(zBuf, 128, "_%d", GetCurrentThreadId());
		sName += zBuf;
	}
	if (!upfLog)
		upfLog = CMyWindows::FOpenLogFile(sName);
}
CPosition::CPosition(const char *zName, CPosition *pInit)
: CNamedObject (zName)
, miFirst(0)
, miLast(0)
, miInitial(-1)
, mbFirstSeen(false)
, mbLastSeen(false)
, miCurrent(0)
, mStep(1)
, mbLastChangeHorizontal(false)
, mbInitialized(false)
, mbSpecial(false)
, mbStayInLimits(false)
, mpfLog(NULL)
, mpNextPos(NULL)
, miSavedCurrentForLoop(-1)
, miSavedCurrent(-1)
, miDimension(0)
, mbPropagate(true)
, mbJustChecking(false)
, mbSync(false)
{
	gPosSync.SignUp(this);
	InitLogFile();
	if (upfLog)
		fprintf (upfLog, "Construct(1) with name, this = %p pInit %p name %s id %d\n", this, pInit, (const char*)msName, mUId);
	if (pInit)
	{
		miFirst = pInit->miFirst;
		miLast = pInit->miLast;
		mbFirstSeen = pInit->mbFirstSeen;
		mbLastSeen = pInit->mbLastSeen;
		miCurrent = pInit->miCurrent;
		miInitial = pInit->miInitial;
		mbInitialized = pInit->mbInitialized;
		mbSpecial = pInit->mbSpecial;
		mbStayInLimits = pInit->mbStayInLimits;
		if (upfLog)
			fprintf (upfLog, "Construct(1) pInit (%d %d %d)\n", miLast, miCurrent, miLast);
	}
	OnChange();
}
CPosition::CPosition(CXMLParseNode *pPositionXml)
: CNamedObject (pPositionXml)
, miFirst(0)
, miLast(0)
, miInitial(-1)
, mbFirstSeen(false)
, mbLastSeen(false)
, miCurrent(0)
, mStep(1)
, mbLastChangeHorizontal(false)
, mbInitialized(false)
, mbSpecial(false)
, mbStayInLimits(false)
, mpfLog(NULL)
, mpNextPos(NULL)
, miSavedCurrentForLoop(-1)
, miSavedCurrent(-1)
, miDimension(0)
, mbPropagate(true)
, mbJustChecking(false)
, mbSync(false)
{
	gPosSync.SignUp(this);
	pPositionXml->GetValue("first", miFirst);
    pPositionXml->GetValue("current", miCurrent);
    pPositionXml->GetValue("last", miLast);
    pPositionXml->GetValue("step", mStep);
	InitLogFile();
	if (upfLog)
		fprintf (upfLog, "Construct(2) from XML, this = %p name %s id %d\n", this, (const char*)msName, mUId);
}
CPosition::CPosition(CPosition &other)
: CNamedObject (other.msName)
, miFirst(other.miFirst)
, miLast(other.miLast)
, miInitial(other.miInitial)
, mbFirstSeen(true)
, mbLastSeen(true)
, miCurrent(other.miCurrent)
, mStep(other.mStep)
, mbLastChangeHorizontal(other.mbLastChangeHorizontal)
, mbInitialized(true)
, mbSpecial(other.mbSpecial)
, mbStayInLimits(true)
, mpfLog(NULL)
, mpNextPos(NULL)
, miSavedCurrentForLoop(-1)
, miSavedCurrent(-1)
, miDimension(0)
, mbPropagate(true)
, mbJustChecking(false)
, mbSync(false)
{
	gPosSync.SignUp(this);
	InitLogFile();
	if (upfLog)
		fprintf (upfLog, "Construct(3) from Other, this = %p name %s id %d\n", this, (const char*)msName, mUId);
}
CPosition::~CPosition(void)
{
	gPosSync.Bye(this);
	if (upfLog)
	{
		fprintf (upfLog, "Destruct === this %p name %s\n", this, (const char*)msName);
		fflush (upfLog);
	}
}
bool CPosition::AllowsSync()
{
	return true;
}
void CPosition::SetLeafRange(int iFirst, int iLast)
{
    miFirst = iFirst;
    miLast = iLast;
    CMyMath::Clip (miFirst, miCurrent, miLast);
	mbStayInLimits = true;
	mbFirstSeen = true;
	mbLastSeen = true;
	mbInitialized = true;
}
bool CPosition::TryNext(void)
{
    mbLastChangeHorizontal = false;

    if (mbStayInLimits && mbLastSeen && (miCurrent >= miLast))
    {
		if (umbCyclicLeafing && !mbJustChecking)
		{
			miCurrent = miFirst;
		}
		else
		{
			PrintLastImage();
			return false;
		}
    }
	else
	{
		miCurrent += mStep;
		if (miCurrent > miLast)
		{
			if (umbCyclicLeafing && !mbJustChecking)
				miCurrent = miFirst;
			else if (mbStayInLimits)
				miCurrent = miLast;
		}
	}
	gPosSync.Syn(this);
	OnChange();
    return true;
}
bool CPosition::Next(void)
{
	return TryNext();
	/*
    mbLastChangeHorizontal = false;

    if (mbStayInLimits && mbLastSeen && (miCurrent >= miLast))
    {
		PrintLastImage();
        return false;
    }

    miCurrent += mStep;
	if (mbStayInLimits && miCurrent > miLast)
		miCurrent = miLast;
	gPosSync.Syn(this);
	OnChange();
    return true;*/
}

bool CPosition::Prev(void)
{
	return TryPrev();
	/*
    mbLastChangeHorizontal = false;

    if (mbStayInLimits && mbFirstSeen && miCurrent <= miFirst)
    {
		PrintFirstImage();
        return false;
    }

    miCurrent -= mStep;
	if (mbStayInLimits && miCurrent < miFirst)
		miCurrent = miFirst;
	gPosSync.Syn(this);
	OnChange();
    return true;*/
}
bool CPosition::TryPrev(void)
{
    mbLastChangeHorizontal = false;

    if (mbStayInLimits && mbFirstSeen && miCurrent <= miFirst)
    {
		if (umbCyclicLeafing && !mbJustChecking)
		{
			miCurrent = miLast;
		}
		else
		{
			PrintFirstImage();
			return false;
		}
    }
	else
	{
		miCurrent -= mStep;
		if (miCurrent < miFirst)
		{
			if (umbCyclicLeafing && !mbJustChecking)
				miCurrent = miLast;
			else if (mbStayInLimits)
				miCurrent = miFirst;
		}
	}
	gPosSync.Syn(this);
	OnChange();
	return true;
}

bool CPosition::First(void)
{
    if (miCurrent <= miFirst)
    {
		PrintFirstImage();
        return false;
    }
    miCurrent = miFirst;
	gPosSync.Syn(this);
    OnChange();
    return true;
}

bool CPosition::Last(void)
{
    if (miCurrent >= miLast)
    {
		PrintLastImage();
        return false;
    }
    miCurrent = miLast;
	gPosSync.Syn(this);
	OnChange();
    return true;
}
CString CPosition::GetText(void)
{
    char zBuf[128];
    sprintf_s (zBuf, 128, "%d/%d", (miCurrent-miFirst+mStep)/mStep, (miLast-miFirst+mStep)/mStep);
    return CString(zBuf);
}
int CPosition::GetTextSize(void)
{
	if (mStep < 1)
		return 70;
	int size = 60;
	int nSteps = (miLast-miFirst+mStep)/mStep;
	int level = 10;
	while (nSteps >= level)
	{
		size += 10;
		level *= 10;
	}
	return size;
}
void CPosition::SaveState(class CXMLDump & xmlDump)
{
	if (upfLog)
	{
		fprintf (upfLog, "<SaveState> %s\n", (const char*)msName);
		Print(upfLog);
	}

    CXMLDumpScope scope ("position", xmlDump);
    CNamedObject::SaveState(xmlDump);
    if (mDumpCount)
        return;

    xmlDump.Write ("first", miFirst);
    xmlDump.Write ("current", miCurrent);
    xmlDump.Write ("last", miLast);
	if (mStep != 1)
		xmlDump.Write ("step", mStep);
	if (mbSpecial)
		xmlDump.Write("b_special", mbSpecial);
	if (umaPositionMsg[0])
		xmlDump.Write("position_msg_0", umaPositionMsg[0]);
	if (mpNextPos)
		xmlDump.Write ("next", mpNextPos->Name());
}

void CPosition::SetFromXml(CXMLParseNode * pPositionXml)
{
    pPositionXml->GetValue ("current", miCurrent);
	OnChange();
}
bool CPosition::TrySetCurrent(int i)
{
	if (i < miFirst)
		return false;
	if (i > miLast)
		return false;
	SetCurrent(i);
	return true;
}
bool CPosition::TrySetRelative(int iRelative)
{
	int i = miFirst + iRelative * mStep;
	return TrySetCurrent(i);
}
bool CPosition::SetCurrent(int i)
{
    if (mbInitialized && (i == miCurrent))
		return true;

    miCurrent = i;
	if (!mbInitialized)
	{
		miFirst = i;
		miLast = i;
		mbInitialized = true;
	}
	gPosSync.Syn(this);
	OnChange();
	//if (upfLog)
	//	fprintf (upfLog, "<SetCurrent> %s %d\n", msName, i);
	return true;
}
void CPosition::SetFirst(void)
{
	if (!mbFirstSeen || (miCurrent < miFirst))
	{
		miFirst = miCurrent;
		mbFirstSeen = true;
	}
}
void CPosition::SetFirst(int iNewFirst)
{
	miFirst = iNewFirst;
	mbFirstSeen = true;
}
void CPosition::SetLast(void)
{
	if (!mbLastSeen || (miCurrent > miLast))
	{
		miLast = miCurrent;
		mbLastSeen = true;
	}
}
void CPosition::SetLast(int iNewLast)
{
	miLast = iNewLast;
	mbLastSeen = true;
}
void CPosition::SetNotLast(void)
{
	mbLastSeen = false;
}
void CPosition::SetSpecial(void)
{
	mbSpecial = true;
	if (upfLog)
		fprintf (upfLog, "<SetSpecial> %s\n", (const char*)Name());
}
void CPosition::OnChange (void)
{
	if (upfLog)
		fprintf (upfLog, "<OnChange %d> %s (%d %d %d)\n", miUpdate, (const char*)Name(), miFirst, miCurrent, miLast);

	if ((mbLastSeen && (miCurrent > miLast)) || (mbFirstSeen && (miCurrent < miFirst)))
	{
		static int nErrors = 0;
		nErrors++;
		if (nErrors == 1 || CFileNamePattern::umpfLog)
		{
			CString sErrorMsg;
			char zBuf[256];
			sprintf_s(zBuf, 256, "<CPosition::OnChange> first %d current %d last %d", miFirst, miCurrent, miLast);
			sErrorMsg = zBuf;
			sprintf_s(zBuf, 256, "\r\n - Position Name %s", (const char*)Name());
			//sprintf_s(zBuf, 256, "\r\nPosition Name %s\r\n", Name());
			sErrorMsg += zBuf;


			if (nErrors == 1)
			{
				CString sTitle (CMyWindows::GetApplicationName() + " Position Error");
				CMyWindows::MessBox(sErrorMsg, sTitle);
			}
			if (CFileNamePattern::umpfLog)
				fprintf (CFileNamePattern::umpfLog, "<CPosition::OnChange> ERROR %s\n\n",
					(const char*)sErrorMsg);
		}
	}
	if (!mbLastSeen && (miCurrent > miLast))
		miLast = miCurrent;
	if (!mbFirstSeen && (miCurrent < miFirst))
		miFirst = miCurrent;

	if (umbBroadcast && miDimension >= 0 && mbInitialized && !mbJustChecking)
	{
		if (miDimension == 0 && umbBroadcastToFile)
		{
			if (umaLastPositionSent[miDimension] != miCurrent)
			{
				CLogFile fLog("ImageR", "ImagePos");
				fprintf(fLog.mpf, "%d\n", miCurrent);
				umaLastPositionSent[miDimension] = miCurrent;
			}
		}
		else
		{
			RegisterMessage(miDimension);
			if (umaPositionMsg[miDimension] && (umaLastPositionSent[miDimension] != miCurrent))
			{
				static int count = 0;
				count++;
				umaLastPositionSent[miDimension] = miCurrent;
				WPARAM wParam = miCurrent;
				//PostMessage(HWND_BROADCAST, umPositionMsg, wParam, mUId);
				CMyWindows::PostMessageToClient(umaPositionMsg[miDimension], wParam, mUId);
				if (upfLog)
					fprintf (upfLog, "<OnChange> %s(%d) Broadcast(%d) msg %d pos %d\n", 
						(const char*)Name(), mUId, count, umaPositionMsg[miDimension], (int)wParam);
			}
		}
	}

    CNamedObject::OnChange();

	/*
	POSITION pos = mDataList.GetHeadPosition();
	while (pos)
	{
		CNamedObject *pUser = mDataList.GetNext(pos);
		if (pUser->IsMetaData())
		{
			CMetaDataBase *pData = (CMetaDataBase *)pUser;
			pData->OnPositionChange();
		}
	} */
}
int CPosition::GetNFiles(void)
{
	if (miLast < miFirst)
		return 0;
	if (mStep > 1)
		return (miLast - miFirst) / mStep + 1;
	return miLast - miFirst + 1;
}
void CPosition::SetNFiles(int n)
{
	if (miLast >= miFirst + n)
		miLast = miFirst + n - 1;
	if (miCurrent > miLast)
	{
		miCurrent = miLast;
		gPosSync.Syn(this);
	}
	OnChange();
}
int CPosition::GetCurrentRelative(void)
{
	if (mStep > 0)
		return (miCurrent - miFirst) / mStep;
	return miCurrent - miFirst;
}
int CPosition::Relative2Index(int iRelative)
{
	int i = miFirst + iRelative * mStep;
	if (i < miFirst)
		i = miFirst;
	if (i > miLast)
		i = miLast;
	return i;
}
void CPosition::Print (FILE *pf)
{
	fprintf (pf, "<CPosition::Print> %s\n", (const char*)msName);
	fprintf (pf, "first %d current %d last %d\n", miFirst, miCurrent, miLast);
	fprintf (pf, "miInitial %d\n", miInitial);
	if (mStep != 1)
		fprintf (pf, "mStep %d\n", mStep);
	fprintf (pf, "------------------\n");
}
int CPosition::ClipAndSetCurrent(int iWanted)
{
	if (iWanted < miFirst)
		iWanted = miFirst;
	else if (iWanted > miLast)
		iWanted = miLast;
	else if (mStep > 1)
	{
		int iRelative = (iWanted - miFirst) / mStep;
		iWanted = miFirst + iRelative * mStep;
	}
	SetCurrent(iWanted);
	return iWanted;
}
int CPosition::GetMiddle(void)
{
	if (mStep)
	{
		int nSteps = (miLast - miFirst) / mStep;
		return miFirst + (nSteps / 2) * mStep;
	}
	return (miFirst + miLast) / 2;
}
void CPosition::SetBroadcast(void)
{
	umbBroadcast = true;
	umbBroadcastToFile = false;
}
void CPosition::SetBroadcastToFile(void)
{
	umbBroadcast = true;
	umbBroadcastToFile = true;
}
void CPosition::RegisterMessage(int iDimension)
{
	if (iDimension < 0 || umaPositionMsg[iDimension])
		return;
	char zBuf[128];
	sprintf_s(zBuf,sizeof(zBuf), "ImageRPosition%d", iDimension);
	umaPositionMsg[iDimension] = RegisterWindowMessage(zBuf);
}
void CPosition::PrintFirstImage(void)
{
	static CString usFirst;
	if (usFirst.IsEmpty())
		usFirst.LoadString(IDS_FIRST_IMAGE);
	CMyWindows::PrintStatus(usFirst);
}
void CPosition::PrintLastImage(void)
{
	static CString usLast;
	if (usLast.IsEmpty())
		usLast.LoadString(IDS_LAST_IMAGE);
	CMyWindows::PrintStatus(usLast);
}
bool CPosition::StartLoop(void)
{
	miSavedCurrentForLoop = miCurrent;
	mbJustChecking = true;
	return SetCurrent(miFirst);
}
bool CPosition::StartReverseLoop(void)
{
	miSavedCurrentForLoop = miCurrent;
	mbJustChecking = true;
	return SetCurrent(miLast);
}
bool CPosition::EndLoop(void)
{
	mbJustChecking = false;
	return SetCurrent(miSavedCurrentForLoop);
}
bool CPosition::LoopNext(int maxLevels)
{
	if (mStep > 0)
	{
		if (miCurrent + mStep <= miLast)
			return SetCurrent (miCurrent + mStep);
	}
	else if (mStep < 0)
	{
		if (miCurrent + mStep >= miLast)
			return SetCurrent (miCurrent + mStep);
	}

	if (mpNextPos && (maxLevels != 0))
	{
		if (mpNextPos->LoopNext(maxLevels - 1))
			return SetCurrent(miFirst);
	}

	return false;
}
bool CPosition::LoopPrev(void)
{
	if (mStep > 0)
	{
		if (miCurrent - mStep >= miFirst)
			return SetCurrent (miCurrent - mStep);
	}
	else if (mStep < 0)
	{
		if (miCurrent - mStep <= miFirst)
			return SetCurrent (miCurrent - mStep);
	}

	if (mpNextPos && mpNextPos->LoopPrev())
		return SetCurrent(miLast);

	return false;
}
bool CPosition::SetRelative(int iRelative)
{
	int iToSet = miFirst + iRelative * mStep;
	return SetCurrent(iToSet);;
}
void CPosition::SaveCurrentPosition(void)
{
	miSavedCurrent = miCurrent;
}
void CPosition::RestoreSavedPosition(void)
{
	miCurrent = miSavedCurrent;
}
void CPosition::InitForCheckRange(void)
{
	mbStayInLimits = false;
	mbLastSeen = false;
	mbFirstSeen = false;
}
bool CPosition::SelectSubset(int & oiFirst, int & oiLast, int & oStep)
{
	oiFirst = miFirst;
	oiLast = miLast;
	oStep = mStep;
	if (!CNameGetDialog::GetIntValue("Select first", oiFirst))
		return false;
	if (!CNameGetDialog::GetIntValue("Select last", oiLast))
		return false;
	int delta = oiLast - oiFirst;
	if (abs(delta) < 2)
		oStep = 1;
	else
	{
		if (!CNameGetDialog::GetIntValue("Select step", oStep))
			return false;
	}
	if (oStep == 0)
		oStep = 1;

	if (oiLast < oiFirst)
	{
		if (oStep > 0)
			oStep = - oStep;
	}
	return true;
}
