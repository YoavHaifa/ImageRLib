#include "StdAfx.h"
#include "MyImage.h"
#include "..\yUtils\MyMath.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\FileName.h"
#include "..\yUtils\MyWindows.h"
#include "MetaDataBase.h"
#include "Rebm.h"
#include "resource.h"
#include <math.h>
#include <algorithm>

CString CMyImage::umsDumpDir("");
int CMyImage::umDebug = 0;
FILE *CMyImage::umpfLog = NULL;
bool CMyImage::umbWarnOnDumpFailure = true;
int CMyImage::umCursorEnvironmentHalfSize4Stat = 8;
CString CMyImage::umsLastSavedImageName("");

unsigned int CMyImage::maDataSizes[MAX_MI_DATA_TYPE] = 
{
    0,
    sizeof(short),
    sizeof(WORD),
    sizeof(int),
    sizeof(DWORD),
    sizeof(float),
    sizeof(S_RGB),
    sizeof(bool),
    sizeof(char)
};
S_RGB::S_RGB(long value)
{
	RGB[0] = (unsigned char)value;
	RGB[1] = (unsigned char)(value >> 8);
	RGB[1] = (unsigned char)(value >> 16);
}
S_RGB::operator int ()
{
    return RGB[0] + (RGB[1] << 8) + (RGB[2] << 16);
}
S_RGB & S_RGB::operator = (int n)
{
    for (int i = 0; i < 3; i++)
        RGB[i] = (unsigned char)n;
    return *this;
}
void CMyImage::SSharedMemHeader::PrintNamedZBuf(FILE *pf, const char *zBuf, const char *zName)
{
	if (zBuf[0])
		fprintf (pf, "%20s    %s\n", zName, zBuf);
}
void CMyImage::SSharedMemHeader::Print(FILE *pf)
{
	if (!pf)
		return;
	fprintf (pf, "mMagic             0x%x\n", mMagic);
	fprintf (pf, "mVersion           %d\n", mVersion);
	if (mMagic && (mVersion != umVersion))
		CMyWindows::MessBox("Image Shared Header Version may be wrong", "Warning");

	fprintf (pf, "mDataOffset        %d\n", mDataOffset);
	fprintf (pf, "mSpecialHeaderOffset %d\n", mSpecialHeaderOffset);
	fprintf (pf, "mDataType          %d\n", mDataType);
	fprintf (pf, "mPixelByteLen      %d\n", mPixelByteLen);
	fprintf (pf, "mnLines            %d\n", mnLines);
	fprintf (pf, "mnCols             %d\n", mnCols);
	fprintf (pf, "mnPages            %d\n", mnPages);
	fprintf (pf, "mIndex             %d\n", mIndex);
	fprintf (pf, "mbVolume           %d\n", mbVolume);
	fprintf (pf, "miFirst            %d\n", miFirst);
	fprintf (pf, "miLast             %d\n", miLast);
	fprintf (pf, "mStep              %d\n", mStep);
	fprintf (pf, "mColor             0x%x\n", mColor);
	fprintf (pf, "mFirstBedPos       %f\n", mFirstBedPos);
	fprintf (pf, "mSecondBedPos      %f\n", mSecondBedPos);
	fprintf (pf, "mMmPerPixelWidth   %f\n", mMmPerPixelWidth);
	fprintf (pf, "mMmPerPixelHeight  %f\n", mMmPerPixelHeight);
	fprintf (pf, "mbSuspended        %d\n", (int)mbSuspended);
	fprintf (pf, "mbDisableColors    %d\n", (int)mbDisableColors);
	fprintf (pf, "mStep              %d\n", mStep);
	fprintf (pf, "mDebug             %d\n", mDebug);
	if (mbMip)
		fprintf (pf, "mbMip              %d\n", (int)mbMip);
    mSync.Print(pf);
	PrintNamedZBuf(pf, mzPattern, "Pattern");
	PrintNamedZBuf(pf, mzCommand, "Command");
	PrintNamedZBuf(pf, mzName, "Name");
	PrintNamedZBuf(pf, mzWindowName, "WindowName");
	PrintNamedZBuf(pf, mzPositionName, "PositionName");
	PrintNamedZBuf(pf, mzGraphicName, "GraphicName");
	PrintNamedZBuf(pf, mzDescription, "Description");
	PrintNamedZBuf(pf, mzText, "Text");
}
void CMyImage::SSharedMemHeader::SaveStateOfBuf(class CXMLDump & xmlDump, const char *zBuf, const char *zName)
{
	if (zBuf[0])
		xmlDump.Write(zName,zBuf);
}
void CMyImage::SSharedEntryHeader::SaveState(class CXMLDump & xmlDump, const char *zText)
{
	if (zText)
	{
		CXMLDumpScope graph(zText,xmlDump);
		SaveState(xmlDump);
	}
	else
	{
		if (miWriteStart != miWriteEnd)
			xmlDump.Write("miWriteStart",miWriteStart);
		xmlDump.Write("miWriteEnd",miWriteEnd);
		if (miReadStart != miReadEnd)
			xmlDump.Write("miReadStart",miReadStart);
		if (miReadEnd != 0)
			xmlDump.Write("miReadEnd",miReadEnd);
	}
}
void CMyImage::SSharedMemHeader::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope graph("SSharedMemHeader",xmlDump);

	xmlDump.Write("header_version",umVersion);
	xmlDump.Write("mnLines",mnLines);
	xmlDump.Write("mnCols",mnCols);
	xmlDump.Write("mnPages",mnPages);
	xmlDump.Write("miFirst",miFirst);
	xmlDump.Write("mStep",mStep);
	xmlDump.Write("miLast",miLast);
	xmlDump.Write("mIndex",mIndex);
	if (mbSuspended)
		xmlDump.Write("mbSuspended",mbSuspended);
	xmlDump.Write("mDataOffset",mDataOffset);
	if (mbDisableColors)
		xmlDump.Write("mbDisableColors",mbDisableColors);
	xmlDump.Write("mFirstBedPos", mFirstBedPos);
	xmlDump.Write("mSecondBedPos", mSecondBedPos);
	xmlDump.Write("mMmPerPixelWidth", mMmPerPixelWidth);
	xmlDump.Write("mMmPerPixelHeight", mMmPerPixelHeight);
	if (mbMip)
		xmlDump.Write("mbMip", mbMip);
	if (mbCtImage)
		xmlDump.Write("mbCtImage", mbCtImage);
	if (miContextMenu)
		xmlDump.Write("miContextMenu", miContextMenu);
	if (mId)
		xmlDump.Write("mId", mId);
	if (mContourThreshold)
		xmlDump.Write("mContourThreshold", mContourThreshold);
	SaveStateOfBuf(xmlDump, mzPattern, "Pattern");
	SaveStateOfBuf(xmlDump, mzCommand, "Command");
	SaveStateOfBuf(xmlDump, mzName, "Name");
	SaveStateOfBuf(xmlDump, mzWindowName, "WindowName");
	SaveStateOfBuf(xmlDump, mzPositionName, "PositionName");
	SaveStateOfBuf(xmlDump, mzGraphicName, "GraphicName");
	SaveStateOfBuf(xmlDump, mzDescription, "Description");
	SaveStateOfBuf(xmlDump, mzText, "Text");
	mSync.SaveState(xmlDump, "mSync");
}
int CMyImage::umDumpCount = 0;

