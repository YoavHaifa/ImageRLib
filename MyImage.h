#pragma once

#include "Dependant.h"
#include "DataCoordinates.h"

typedef struct AFX_EXT_CLASS S_RGB
{
    unsigned char RGB[3];

	S_RGB(void)
	{
		RGB[0] = 0;
		RGB[1] = 0;
		RGB[2] = 0;
	}
	S_RGB(long value);
    operator int ();
    S_RGB & operator = (int n);
} S_RGB;

typedef enum EMyImageDataType {
  DATA_TYPE_UNDEF,
  DATA_TYPE_SHORT,
  DATA_TYPE_USHORT,
  DATA_TYPE_INT,
  DATA_TYPE_UINT,
  DATA_TYPE_FLOAT,
  DATA_TYPE_RGB,
  DATA_TYPE_BOOL,
  DATA_TYPE_CHAR,
  DATA_TYPE_COLORREF,
  DATA_TYPE_DOUBLE,
  DATA_TYPE_LEN      /* Last - length of enum type */
} EMyImageDataType;

typedef enum
{
	ZOOM_UNDEF,
	ZOOM_DUP,
	ZOOM_BILINEAR,
	ZOOM_BICUBIC
}EZoomMode;

const int MAX_MI_DATA_TYPE = DATA_TYPE_LEN;

