#pragma once
#include "afxtempl.h"
#include "Timage.h"

class AFX_EXT_CLASS CSegmentation
{
public:
	CSegmentation(CMyImage *pImage);
	~CSegmentation(void);

	template <typename T>
	int ComputeSegmentation(CTValuesImage<T> * pImage, int nSegments);

private:
	CList<class CSegment*,class CSegment*> mSegments;
	CTImage<unsigned short> *mpMap;

public:
	void Clear(void);
	int GetNLines(void);
	int GetNCols(void);
	unsigned short * GetMapRaster(void);
	bool Dump(const char * zDirName, const char * zImageName);
	CSegment * GetMaxSumDiff(void);
};