CMyImage::CMyImage(const char *zName)
: CDependant(zName)
, mpHeader(NULL)
, mnLines(0)
, mnCols(0)
, mnPixels(0)
, mnRealPixels(0)
, mnAllocated(0)
, mMmPerPixelWidth(1.0f)
, mMmPerPixelHeight(1.0f)
, mColor (0)
, mIndex(0)
, mbDataAllocatedByMe(false)
, mbUpdateFailed(false)
, mbDisplayed(false)
, mpDicom(NULL)
{
	if (umDebug && !umpfLog)
	{
		static int count = 0;
		count++;
		char zBuf[128];
		sprintf_s(zBuf,128,"MyImage_%d",count);
		umpfLog = CMyWindows::FOpenLogFile(zBuf);
	}
	if(umpfLog)
	{
		fprintf(umpfLog,"<Construct My Image> %s %p\n\n", zName, this);
		fflush(umpfLog);
	}
}
CMyImage::~CMyImage(void)
{
	if(umpfLog)
	{
		fprintf(umpfLog,"<Destruct My Image> %s %p\n\n", (const char*)msName, this);
		fflush(umpfLog);
	}
}
void CMyImage::SetColor(COLORREF color) 
{
    mColor = color;
    if (mpHeader)
        mpHeader->mColor = color;
}
void CMyImage::SetContourThreshold(int threshold)
{
    if (mpHeader)
        mpHeader->mContourThreshold = threshold;
}
bool CMyImage::SetSize(int nLines, int nCols)
{
    if (nLines == mnLines && nCols == mnCols)
        return true;

    mnLines = nLines;
    mnCols = nCols;
    int nPixels = ComputeNumberOfRequiredPixels();
    if (nPixels > mnAllocated)
    {
        if (!Allocate(nPixels))
        {
            CMyWindows::MessBox("Memory Allocation Failed", msName);
            return false;
        }
        mnAllocated = nPixels;
    }

    mnPixels = nPixels;
    return true;
}
bool CMyImage::SetSizeLike(CMyImage &other)
{
	return SetSize(other.mnLines, other.mnCols);
}
CFloatCoordinates CMyImage::GetCenter()
{
	CFloatCoordinates center(GetNCols()/2.0f, GetNLines() / 2.0f);
    return center;
}
CRect CMyImage::GetCenterRect(float ratio, const CRect &validRect)
{
    float centerX = mnCols / 2.0f;
    float centerY = mnLines / 2.0f;
    float dx = centerX * ratio;
    float dy = centerY * ratio;
	CRect center((int)(centerX-dx), (int)(centerY-dy), (int)(centerX+dx), (int)(centerY+dy));

	if (center.top < validRect.top)
		center.top = validRect.top;
	if (center.bottom > validRect.bottom)
		center.bottom = validRect.bottom;
	if (center.left < validRect.left)
		center.left = validRect.left;
	if (center.right > validRect.right)
		center.right = validRect.right;

    return center;
}
CRect CMyImage::GetCenterOfRect(float ratio, const CRect &ofRect)
{
	float centerX = (ofRect.right + ofRect.left) / 2.0f;
	float centerY = (ofRect.bottom + ofRect.top) / 2.0f;
    float dx = (ofRect.right - ofRect.left) * (0.5f * ratio);
    float dy = (ofRect.bottom - ofRect.top) * (0.5f * ratio);
	CRect center((int)(centerX-dx), (int)(centerY-dy), (int)(centerX+dx), (int)(centerY+dy));

    return center;
}
CRect CMyImage::GetRectAround(CPoint coo, int n)
{
    CRect rect(coo.x - n, coo.y - n, coo.x + n, coo.y + n);
    CMyMath::Clip ((LONG)0, rect.left, (LONG)mnCols - 1);
    CMyMath::Clip (rect.left, rect.right, (LONG)mnCols);
    CMyMath::Clip ((LONG)0, rect.top, (LONG)mnLines - 1);
    CMyMath::Clip (rect.top, rect.bottom, (LONG)mnLines);
    return rect;
}
bool CMyImage::GetStatisticsPerCoo(CDataCoordinates coo, int size, 
								   float &avg, float &minVal, float &maxVal, float &sdev)
{
    CRect rect;
    rect.left = max(coo.X()-size, 0);
    rect.right = min(coo.X()+size+1, mnCols);
    rect.top = max(coo.Y()-size, 0);
    rect.bottom = min(coo.Y()+size+1, mnLines);
    int n = (rect.right - rect.left) * (rect.bottom - rect.top);
    if (n <= 1)
        return false;

	// Start min, max
	minVal = GetFloatValue (rect.top, rect.left);
	maxVal = minVal;

    // Compute Average
    float sum = 0.0f;
    for (int iLine = rect.top; iLine < rect.bottom; iLine++) 
    {
        for (int iCol = rect.left; iCol < rect.right; iCol++)
        {
			float value = GetFloatValue (iLine, iCol);
            sum += value;
			if (value < minVal)
				minVal = value;
			else if (value > maxVal)
				maxVal = value;
        }
    }
    avg = sum / n;

    // Compute Standard Deviation
    sum = 0.0f;
    for (int iLine = rect.top; iLine < rect.bottom; iLine++) 
    {
        for (int iCol = rect.left; iCol < rect.right; iCol++)
        {
            float value = GetFloatValue (iLine, iCol);
            float delta = value - avg;
            sum += delta * delta;
        }
    }
    sdev = (float)sqrt(sum / (n-1));
	return true;
}
CString CMyImage::GetStatisticsStringPerCoo(CDataCoordinates coo, CMetaDataBase *pData)
{
    CRect rect;
    rect.left = max(coo.X()-umCursorEnvironmentHalfSize4Stat, 0);
    rect.right = min(coo.X()+umCursorEnvironmentHalfSize4Stat, mnCols-1);
    rect.top = max(coo.Y()-umCursorEnvironmentHalfSize4Stat, 0);
    rect.bottom = min(coo.Y()+umCursorEnvironmentHalfSize4Stat, mnLines-1);
    int n = (rect.right - rect.left + 1) * (rect.bottom - rect.top + 1);
    if (n <= 1)
        return CString();

    // Compute Average
    float sum = 0.0f;
    for (int iLine = rect.top; iLine <= rect.bottom; iLine++) 
    {
        for (int iCol = rect.left; iCol <= rect.right; iCol++)
        {
            sum += GetFloatValue (iLine, iCol);
        }
    }
    float average = sum / n;

    // Compute Standard Deviation
    sum = 0.0f;
    for (int iLine = rect.top; iLine <= rect.bottom; iLine++) 
    {
        for (int iCol = rect.left; iCol <= rect.right; iCol++)
        {
            float value = GetFloatValue (iLine, iCol);
            float delta = value - average;
            sum += delta * delta;
        }
    }
    float stdDev = (float)sqrt(sum / (n-1));
	if (pData)
	{
		average = pData->Rescale(average);
		stdDev = pData->RescaleWidth(stdDev);
	}
    
	CString sAvr;
	CString sStd;
	sAvr.LoadString(IDS_AVR);
	sStd.LoadString(IDS_STD);
    char zBuf[256];
    sprintf_s(zBuf, sizeof(zBuf), "%s:%s; %s:%s", (const char*)sAvr, 
		(const char*)CMyWindows::FormatByScale(average), (const char*)sStd, (const char*)CMyWindows::FormatByScale(stdDev));
    return CString (zBuf);
}
void CMyImage::Format(char *zBuf, int bufLen, unsigned int value)
{
    sprintf_s (zBuf, bufLen, "%u", value);
}
void CMyImage::Format(char *zBuf, int bufLen, unsigned short value)
{
    sprintf_s (zBuf, bufLen, "%u", value);
}
void CMyImage::Format(char *zBuf, int bufLen, int value)
{
    sprintf_s (zBuf, bufLen, "%d", value);
}
void CMyImage::Format(char *zBuf, int bufLen, char value)
{
    sprintf_s (zBuf, bufLen, "%d", (int)value);
}
void CMyImage::Format(char *zBuf, int bufLen, short value)
{
    sprintf_s (zBuf, bufLen, "%d", value);
}
void CMyImage::Format(char *zBuf, int bufLen, float value)
{
    sprintf_s (zBuf, bufLen, "%f", value);
}
void CMyImage::Format(char *zBuf, int bufLen, double value)
{
    sprintf_s (zBuf, bufLen, "%.12f", value);
}
void CMyImage::Format(char *zBuf, int bufLen, COLORREF value)
{
    sprintf_s (zBuf, bufLen, "0x%06x", value);
}
void CMyImage::Format(char *zBuf, int bufLen, S_RGB value)
{
    sprintf_s (zBuf, bufLen, "%02x %02x %02x", value.RGB[2], value.RGB[1], value.RGB[0]);
}
void CMyImage::SaveState(CXMLDump & xmlDump)
{
    CXMLDumpScope graph("MyImage",xmlDump);

    CDependant::SaveState(xmlDump);
    if (mDumpCount)
        return;

    xmlDump.Write ("n_lines", mnLines);
    xmlDump.Write ("n_cols", mnCols);

    if (mColor)
        xmlDump.SaveColor(mColor);
}
EMyImageDataType CMyImage::GetDataType(bool *)
{
    return DATA_TYPE_BOOL;
}
EMyImageDataType CMyImage::GetDataType(unsigned short *)
{
    return DATA_TYPE_USHORT;
}
EMyImageDataType CMyImage::GetDataType(short *)
{
    return DATA_TYPE_SHORT;
}
EMyImageDataType CMyImage::GetDataType(unsigned int *)
{
    return DATA_TYPE_UINT;
}
EMyImageDataType CMyImage::GetDataType(int *)
{
    return DATA_TYPE_INT;
}
EMyImageDataType CMyImage::GetDataType(char *)
{
    return DATA_TYPE_CHAR;
}
EMyImageDataType CMyImage::GetDataType(float *)
{
    return DATA_TYPE_FLOAT;
}
EMyImageDataType CMyImage::GetDataType(double *)
{
    return DATA_TYPE_DOUBLE;
}
EMyImageDataType CMyImage::GetDataType(S_RGB *)
{
	return DATA_TYPE_RGB;
}
EMyImageDataType CMyImage::GetDataType(COLORREF *)
{
	return DATA_TYPE_COLORREF;
}
double CMyImage::Average(void)
{
    if (mnPixels < 1)
        return 0.0;
    return Sum() / mnPixels;
}

