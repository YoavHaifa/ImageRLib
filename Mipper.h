#pragma once
#include "namedobject.h"

class AFX_EXT_CLASS CMipper :
	public CNamedObject
{
public:
	CMipper(int nImageLines, int nImagePixels);
	virtual ~CMipper(void);
    void ProjectImage(unsigned short * pImage, unsigned short * pMipLine);
    void ProjectImageInRoi(unsigned short * pImage, unsigned short * pMipLine, class CDataRoiLineBounds *pBounds);
	unsigned short *mpDebugRaster;
private:
	int mnImageLines;
	int mnImagePixels;
};
