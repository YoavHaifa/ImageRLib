#pragma once
#include "TImage.h"

class AFX_EXT_CLASS CLinesTable
{
public:
    typedef struct SLine
    {
        bool mbValid;
        short miFirstPixel;
        short miLastPixel;
    }SLine;

    CLinesTable(class CXMLParseNode *pLines = NULL);
    virtual ~CLinesTable(void);

    void SetNLines(int nLines);
	void AdjustToGE(int nLines, class CGraphicElement *pGE);

    template <typename T>
        T * GetCurLineSeg (CTImage<T> &image)
    {
        return image.GetLine(miCurrentLine) + mpLines[miCurrentLine].miFirstPixel;
    }

    template <typename T>
        void Init (CTImage<T> &image)
    {
        SetNLines(image.GetNLines());
        int nPixels = image.GetNCols();
        miFirstLine = mnLines;
        miLastLine = -1;

        for (int iLine = 0; iLine < mnLines; iLine++)
        {
            T *pLine = image.GetLine(iLine);

            // Find first pixel
            for (short iPix = 0; iPix < nPixels; iPix++)
            {
                if (pLine[iPix])
                {
                    mpLines[iLine].mbValid = true;
                    mpLines[iLine].miFirstPixel = iPix;
                    break;
                }
            }

            // Find Last pixel
            if (mpLines[iLine].mbValid)
            {
                for (short iPix = (short)nPixels-1; iPix >= 0; iPix--)
                {
                    if (pLine[iPix])
                    {
                        mpLines[iLine].miLastPixel = iPix;
                        break;
                    }
                }
                if (iLine < miFirstLine)
                    miFirstLine = iLine;
                miLastLine = iLine;
            }
        }
    }


private:
    int mnLines;
    int miFirstLine;
    int miLastLine;
    SLine *mpLines;
    int mnAllocated;
    int miCurrentLine;
	void Clean(void);

public:
    bool StartLoop(void);
    bool GetNextValidLine(int &onPixels, int *opiFirstPixel = NULL, int *poiLine = NULL);
	bool GetXRange (int &oMinX, int &oMaxX);
	bool GetYRange (int &oMinY, int &oMaxY);
	void Print(const char *zDesc = NULL, FILE *pf = NULL);
};