void CMyImage::SetIndex(int index)
{
    mIndex = index;
    if (mpHeader)
        mpHeader->mIndex = index;
}

int CMyImage::ComputeNumberOfRequiredPixels(void)
{
    return mnLines * mnCols;
}
bool CMyImage::SetPattern(const char * zPattern)
{
    if (!mpHeader)
	{
		CString sErr("<CMyImage::SetPattern> before memory allocation\r\n");
		char zBuf[1024];
		sprintf_s(zBuf,sizeof(zBuf),"<%s> failed to set pattern to <%s>", (const char*)Name(), zPattern);
		sErr += zBuf;

		CMyWindows::MessBox(sErr,"SW Error");
        return false;
	}
    size_t len = strlen(zPattern);
    if (len + 1 > SSharedMemHeader::MAX_PATTERN_LENGTH)
        return false;
    strcpy_s (mpHeader->mzPattern, sizeof(mpHeader->mzPattern), zPattern);
    return true;
}
bool CMyImage::SetText(const char * zText)
{
    if (!mpHeader)
        return false;
    size_t len = strlen(zText);
    if (len + 1 <= SSharedMemHeader::MAX_TEXT_LENGTH)
	    strcpy_s (mpHeader->mzText, sizeof(mpHeader->mzText), zText);
	else
	{
		int bufLen = SSharedMemHeader::MAX_TEXT_LENGTH;
		strncpy_s(mpHeader->mzText, bufLen, zText,  bufLen- 1);
		mpHeader->mzText[bufLen- 1] = 0;
	}
    return true;
}
void CMyImage::GetDataFromMappingHeader (void)
{
    if (!mpHeader)
        return;
    mnLines = mpHeader->mnLines;
    mnCols = mpHeader->mnCols;
    mColor = mpHeader->mColor;
    mnPixels = ComputeNumberOfRequiredPixels();
}

