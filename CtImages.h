#pragma once
#include "..\yUtils\MyDicom.h"


class AFX_EXT_CLASS CCtImages
{
public:
	typedef struct SSlice4DLoc
	{
		int miPos;
		float mBedPos;
		float mTimeSec;
		struct SSlice4DLoc *mpPrevPos; // For Same Time
		struct SSlice4DLoc *mpNextPos; // For Same Time
		struct SSlice4DLoc *mpPrevTime; // For Same Pos
		struct SSlice4DLoc *mpNextTime; // For Same Pos

		SSlice4DLoc(int i, float bedPos, float timeSec)
			: miPos(i)
			, mBedPos(bedPos)
			, mTimeSec(timeSec)
			, mpPrevPos(NULL)
			, mpNextPos(NULL)
			, mpPrevTime(NULL)
			, mpNextTime(NULL)
		{
		}

		void SetNextInTime(SSlice4DLoc *pNext)
		{
			mpNextTime = pNext;
			pNext->mpPrevTime = this;
		}
		void SetNextInPos(SSlice4DLoc *pNext)
		{
			mpNextPos = pNext;
			pNext->mpPrevPos = this;
		}
	} SSlice4DLoc;

	CCtImages(void);
	~CCtImages(void);

	bool IsCoded();

protected:
	// Compression Status
    CMyDicom::ECompression meCompressed;

	// Dicom Tag with Data
    unsigned short mDicomDataGroup;
    unsigned short mDicomDataNum;

    float mFirstBedPos;
    float mSecondBedPos;
    float mLastBedPos;

    float mFirstBedPosFromDicom;
    float mSecondBedPosFromDicom;
    float mLastBedPosFromDicom;

	bool mbFirstLoaded;
	bool mbSecondLoaded;
	bool mbLastLoaded;

	void OnNewLoad(void);
	bool mbHalfBakedFromCirs;
	bool mbMmppFromCirs;
	float mBedInc;
	float mFOV;
	float mMmppWidth;
	float mMmppHeight;
	bool mbAnyLoaded;

    CList<SSlice4DLoc *, SSlice4DLoc *> mSlicesByTime;
    CList<SSlice4DLoc *, SSlice4DLoc *> mSlicesByPos;

	static bool umbWarnOnMissingPosition;

	void OnAnyLoaded(class CMyDicom * pDicom);
	void AddLocationByPos(SSlice4DLoc *pLoc);
	void AddLocationByTime(SSlice4DLoc *pLoc);
	void CheckBedPosition(class CMetaDataBase *pData, class CFileNamePattern &namePattern);
	virtual bool SetCurrent(int i) = 0;
	virtual bool SetCurrentPositionOnly(int i) = 0;

    bool CtDecodeDicom(class CMyDicom * pDicom, 
                               unsigned short *pDest, unsigned long destLength,
							   int nCols, int nLines,
							   const char *zfName, 
							   FILE *pfLog = NULL);

    bool CtDecode(const unsigned char *pSource, unsigned long sourceLength, 
                               unsigned short *pDest, unsigned long destLength,
							   int nCols, int nLines,
							   const char *zfName, 
							   class CMyDicom * pDicom = NULL,
							   FILE *pfLog = NULL);

public:
	bool GetMmPerPixel(float &odx, float &ody);
	static void DisableWarnings(void);
	void OnImageLoaded(class CMyDicom * pDicom, class CPosition *pPos);
	void OnFirstImageLoaded(class CMyDicom * pDicom);
	void OnSecondImageLoaded(class CMyDicom * pDicom);
	void OnLastImageLoaded(class CMyDicom * pDicom);

	bool GetBedPosition(class CMyDicom * pDicom, class CPosition *pPos, float &bedPos);
	CString GetBedPosText(class CMyDicom * pDicom, class CPosition *pPos);
	bool GetCirsMmPerPixel(class CMyDicom * pDicom, double &mmppWidth, double &mmppHeight);

	bool Is4D(class CMetaDataBase *pData);
	void Check4DLocation(class CMetaDataBase *pData);
	bool mbIs4D;
	void Print4D(void);
	bool CheckForPerfusion4D(class CMetaDataBase *pData);
	float mFirstAbsBedPos;
	float mLastAbsBedPos;
	float mFirstTime;
	float mLastTime;
	int mnImagesInShot;
	int mnShots;

	// Support for 4D data - 2D array of images
	bool Is2DArray(class CMetaDataBase *pData, class CFileNamePattern &namePattern);
	bool mb2DArrayOfImages;
	static bool umbSpecialCardiac2D;
    static bool umbAllow2DLeafing;
    static bool umbAskFor2DLeafing;
	bool SetNImagesInShot(CMetaDataBase *pData, class CFileNamePattern &namePattern);
	bool AskFor2DLeafing(CMetaDataBase *pData, int nShots);
	static void Allow2DLeafing(void);
	float GetTimeDeltaSeconds(void);

	void SetDicomForCtImages(class CMyDicom *pDicom);
	void CtImageDebugPrint(FILE *pf);
	bool mbFailedToGetBedPosition;
	static void ReadRegistry(class CMyRegistry &myReg);
};
