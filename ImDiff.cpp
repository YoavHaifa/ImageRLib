#include "StdAfx.h"
#include "ImDiff.h"

CImDiff::CImDiff(const char *zfName1, const char *zfName2)
: miImage(-1)
, mx(0)
, my(0)
, mScore(0.0f)
, miRank(-1)
, msfImage1(zfName1)
, msfImage2(zfName2)
{
}
CImDiff::CImDiff (int iImage, FILE *pf)
: miImage(iImage)
{
	fscanf_s (pf, "%d", &miRank);
	fscanf_s (pf, "%f", &mScore);
	fscanf_s (pf, "%d", &mx);
	fscanf_s (pf, "%d", &my);

	char zBuf[2048];
	fscanf_s (pf, "%s", zBuf, (unsigned int)sizeof(zBuf));
	msfImage1 = zBuf;
	fscanf_s (pf, "%s", zBuf, (unsigned int)sizeof(zBuf));
	msfImage2 = zBuf;
}
CImDiff::~CImDiff(void)
{
}
void CImDiff::Print (FILE *pf)
{
    fprintf (pf, "%4d  [L %4d  P %4d]  %8.2f\n", miImage, my, mx, mScore);
}
void CImDiff::PrintExcel (FILE *pf)
{
	fprintf (pf, "%d\t", miImage);
	fprintf (pf, "%d\t", miRank);
	fprintf (pf, "%f\t", mScore);
	fprintf (pf, "%d\t", mx);
	fprintf (pf, "%d\t", my);
	fprintf (pf, "%s\t", (const char*)msfImage1);
	fprintf (pf, "%s", (const char*)msfImage2);
	fprintf (pf, "\n");
}