void CMyImage::Zero(void)
{
    void *pStart = GetDataStart();
    unsigned long size = GetByteSize();
    memset (pStart, 0, size);
}
CString CMyImage::GetDumpNamePrefix(void)
{
    CFileName fName(msName);
    char zName[256];
    sprintf_s (zName, 256, "%s\\im_%03d_%s", (const char*)GetDumpDir(), ++umDumpCount, (const char*)fName.Private());
    return CString(zName);
}
bool CMyImage::Dump(const char *zPrefix, unsigned int index)
{
	CString sDir(GetDumpDir());
	if (!CMyWindows::IsDirectory(sDir))
		return false;

	if (zPrefix)
	{
		sDir += "\\";
		sDir += zPrefix;
		if (!CMyWindows::VerifyDirectory(sDir))
			return false;
	}

    char zName[1024];
    sprintf_s (zName, sizeof(zName), "%s\\%s_%03d", (const char*)sDir, zPrefix, index);
    return Dump(zName);
}
bool CMyImage::Dump()
{
    CString sPrefix = GetDumpNamePrefix();
    return Dump(sPrefix);
}
CString CMyImage::GetDumpNameDimensions(int nLines, int nCols)
{
    char zDimensions[256];
	if (nCols == nLines)
	    sprintf_s (zDimensions, 256, "_matrix%03d", nCols);
	else
	    sprintf_s (zDimensions, 256, "_width%03d_height%03d", nCols, nLines);
	return CString(zDimensions);
}
CString CMyImage::GetDumpName(const char *zPrefix, int nLines, int nCols)
{
	if (nLines < 1)
		nLines = mnLines;
	if (nCols < 1)
		nCols = mnCols;

	CString sDumpName(zPrefix);
	if (sDumpName.FindOneOf("\\/:") < 0)
	{
		sDumpName = GetDumpDir() + "\\" + zPrefix;
	}
	CMyWindows::RemoveValueString(sDumpName,"_width");
	CMyWindows::RemoveValueString(sDumpName,"_height");
	CMyWindows::RemoveValueString(sDumpName,"_matrix");
	CMyWindows::RemoveValueString(sDumpName,"_vzoom");

	if (sDumpName.Right(7) == ".TImage")
		sDumpName = sDumpName.Left(sDumpName.GetLength() - 7);
	sDumpName += GetDumpNameDimensions(nLines, nCols);
	if ((mMmPerPixelWidth > 0) && (mMmPerPixelHeight > 0) && (mMmPerPixelHeight != mMmPerPixelWidth))
	{
		char zBuf[128];
		float verticalZoomFactor = mMmPerPixelHeight / mMmPerPixelWidth;
		sprintf_s(zBuf,sizeof(zBuf),"_vzoom%.2f", verticalZoomFactor);
		sDumpName += zBuf;
	}
	sDumpName += ".";
	sDumpName += GetTypeString();
	sDumpName += ".TImage";
	return sDumpName;
}
void CMyImage::DebugPrint(FILE *pf)
{
	if (!pf)
		return;
	fprintf(pf,"<CMyImage::DebugPrint> %s\n", (const char*)msName);
	fprintf(pf,"mnLines  %d\n", mnLines);
	fprintf(pf,"mnCols   %d\n", mnCols);
	fprintf(pf,"mnPixels %d\n", mnPixels);
	fprintf(pf,"\n");
}
bool CMyImage::Dump(FILE *pf)
{
    void *pStart = GetDataStart();
    if (!pStart)
        return false;

    unsigned long size = GetByteSize();
    size_t nWritten = fwrite (pStart, 1, size, pf);
	return (nWritten == (size_t)size);
}
bool CMyImage::Dump(const char *zPrefix)
{
	umsLastSavedImageName = "";
	static bool ubInDump = false;
	if (ubInDump)
		return false;

	ubInDump = true;
	bool bOK = false;
	static int unErrors = 0;
	CString sName(GetDumpName(zPrefix));
    FILE * pf = NULL;
	if (umbWarnOnDumpFailure && unErrors == 0)
		pf = MyFOpenWithErrorBox (sName, "wb", "file to Dump Image");
	else
		pf = MyFOpen (sName, "wb");
    if (pf)
	{
		bOK = Dump(pf);
		if (bOK)
			umsLastSavedImageName = sName;
		fclose (pf);
	}
	else
		unErrors++;
	ubInDump = false;
    return bOK;
}
bool CMyImage::Read(FILE *pf)
{
    void *pStart = GetDataStart();
    if (!pStart)
        return false;
    unsigned long size = GetByteSize();
    size_t nRead = fread (pStart, 1, size, pf);
	return nRead == size;
}
bool CMyImage::ReadFromFile(const char *zfName)
{
	FILE *pf = MyFOpen(zfName, "rb");
	if (!pf)
		return false;

	bool bOK = Read(pf);
	fclose (pf);
	return bOK;
}
bool CMyImage::SetWindowName(const char * zName)
{
    if (!mpHeader)
        return false;
    strcpy_s (mpHeader->mzWindowName, sizeof(mpHeader->mzWindowName), zName);
    return true;
}
bool CMyImage::SetPositionName(const char * zName)
{
    if (!mpHeader)
        return false;
    strcpy_s (mpHeader->mzPositionName, sizeof(mpHeader->mzPositionName), zName);
    return true;
}
bool CMyImage::SetZoomName(const char * zName)
{
    if (!mpHeader)
        return false;
    strcpy_s (mpHeader->mzZoomName, sizeof(mpHeader->mzZoomName), zName);
    return true;
}
bool CMyImage::SetGraphicName(const char * zName)
{
    if (!mpHeader)
        return false;
    strcpy_s (mpHeader->mzGraphicName, sizeof(mpHeader->mzGraphicName), zName);
    return true;
}
bool CMyImage::SetDefaultWindowName(void)
{
	return SetWindowName(CMetaDataBase::umsDefaultWindowName);
}
bool CMyImage::SetCommand(const char * zCommand)
{
    if (!mpHeader)
        return false;
    size_t len = strlen(zCommand);
    if (len >= SSharedMemHeader::MAX_COMMAND_LENGTH)
        return false;

    mpHeader->mSync.miWriteStart++;
    strcpy_s (mpHeader->mzCommand, sizeof(mpHeader->mzCommand), zCommand);
    OnAllUpdated();
    return true;
}
bool CMyImage::SetDescription(const char * zDescription)
{
    if (!mpHeader)
        return false;
    size_t len = strlen(zDescription);
    if (len >= SSharedMemHeader::MAX_COMMAND_LENGTH)
        return false;

    mpHeader->mSync.miWriteStart++;
    strcpy_s (mpHeader->mzDescription, sizeof(mpHeader->mzDescription), zDescription);
    OnAllUpdated();
    return true;
}
void CMyImage::OnAllUpdated(void)
{
    mpHeader->mSync.miWriteEnd = mpHeader->mSync.miWriteStart;
}
bool CMyImage::IsCommand(const char * zCommand)
{
    if (!mpHeader)
        return false;
    return _stricmp (mpHeader->mzCommand, zCommand) == 0;
}
void CMyImage::Set1MmPerPixel(float mmPerPixel)
{
	SetMmPerPixel(mmPerPixel, mmPerPixel);
}
void CMyImage::SetMmPerPixel(float width, float height)
{
    mMmPerPixelWidth = width;
    mMmPerPixelHeight = height;
    if (mpHeader)
    {
        mpHeader->mMmPerPixelWidth = width;
        mpHeader->mMmPerPixelHeight = height;
    }
}

