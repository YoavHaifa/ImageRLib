#include "StdAfx.h"
#include "Segmentation.h"
#include "Segment.h"
#include "..\yUtils\FileName.h"

CSegmentation::CSegmentation(CMyImage *pImage)
: mpMap(NULL)
{
	mpMap = new CTImage<unsigned short>("SegMap", pImage->GetNLines(), pImage->GetNCols());
}

CSegmentation::~CSegmentation(void)
{
	if (mpMap)
	{
		delete mpMap;
		mpMap = NULL;
	}

	Clear();
}

void CSegmentation::Clear(void)
{
	if (mpMap)
		mpMap->Zero();

	while (!mSegments.IsEmpty())
	{
		delete mSegments.GetTail();
		mSegments.RemoveTail();
	}
}
template <typename T>
int CSegmentation::ComputeSegmentation(CTValuesImage<T> * mpImage, int nSegments)
{
	CSegment::StartNewSegmentation();
	Clear();

	while (mSegments.GetSize() < nSegments)
	{
		CPoint maxLocation;
		if (mSegments.IsEmpty())
		{
			if (!mpImage->FindPointWithMaxAmplitude(maxLocation))
				return 0;
		}
		else
		{
			if (!mpImage->FindFreePointWithMaxAmplitude(mpMap->GetData(), maxLocation))
				break;
		}

		CSegment *pSegment = new CSegment(this);
		pSegment->Compute(mpImage, maxLocation);
		mSegments.AddTail(pSegment);
	}

	return (int)mSegments.GetSize();
}
template int CSegmentation::ComputeSegmentation(CTValuesImage<int> * , int ); // Instanciation

int CSegmentation::GetNLines(void)
{
	if (mpMap)
		return mpMap->mnLines;
	return 0;
}
int CSegmentation::GetNCols(void)
{
	if (mpMap)
		return mpMap->mnCols;
	return 0;
}
unsigned short * CSegmentation::GetMapRaster(void)
{
	if (!mpMap)
		return NULL;

	return mpMap->GetData();
}
bool CSegmentation::Dump(const char * zDirName, const char * zImageName)
{
	CFileName name(zImageName);
	name.ChangePath(zDirName);

	FILE *pf = MyFOpen(name,"wb");
	if (!pf)
		return false;

	bool bDumped = mpMap->Dump(pf);
	fclose(pf);
	return bDumped;
}
CSegment * CSegmentation::GetMaxSumDiff(void)
{
	CSegment *pMaxSeg = NULL;
	POSITION pos = mSegments.GetHeadPosition();
	while (pos)
	{
		CSegment *pSeg = mSegments.GetNext(pos);
		if (!pMaxSeg)
			pMaxSeg = pSeg;
		else
		{
			if (pSeg->mSumDiff > pMaxSeg->mSumDiff)
				pMaxSeg = pSeg;
		}
	}
	return pMaxSeg;
}
