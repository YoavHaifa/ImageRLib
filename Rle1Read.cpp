#include "StdAfx.h"
#include ".\rle1read.h"
#include "..\yUtils\MyWindows.h"

bool CRle1Read::umbReportError = true;
int CRle1Read::umDebug = 0; // 0x11;
unsigned int CRle1Read::umnExtraRgbLengthCanBeIgnored = 256;

void CRle1Read::SetDebug(int debug)
{
	umDebug = debug;
}

CRle1Read::CRle1Read(const char *zName, FILE *pfLog)
: mpfLog(pfLog)
, msName(zName)
, mbRgb (false)
, mbMyLog(false)
, mbBufferOverflowBlocked(false)
, mnWritten(0)
{
	if ((umDebug & 0x10) != 0)
	{
		static int count = 0;
		CString sName(CMyWindows::GetApplicationName() + "_CRle1Read");
		if (zName)
		{
			CFileName fName(zName);
			sName += "_";
			sName += fName.PrivateWithoutType();
		}

		mpfLog = CMyWindows::FOpenLogFile(sName, ++count);
			mbMyLog = true;
	}
	if (mpfLog)
	{
		fprintf(mpfLog,"<CRle1Read::CRle1Read> %s\n\n", zName);
	}
}

CRle1Read::~CRle1Read(void)
{
	if (mpfLog)
	{
		fprintf(mpfLog,"\n<~CRle1Read> mnWritten %d\n", mnWritten);
		if (mbMyLog)
			fclose(mpfLog);
	}
}
void CRle1Read::SetQuite(void)
{
	umbReportError = false;
}

static const unsigned char RLE_SIG = 0xa5;
static const unsigned char WND_SIG = 0x5a;
static const byte MODE = 0x81;
static const byte ESC = 0x82;
static const byte REP = 0x83;

bool CRle1Read::Decode(const unsigned char *pSource, unsigned long sourceLength, 
                               unsigned short *pDest, unsigned long destLength)
{
    static int ucount = 0;
    ucount++;
	unsigned short *pDestSave = pDest;
	if (mpfLog)
	{
		fprintf(mpfLog,"<CRle1Read::Decode> %d, pSource %p, len %d, pDest %p\n", ucount, 
			pSource, sourceLength, pDest);
		fflush(mpfLog);
	}

    if (mpfLog)
	{
        fprintf (mpfLog, "<<<<<<<<<<=== <CRle1Read::Decode> %d pSource %p sourceLength %d\n\n",
            ucount, pSource, sourceLength);

		if (umDebug)
		{
			for (int iLine = 0; iLine < 4; iLine++)
			{
				int i = iLine * 8;
				fprintf (mpfLog, "%3d: ", i);
				for (int iCol = 0; iCol < 8; iCol++)
					fprintf (mpfLog, " %4d", pSource[i + iCol]);
				fprintf (mpfLog, "  -  ");
				for (int iCol = 0; iCol < 8; iCol++)
				{
					unsigned char val = pSource[i + iCol];
					fprintf (mpfLog, " %4x", val);
					if (val == RLE_SIG)
						fprintf (mpfLog, "RLE");
					else if (val == WND_SIG)
						fprintf (mpfLog, "WND");
				}
				fprintf (mpfLog, "\n");
			}
			fprintf (mpfLog, "\n");
		}
	}
	mnWritten = 0;


		/// <summary>
		/// Decode an RLE stream
		/// </summary>
		/// <param name="source">pointer to source data</param>
		/// <param name="sourceLength">length in bytes of source data</param>
		/// <param name="dest">pointer to destination buffer</param>
		/// <param name="destLength">length in bytes of destination buffer</param>
	if (sourceLength==destLength)	// special case
	{
		memcpy(pDest, pSource, sourceLength);
		PrintOnEnd(pDestSave,"Copy Same");
		return true;
	}
	//RLEStart()
    const unsigned char *pSourceEnd = pSource + sourceLength;
	if (mpfLog)
		fprintf(mpfLog,"pSourceEnd %p = %p pSource + 0x%x %d sourceLength\n",
				pSourceEnd, pSource, sourceLength, sourceLength);
	unsigned char last = 0;
	int count = 0;

    const unsigned char *pRleSrc = pSource;

	int j = (int)(destLength / 2);
	int current = 0x0;

	while (j-- != 0) 
	{
        if (pRleSrc > pSourceEnd)
        {
			static CString usLastReportedErrorInFile;
            CString sError ("<CRle1Read::Decode> Error (Pointer out of range) in file ");
            sError += msName;
            if (mpfLog)
            {
                fprintf (mpfLog, "pRleSrc %p > %p pSourceEnd\n", pRleSrc, pSourceEnd);
                fprintf (mpfLog, "ERROR: %s\n\n", (const char *)sError);
                fflush (mpfLog);
            }
			if (usLastReportedErrorInFile != msName)
			{
				if (umbReportError)
				{
					usLastReportedErrorInFile = msName;
					CMyWindows::MessBox(sError, "File Decompression Error");
				}
			}
			PrintOnEnd(pDestSave,"Input Unexpected End");
            return false;
        }

		// DRLERead
		if (count>0) 
		{
			count--;
		} 
		else 
		{
			last = *(pRleSrc++);
			if (last==RLE_SIG) 
			{
				count = (int)(*(pRleSrc++));
				last = *(pRleSrc++);
			}
		}

		// EndDRLERead
		if (last==WND_SIG) 
		{
			current = DRLERead(pRleSrc, count, last);
			current |= (int)(((unsigned int)DRLERead(pRleSrc, count, last)) << 8);
		} 
		else 
		{
			current += (signed char)last;
		}
		if (mnWritten >= destLength)
		{
			OnBufferOverflow("Decode");
			break;
		}
		*(pDest++) = (unsigned short)current;
		mnWritten++;
	}
    //if (mpfLog)
    //    fprintf (mpfLog, "===<<<<<<<<<< <CArchivesFile::DecodeRLE1> %d End, pSource %p\n\n", ucount, pSource);
	PrintOnEnd(pDestSave,"Filished OK");
    return true;
}