void CMyImage::Suspend(void)
{
    if (mpHeader)
		mpHeader->mbSuspended = true;
}
void CMyImage::Resume(void)
{
    if (mpHeader)
		mpHeader->mbSuspended = false;
}
void CMyImage::DisableColors(void)
{
    if (mpHeader)
		mpHeader->mbDisableColors = true;
}
float CMyImage::InitRebm(class CDataCoordinates & /*dataCoo*/, class CRebm &rebm)
{
	rebm.DeleteAllRuns();
	return 0.0f;
}
//void CMyImage::InitRebmByThreshold(class CDataCoordinates & /*dataCoo*/, class CRebm &rebm, float /*threshold*/)
//{
//	rebm.DeleteAllRuns();
//	return 0.0f;
//}
bool CMyImage::ExpandRebm(class CRebm & /*myRebm*/, CList<class CRun*,class CRun*> * /*srcRebm*/, float /*thresholdFloat*/)
{
	return false;
}
CString CMyImage::GetDumpDir(void)
{
	if (umsDumpDir.IsEmpty())
	{
		umsDumpDir = CMyWindows::GetLogDir();
		umsDumpDir += "\\Images"; // "Images" is not used as parameter to GetLogDir, 
			// To allow the user to work without this directory and prevent image dump!
	}
	return umsDumpDir;
}

