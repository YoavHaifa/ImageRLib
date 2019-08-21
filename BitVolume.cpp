#include "StdAfx.h"
#include "BitVolume.h"


CBitVolume::CBitVolume(const char *zName)
: CTSharedImage<unsigned int>(zName, false)
, mnBitsPerLine(0)
, mbReverseOrder(false)
, mpfLog(NULL)
{
	mpfLog = CMyWindows::FOpenLogFile(Name());
}

CBitVolume::~CBitVolume(void)
{
	if (mpfLog)
		fclose (mpfLog);
}

void CBitVolume::SetImageSize(int nLines, int nCols)
{
    mnLines = nLines + 2;
    mnCols = ComputeNWordsPerLine(nCols);
}
bool CBitVolume::SetVolumeSize(int nLines, int nCols, int first, int last, int step)
{
	if (mpfLog)
		fprintf (mpfLog, "<SetVolumeSize> nLines %d, nCols %d, first %d, last %d, step %d\n",
			nLines, nCols, first, last, step);
    if (!SetRange(first-1, last+1, step))
        return false;

    if (!CMyImage::SetSize(nLines + 2, ComputeNWordsPerLine(nCols)))
        return false;

    SetVolumeHeader(mpHeader);
    return true;
}
bool CBitVolume::SetBedPos(float first, float second)
{
    //if (second < first)
    //    mbReverseOrder = true;
    return CVolume::SetBedPos(first, second);
}
int CBitVolume::ComputeNWordsPerLine(int nCols)
{
    mnBitsPerLine = nCols + 2;
    int nWords = (mnBitsPerLine + 31) / 32;
    if (nWords & 1)
        nWords++;
    return nWords;
}

bool CBitVolume::Update(int iImage, bool * pDef)
{
    int iSaveImage = iImage;
    if (mbReverseOrder)
        iSaveImage = miLast - (iImage - miFirst);

    unsigned int *pImageStart = GetImageStart(iSaveImage);
    if (!pImageStart)
        return false;

	int nNotZero = 0;
    ZeroImage(iSaveImage);
    int nImagePixels = mnBitsPerLine - 2;

    for (int iLine = 1; iLine < mnLines - 1; iLine++)
    {
        unsigned int *pLine = pImageStart + iLine * mnCols;
        unsigned int bit = 2;
        for (int iPix = 0; iPix < nImagePixels; iPix++)
        {
            bool bValue = *pDef++;
            if (bValue)
			{
                *pLine |= bit;
				nNotZero++;
			}
            bit = bit << 1;
            if (!bit)
            {
                bit = 1;
                pLine++;
            }
        }
    }

	if (mpfLog)
		fprintf (mpfLog, "<CBitVolume::Update> iImage %d nNotZero %d\n", iImage, nNotZero);
    OnPageUpdate(iSaveImage);
    return true;
}

void CBitVolume::OnEndWrite(void)
{
	OnPageUpdate(0);
	OnPageUpdate(mnPages-1);
	if (!mpfLog)
		return;

	fprintf (mpfLog, "<OnEndWrite>\n");
	if (mpHeader)
		mpHeader->Print(mpfLog);
	fprintf (mpfLog, "\n");
	fflush (mpfLog);

    if (mpHeader && mpaEntryHeaders)
	{
		for (int iPage = 0; iPage < mnPages; iPage++)
		{
			fprintf (mpfLog, "Entry %3d (%3d): ", iPage, mpHeader->miFirst + iPage * mpHeader->mStep);
			mpaEntryHeaders[iPage].Print(mpfLog);
		}
	}
}