unsigned char CRle1Read::DRLERead(const unsigned char *&pRleSrc, int &count, unsigned char &last)
{
	if (count>0) 
	{
		count--;
		return last;
	}
	last = *(pRleSrc++);
	if (last==RLE_SIG) 
	{
		count = (int)(*(pRleSrc++));
		last = *(pRleSrc++);
	}
	return last;
}
void CRle1Read::PrintOnStart(const unsigned char *pSource, unsigned long sourceLength, const char *zText, bool bRgb)
{
	if (!mpfLog || !umDebug)
		return;
	PrintMemory(mpfLog, pSource, sourceLength, zText, bRgb, 16);
}
void CRle1Read::PrintMemory(FILE *pf, const unsigned char *pSource, unsigned long sourceLength, 
	const char *zText, bool bRgb, int nLines)
{
	const int N_IN_LINE = 8;

    fprintf (pf, "<<<<<<<<<< PrintMemory === <%s> pSource %p sourceLength %d - %s\n\n", zText,
        pSource, sourceLength, bRgb ? "RGB" : "RLE");

	for (int iLine = 0; iLine < nLines; iLine++)
	{
		int i = iLine * N_IN_LINE;
		fprintf (pf, "%3d - %8p: ", i, &pSource[i]);
		for (int iCol = 0; iCol < N_IN_LINE; iCol++)
			fprintf (pf, " %4d", pSource[i + iCol]);
		fprintf (pf, "  -  ");
		for (int iCol = 0; iCol < N_IN_LINE; iCol++)
		{
			unsigned char val = pSource[i + iCol];
			fprintf (pf, " %4x", val);
			if (bRgb)
			{
				if (val == MODE)
					fprintf (pf, "MODE");
				else if (val == ESC)
					fprintf (pf, "ESC");
				else if (val == REP)
					fprintf (pf, "REP");
			}
			else
			{
				if (val == RLE_SIG)
					fprintf (pf, "RLE");
				else if (val == WND_SIG)
					fprintf (pf, "WND");
			}
		}
		fprintf (pf, "\n");
	}
	fprintf (pf, "\n");
}
void CRle1Read::PrintOnEnd(unsigned short *pDestSave, const char *zText)
{
	if (!mpfLog || !umDebug)
		return;

	int nLines = 16;
	const int N_IN_LINE = 8;
	fprintf (mpfLog, "<PrintOnEnd> %s  -  nWritten %d\n", zText, mnWritten);
	for (int iLine = 0; iLine < nLines; iLine++)
	{
		int i = iLine * N_IN_LINE;
		fprintf (mpfLog, "%3d - %8p: ", i, &pDestSave[i]);
		for (int iCol = 0; iCol < N_IN_LINE; iCol++)
			fprintf (mpfLog, " %6d", pDestSave[i + iCol]);
		fprintf (mpfLog, "  -  ");
		if (mbRgb)
		{
			const unsigned char *pChar = (const unsigned char *)&pDestSave[i];
			for (int iCol = 0; iCol < N_IN_LINE*2; iCol++)
				fprintf (mpfLog, " %2x", pChar[iCol]);
		}
		else
		{
			for (int iCol = 0; iCol < N_IN_LINE; iCol++)
				fprintf (mpfLog, " %4x", pDestSave[i + iCol]);
		}
		fprintf (mpfLog, "\n");
	}
	fprintf (mpfLog, "\n");
}