class AFX_EXT_CLASS CMyImage
    : public CDependant
{
public:
    CMyImage(const char *zName);
    virtual ~CMyImage(void);

    bool SetSize(int nLines, int nCols);
    bool SetSizeLike(CMyImage &other);
    bool IsOfShape(int nLines, int nCols){return ((mnLines == nLines) && (mnCols == nCols));}
    bool IsEmpty(void){return mnAllocated < 1;}

    int GetNLines(void) const {return mnLines;}
    int GetNCols(void) const {return mnCols;}
    int GetNPixelsInImage(void) {return mnLines*mnCols;}
    int GetNPixels(void) {return mnPixels;}
    float MmPerPixelWidth (void) {return mMmPerPixelWidth;}
    float MmPerPixelHeight (void) {return mMmPerPixelHeight;}
    CFloatCoordinates GetCenter();
	static int umCursorEnvironmentHalfSize4Stat;
    CString GetStatisticsStringPerCoo(CDataCoordinates coo, class CMetaDataBase *pData);
    bool GetStatisticsPerCoo(CDataCoordinates coo, int size, float &avg, float &min, float &max, float &sdev);
    CRect GetRectAround(CPoint coo, int n);
    CRect GetCenterRect(float ratio, const CRect &validRect);
    static CRect GetCenterOfRect(float ratio, const CRect &ofRect);

    virtual unsigned long GetByteSize(void) = 0;
    virtual unsigned long GetRealByteSize(void) = 0;
    virtual unsigned long GetLineByteSize(void) = 0;
    virtual unsigned long GetColByteSize(void) = 0;
    virtual void * GetDataStart(void) = 0;
    virtual void * GetLineDataStart(int iLine) = 0;
	bool CopyRasterFrom(const void *pData);
	bool CopyRasterTo(void *pDestData);
    virtual void FillWeighedLine (float *pWLine, int dataLineLen,
        class CFloatCoordinates wantedStart) = 0;
    virtual void Get4LineSegments (float *pLineSegments, int dataLineLen,
        class CCoordinates wantedStart) = 0; // For BiCubic Interpolation
    virtual void GetLineSegment (float *pLineSegments, int dataLineLen,
        class CCoordinates &wantedStart) = 0; // For BiCubic Interpolation
    virtual void GetNearestLine (float *pWLine, int dataLineLen, class CFloatCoordinates wantedStart) = 0;
	virtual void GetNearestLine (S_RGB *pWLine, int dataLineLen, class CFloatCoordinates wantedStart);
    virtual float GetFloatValue(int iLine, int iCol) = 0;
    virtual double GetAverage(void) = 0;
    virtual double GetAverageAbs(void) = 0;
	virtual bool AddToFloatVector(float * /*pVector*/){return false;}
	virtual bool DivideFloatVector(float * /*pVector*/, int /*n*/){return false;}
    virtual CString GetValueString(CDataCoordinates coo) = 0;
    virtual CString GetTypeString(void) = 0;
    virtual double Sum (void) = 0;
    virtual bool FindMaxDiff(class CImDiff*){return false;}
    virtual bool ComputeAbsDiff(CMyImage*, CMyImage*){return false;}
    virtual bool ComputeHighDiff(CMyImage*, CMyImage*){return false;}
    virtual bool ComputeRange(CMyImage*){return false;}
    //virtual bool ComputeRange55(CMyImage*){return false;}
    virtual bool ComputeMinMaxRange66(CMyImage*){return false;}
    virtual bool ComputeEdge(CMyImage*){return false;}
	virtual bool MaxAverageDirected3(CMyImage*){return false;}
    bool ComputeDirectedEdge(CMyImage *pSource, CMyImage *pAux);
    virtual bool Multiply(float){return false;}
    virtual bool Multiply(CMyImage*, float){return false;}
    virtual bool Divide(CMyImage*){return false;}
	virtual int GetYOfValueAtX(int, int, class CDataRoiLineBounds *){return mnLines / 2;}
	virtual int GetYOfValueAtX(int, int){return mnLines / 2;}
	virtual int GetYOfMaxAtX(int){return mnLines / 2;}
	virtual float InitRebm(class CDataCoordinates & dataCoo, class CRebm &rebm);
	virtual bool ExpandRebm(class CRebm &myRebm, CList<class CRun*,class CRun*> *pRuns, float thresholdFloat);
	virtual void FindEdgeNear(class CDataCoordinates & /*coo*/, FILE *){}
    virtual void Clip(int /*minValue*/, int /*maxValue*/) {}
    virtual void Clip(float /*minValue*/, float /*maxValue*/) {}
    virtual void MaskRadius(float * /*pRadiusRaster*/, float /*radius*/){}
	virtual bool IsShared(void){return false;}

    void Format(char *zBuf, int bufLen, unsigned int value);
    void Format(char *zBuf, int bufLen, unsigned short value);
    void Format(char *zBuf, int bufLen, int value);
    void Format(char *zBuf, int bufLen, short value);
    void Format(char *zBuf, int bufLen, float value);
    void Format(char *zBuf, int bufLen, double value);
    void Format(char *zBuf, int bufLen, char value);
    void Format(char *zBuf, int bufLen, COLORREF value);
	void Format(char *zBuf, int bufLen, S_RGB value);
    
    void SaveState(class CXMLDump & xmlDump);
    EMyImageDataType GetDataType(bool *p);
    EMyImageDataType GetDataType(unsigned short *p);
    EMyImageDataType GetDataType(short *p);
    EMyImageDataType GetDataType(unsigned int *p);
    EMyImageDataType GetDataType(int *p);
    EMyImageDataType GetDataType(float *p);
    EMyImageDataType GetDataType(double *p);
    EMyImageDataType GetDataType(char *p);
    EMyImageDataType GetDataType(S_RGB *p);
    EMyImageDataType GetDataType(COLORREF *p);

    int mnLines;
    int mnCols;
    int mnPixels;
	int mnRealPixels; // In case not all pixels contain data
    float mMmPerPixelWidth;
    float mMmPerPixelHeight;
    bool mbUpdateFailed;
	static bool umbWarnOnDumpFailure;

    typedef struct AFX_EXT_CLASS SSharedEntryHeader
    {
        unsigned int miWriteStart;
        unsigned int miWriteEnd;
        unsigned int miReadStart;
        unsigned int miReadEnd;
		float mSum;

		void Print(FILE *pf)
		{
			if (miWriteStart == miWriteEnd)
				fprintf (pf, " SYNC %3d", miWriteEnd);
			else
				fprintf (pf, " Write start %3d end %3d", miWriteStart, miWriteEnd);
			if (miReadStart || miReadEnd)
				fprintf (pf, "  Read start %d end %d", miReadStart, miReadEnd);
			if (mSum != 0)
				fprintf (pf, " (sum %f)", mSum);
			fprintf (pf, "\n");
		}
		void SaveState(class CXMLDump & xmlDump, const char *zText = NULL);
		bool operator != (SSharedEntryHeader &other)
		{
			if (miWriteStart != other.miWriteStart)
				return true;
			if (miWriteEnd != other.miWriteEnd)
				return true;
			if (miReadStart != other.miReadStart)
				return true;
			if (miReadEnd != other.miReadEnd)
				return true;
			return false;
		}

    }SSharedEntryHeader;

    typedef struct AFX_EXT_CLASS SSharedMemHeader
    {
        unsigned int mMagic;
        unsigned int mDataOffset;
        unsigned int mSpecialHeaderOffset;
        unsigned int mByteLength;
        EMyImageDataType mDataType;
        unsigned int mPixelByteLen;
        unsigned int mnLines;
        unsigned int mnCols;
        unsigned int mnPages; // For Volume Only
        unsigned int mIndex;
        unsigned int mbVolume; // Set Volume Mode
        unsigned int miFirst; // For Volume Only
        unsigned int miLast; // For Volume Only
        COLORREF mColor;
        float mFirstBedPos;
        float mSecondBedPos;
        float mMmPerPixelWidth;
        float mMmPerPixelHeight;

		bool mbSuspended;
		bool mbDisableColors;

        SSharedEntryHeader mSync;

        static const int MAX_PATTERN_LENGTH = 256;
        char mzPattern[MAX_PATTERN_LENGTH];
        static const int MAX_COMMAND_LENGTH = 64;
        char mzCommand[MAX_COMMAND_LENGTH];
        char mzName[MAX_PATTERN_LENGTH];
        static const int MAX_WINDOW_NAME_LENGTH = 32;
        char mzWindowName[MAX_WINDOW_NAME_LENGTH];
        char mzPositionName[MAX_WINDOW_NAME_LENGTH];

		unsigned int mStep;
		unsigned int mVersion;
		bool mbMip;
        char mzGraphicName[MAX_WINDOW_NAME_LENGTH];
		int mnImagesInRow; // For 2D images' volume
		bool mbCtImage;
		int miContextMenu;
		int mId;
		bool mbDisplayAsGraphicContour;
        char mzDescription[MAX_COMMAND_LENGTH];
        static const int MAX_TEXT_LENGTH = 512;
        char mzText[MAX_TEXT_LENGTH];
        char mzZoomName[MAX_WINDOW_NAME_LENGTH];
		int mContourThreshold;
		int mDebug;

		static const int umVersion = 19; // 13 - Add 2D array of images
										// 14 - Add context menu index and mId
										// 15 - Add shared memory display as graphic contour
										// 16 - Use pattern or text in same field
										// 17 - Add new text buvver
										// 18 - Add threshold (for graphic display of contour)
										// 19 - Add Debug

        void SetNew(void)
        {
            mSync.miWriteStart++;
            mSync.miWriteEnd = mSync.miWriteStart;
        }
		CString GetPattern(void)
		{
			return CString(mzPattern);
		}
		CString GetText(void)
		{
			return CString(mzText);
		}
		void SetDebug(int debugValue)
		{
			mDebug = debugValue;
		}
		void Print(FILE *pf);
		void SaveState(class CXMLDump & xmlDump);
		void PrintNamedZBuf(FILE *pf, const char *zBuf, const char *zName);
		void SaveStateOfBuf(class CXMLDump & xmlDump, const char *zBuf, const char *zName);

    } SSharedMemHeader;
    SSharedMemHeader *mpHeader;

    void GetDataFromMappingHeader (void);
	static CString GetDumpDir(void);

protected:

	static int umDebug;
	static FILE *umpfLog;
    static int umDumpCount;

    int mnAllocated;
    COLORREF mColor;
	class CMyDicom *mpDicom;

    static const unsigned int SHARED_MEM_DATA_OFFSET = 1024;
    static CString umsDumpDir;

    virtual bool Allocate(int nPixels) = 0;
    virtual void Release(void) = 0;

public:
    void Set1MmPerPixel(float mmPerPixel);
    void SetMmPerPixel(float width, float height);

    COLORREF GetColor(void) {return mColor;}
    void SetColor(COLORREF color);
    void SetContourThreshold(int threshold);
    double Average(void);
    int mIndex;
    void SetIndex(int index);
    virtual int ComputeNumberOfRequiredPixels(void);
    bool SetPattern(const char * zPattern);
    bool SetText(const char * zText);
    bool mbDataAllocatedByMe;
	bool mbDisplayed;
    virtual void Zero(void);
    bool Read(FILE *pf);
    bool ReadFromFile(const char *zfName);

    bool Dump();
    bool Dump(const char *zPrefix, unsigned int index);
    bool Dump(const char *zPrefix);
    bool Dump(FILE *pf);
    void DebugPrint(FILE *pf);

    bool SetCommand(const char * zCommand);
    bool SetDescription(const char * zDescription);
	bool SetPositionName(const char * zName);
	bool SetZoomName(const char * zName);
	bool SetGraphicName(const char * zName);
    bool SetWindowName(const char * zName);
    bool SetDefaultWindowName(void);
    virtual void OnAllUpdated(void);

    bool IsCommand(const char * zCommand);

    static unsigned int maDataSizes[MAX_MI_DATA_TYPE];

protected:
    CString GetDumpNamePrefix(void);
public:
	void Suspend(void);
	void Resume(void);
	void DisableColors(void);
	CString GetDumpName(const char *zPrefix, int nLines = 0, int nCols = 0);
	static CString GetDumpNameDimensions(int nLines, int nCols);
	void StartWriteSync(void)
	{
		if (mpHeader)
			mpHeader->mSync.miWriteStart++;
	}
	void EndWriteSync(void)
	{
		if (mpHeader)
		{
			mpHeader->mbSuspended = false;
			mpHeader->mSync.miWriteEnd = mpHeader->mSync.miWriteStart;
		}
	}
	bool SetName(const char * zName);
	void SetGraphicContour(void);
	static void BeQuiet(void);

	void SetDicomPointer(class CMyDicom * pDicom);
	class CMyDicom *GetDicomPointer(void);

	static CString GetDataTypeString(EMyImageDataType type);
	static CString umsLastSavedImageName;

    void SetCtImage(bool flag)
    {
        if (mpHeader)
            mpHeader->mbCtImage = flag;
    }
};