bool CMyImage::SetName(const char * zName)
{
	if (!mpHeader)
		return false;
	strcpy_s(mpHeader->mzName, sizeof(mpHeader->mzName), zName);
	return true;
}
bool CMyImage::ComputeDirectedEdge(CMyImage *pSource, CMyImage *pAux)
{
	if (!pAux->ComputeEdge(pSource))
		return false;
	return MaxAverageDirected3(pAux);
}
bool CMyImage::CopyRasterFrom(const void *pData)
{
	void *pMyRaster = GetDataStart();
	unsigned long len = GetByteSize();
	if (pMyRaster != NULL && len > 0)
	{
		memcpy(pMyRaster, pData, len);
		return true;
	}
	return false;
}
bool CMyImage::CopyRasterTo(void *pDestData)
{
	void *pMyRaster = GetDataStart();
	unsigned long len = GetByteSize();
	if (pMyRaster != NULL && len > 0)
	{
		memcpy(pDestData, pMyRaster, len);
		return true;
	}
	return false;
}
void CMyImage::SetGraphicContour(void)
{
	if (mpHeader)
		mpHeader->mbDisplayAsGraphicContour = true;
}
void CMyImage::BeQuiet(void)
{
	umbWarnOnDumpFailure = false;
}
void CMyImage::SetDicomPointer(class CMyDicom * pDicom)
{
	mpDicom = pDicom;
}
class CMyDicom *CMyImage::GetDicomPointer(void)
{
	return mpDicom;
}
void CMyImage::GetNearestLine (S_RGB *, int , class CFloatCoordinates )
{
}
CString CMyImage::GetDataTypeString(EMyImageDataType type)
{
	switch (type)
	{
	case DATA_TYPE_UNDEF:
		return CString(_T("DATA_TYPE_UNDEF"));
	case DATA_TYPE_SHORT:
		return CString(_T("DATA_TYPE_SHORT"));
	case DATA_TYPE_USHORT:
		return CString(_T("DATA_TYPE_USHORT"));
	case DATA_TYPE_INT:
		return CString(_T("DATA_TYPE_INT"));
	case DATA_TYPE_UINT:
		return CString(_T("DATA_TYPE_UINT"));
	case DATA_TYPE_FLOAT:
		return CString(_T("DATA_TYPE_FLOAT"));
	case DATA_TYPE_RGB:
		return CString(_T("DATA_TYPE_RGB"));
	case DATA_TYPE_BOOL:
		return CString(_T("DATA_TYPE_BOOL"));
	case DATA_TYPE_CHAR:
		return CString(_T("DATA_TYPE_CHAR"));
	case DATA_TYPE_COLORREF:
		return CString(_T("DATA_TYPE_COLORREF"));
	case DATA_TYPE_DOUBLE:
		return CString(_T("DATA_TYPE_DOUBLE"));
	default:
		break;
 	}
	return CString(_T("Unknown_Data_Type"));
}

