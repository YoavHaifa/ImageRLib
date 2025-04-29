#pragma once
#include "TVolume.h"

class AFX_EXT_CLASS CCoo
{
public:
	CCoo(const char* zName)
		: msName(zName)
		, mX(0)
		, mY(0)
	{}
	CCoo(float x, float y)
		: mX(x)
		, mY(y)
	{}
	CCoo(CCoo& other)
		: mX(other.mX)
		, mY(other.mY)
	{}
	void Set(float x, float y)
	{
		mX = x;
		mY = y;
	}
	void Log(FILE* pf)
	{
		if (pf)
			fprintf(pf, " %s(%.3f,%.3f)", (const char*)msName, mX, mY);
	}
	void Logl(FILE* pf, const char* zText)
	{
		if (pf)
			fprintf(pf, "%s: %s(%.3f,%.3f)\n", zText, (const char*)msName, mX, mY);
	}
	CString msName;
	float mX;
	float mY;
};

class AFX_EXT_CLASS CProcImage
{
public:
	CProcImage(const char* zfName);
	~CProcImage();

	void ShortToFloat();
	void FloatToShort();
	void InterpolateEverySecondLine(bool bCreateFlags);
	bool InterpolateLines(int n, bool bCreateFlags);
	void Interpolate2D();
	void Interpolate2DInflated();

protected:
	bool mbShortInput;
	CTVolume<short>* mpInShortVolume;
	CTVolume<float>* mpInVolume;
	CTVolume<float>* mpMidVolume;
	CTVolume<float>* mpOutVolume;
	CTVolume<float>* mpOutVolume2;
	CTVolume<short>* mpOutShortVolume;

	bool SmoothPrologue();
	bool ReadInputVolume();

	bool WriteOutputVolume(CTVolume<short>* pVolume, const char* zfName);
	bool WriteOutputVolume(CTVolume<float>* pVolume, const char* zfName);
	bool WriteOutputVolume(const char* zfName);
	bool WriteOutputVolume();

	bool AllocateVolume(CTVolume<short>*& pVolume);
	bool AllocateVolume(CTVolume<float>*& pVolume);
	bool AllocateOutVolume(CTVolume<float>*& pVolume);
	bool AllocateVolume2(CTVolume<float>*& pVolume);
	bool AllocateOutputVolume();
	void ComputeOutName(const char* zDesc, int value);
	void SmoothEpilogue(const char* zDesc, int value = -1);

	// For reading one file at a time
	bool Open4Read();
	bool ReadImage();

	CString msfName;
	CString msfOutName;
	CString msfOutName2;
	FILE* mpfRead;
	__int64 mFileLen;
	int mnLines;
	int mnCols;
	int mnOutLines;
	int mnOutCols;
	int mnPixelsInImage;
	int mnImages;
	int mnPixelsInVolume;

	void* mpInputImage;
	int mInputImageSizeBytes;
	int mOutputImageSizeBytes;
public:
	void Transpose();
	void LinearTransformation(float a, float b);
	bool LinearTransformationShort(float a, float b);
	void Merge(CProcImage& other);
	void LowerResolution(int nLast = 2);
	void Subtract(CProcImage& other);
};