bool CRle1Read::Decode_RGB(const unsigned char *pSource, unsigned long sourceLength, 
                               unsigned short *pDest, unsigned long destLength, 
							   bool planar, unsigned long plainSize)
{
    static int ucount = 0;
    ucount++;
	if (plainSize < 1)
		plainSize = destLength / 3;
	unsigned long plainSize3 = plainSize * 3;
	if (mpfLog)
	{
		fprintf(mpfLog,"\n");
		fprintf(mpfLog,"<CRle1Read::Decode_RGB> %d, pSource %p, len %d\n", ucount, pSource, sourceLength);
		fprintf(mpfLog,"pDest %p len %d\n", pDest, destLength);
		fprintf(mpfLog,"planar %s - plainSize %d *3 ==> %d\n", planar ? "Yes" : "No", plainSize, plainSize3);
		fprintf(mpfLog,"\n");
		if (destLength < plainSize3)
			fprintf(mpfLog,"Warning: destLength < plainSize3\n\n");
		fflush(mpfLog);
	}

	mnWritten = 0;

	mbRgb = true;
	unsigned short *pDestSave = pDest;

	PrintOnStart(pSource, sourceLength, "Decode_RGB", true);

	if (sourceLength==plainSize3)
	{
		if (sourceLength > destLength)
		{
			static int unErrors = 0;
			if (!unErrors++)
				CMyWindows::MessBox(msName,"Just copy, but output buffer too short");
			if (mpfLog)
				fprintf(mpfLog,"ERROR: sourceLength==plainSize3 --> should be Just Copy - but output buffer too small\n");
			return false;
		}
		memcpy(pDest, pSource, sourceLength);
		PrintOnEnd(pDestSave,"Copy Same");
		if (mpfLog)
			fprintf(mpfLog,"sourceLength==plainSize3 --> Just Copy!\n");
		return true;
	}

    const unsigned char *pSourceEnd = pSource + sourceLength;
	if (mpfLog)
		fprintf(mpfLog,"pSourceEnd %p = %p pSource + 0x%x %d sourceLength\n",
				pSourceEnd, pSource, sourceLength, sourceLength);
	bool bOK = true;
	byte* src = (byte*)pSource;
	byte* dst = (byte*)pDest;
	bool graymode = true;
	byte lastr = 0;
	byte lastg = 0;
	byte lastb = 0;
	int dx = 1;
	int dy = 3;
	if (planar)
	{
		dx = plainSize;
		dy = 1;
	}
	//int s = plainSize;
	// sourceLength may be misleading, because we might have added 1 alignment byte...
	//while (s>0)
	while (src < pSourceEnd && !mbBufferOverflowBlocked)
	{
		if (graymode)
		{
			if (((umDebug & 0x20) != 0) && mpfLog)
			{
				fprintf(mpfLog,"graymode, mnWritten %d\n", mnWritten);
				fflush(mpfLog);
			}
			while ((src < pSourceEnd) && !mbBufferOverflowBlocked)
			{
				byte c = *(src++);
				if (c==ESC)
				{
					if (mnWritten + 3 > destLength)
					{
						OnBufferOverflow("Decode_RGB", pSourceEnd, src);
						break;
					}
					lastr += *(src++);
					dst[0] = lastr;
					dst[dx] = lastr;
					dst[dx+dx] = lastr;
					dst += dy;
					mnWritten += 3;
					//s--;
				} 
				else if (c==REP)
				{
					c = *(src++);
					//s-=c;
					while (c-- > 0)
					{
						if (mnWritten + 3 > destLength)
						{
							OnBufferOverflow("Decode_RGB", pSourceEnd, src);
							break;
						}
						dst[0] = lastr;
						dst[dx] = lastr;
						dst[dx+dx] = lastr;
						mnWritten += 3;
						dst += dy;
					}
				} 
				else if (c==MODE)
				{
					graymode = false;
					lastr = 0;
					lastg = 0;
					lastb = 0;
					break;
				} 
				else 
				{
					if (mnWritten + 3 > destLength)
					{
						OnBufferOverflow("Decode_RGB", pSourceEnd, src);
						break;
					}
					lastr += c;
					dst[0] = lastr;
					dst[dx] = lastr;
					dst[dx+dx] = lastr;
					mnWritten += 3;
					dst += dy;
					//s--;
				}
			}
		} 
		else 
		{
			if (((umDebug & 0x20) != 0) && mpfLog)
			{
				fprintf(mpfLog,"NOT graymode, mnWritten %d\n", mnWritten);
				fflush(mpfLog);
			}
			while ((src < pSourceEnd) && !mbBufferOverflowBlocked)
			{
				byte c = *(src++);
				if (c==ESC)
				{
					if (mnWritten + 3 > destLength)
					{
						OnBufferOverflow("Decode_RGB", pSourceEnd, src);
						break;
					}
					lastr += *(src++);
					lastg += *(src++);
					lastb += *(src++);
					dst[0] = lastr;
					dst[dx] = lastg;
					dst[dx+dx] = lastb;
					mnWritten += 3;
					dst += dy;
					//s--;
				} 
				else if (c==REP)
				{
					c = *(src++);
					//s-=c;
					while (c-- > 0)
					{
						if (mnWritten + 3 > destLength)
						{
							OnBufferOverflow("Decode_RGB", pSourceEnd, src);
							break;
						}
						dst[0] = lastr;
						dst[dx] = lastg;
						dst[dx+dx] = lastb;
						mnWritten += 3;
						dst += dy;
					}
				} 
				else if (c==MODE)
				{
					graymode = true;
					lastr = 0;
					break;
				} 
				else 
				{
					if (mnWritten + 3 > destLength)
					{
						OnBufferOverflow("Decode_RGB", pSourceEnd, src);
						break;
					}
					lastr += c;
					lastg += *(src++);
					lastb += *(src++);
					dst[0] = lastr;
					dst[dx] = lastg;
					dst[dx+dx] = lastb;
					mnWritten += 3;
					dst += dy;
					//s--;
				}
			}
		}
	}
		
	PrintOnEnd(pDestSave,"Decoded");
	return bOK;
}
void CRle1Read::OnBufferOverflow(const char *zFunc, const unsigned char *pSourceEnd, const unsigned char *pSource)
{
	if (mbBufferOverflowBlocked)
		return;

	mbBufferOverflowBlocked = true;

	unsigned long rest = (unsigned long)(pSourceEnd - pSource);
	if (mbRgb && rest <= umnExtraRgbLengthCanBeIgnored)
	{
		if (mpfLog)
		{
			fprintf(mpfLog,"\n<OnBufferOverflow> Warning: extra %d input bytes ignored (< %d)\n\n", 
				rest, umnExtraRgbLengthCanBeIgnored);
			fflush(mpfLog);
		}
		return;
	}

	char zBuf[256];
	sprintf_s(zBuf,sizeof(zBuf),"<%s> Attept to write after end of buffer blocked, nWritten %d", zFunc, mnWritten);
	CMyWindows::MessBox(zBuf,"CRle1Read Decode Error");
	if (mpfLog)
	{
		fprintf(mpfLog,"<OnBufferOverflow> CRle1Read Decode Error:\n");
		fprintf(mpfLog,"%s\n", zBuf);
		if (pSourceEnd)
		{
			fprintf(mpfLog,"pSource %p, pSourceEnd %p, rest %d\n", pSource, pSourceEnd, rest);
		}

		fprintf(mpfLog,"\n");
		fflush(mpfLog);
	}
}
