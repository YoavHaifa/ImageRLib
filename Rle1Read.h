#pragma once

class AFX_EXT_CLASS CRle1Read
{
public:
    CRle1Read(const char *zName, FILE *pfLog);
    ~CRle1Read(void);
    bool Decode(const unsigned char *pSource, unsigned long sourceLength, 
                               unsigned short *pDest, unsigned long destLength);
    bool Decode_RGB(const unsigned char *pSource, unsigned long sourceLength, 
                               unsigned short *pDest, unsigned long destLength, 
							   bool planar = false, unsigned long plainSize = 0);
	static void SetQuite(void);
	static void PrintMemory(FILE *pf, const unsigned char *pSource, unsigned long sourceLength, 
		const char *zText, bool bRgb, int nLines = 8);

private:
    unsigned char DRLERead(const unsigned char *&pRleSrc, int &count, unsigned char &last);
	static bool umbReportError;
	unsigned long mnWritten;
	bool mbRgb;
	bool mbMyLog;
	bool mbBufferOverflowBlocked;
	void PrintOnStart(const unsigned char *pSource, unsigned long sourceLength, const char *zText, bool bRgb);
	void PrintOnEnd(unsigned short *pDestSave, const char *zText);
	void OnBufferOverflow(const char *zFunc, const unsigned char *pSourceEnd = NULL, const unsigned char *pSource = NULL);

public:
    FILE *mpfLog;
    CString msName;
	static int umDebug;
	static void SetDebug(int debug);
	static unsigned int umnExtraRgbLengthCanBeIgnored;
};
