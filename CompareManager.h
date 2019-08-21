#pragma once
#include "afxtempl.h"
#include "MetaDataBase.h"
#include "CompareManagerBase.h"
#include "Timage.h"

class AFX_EXT_CLASS CCompareManager : public CCompareManagerBase
{
public:
    CCompareManager(class CMetaDataBase &first, class CMetaDataBase &second, 
                    class CImageRIFBase *pViewerIFBase = NULL, const char *zDataName = NULL,
                    class CPosition *pPosition = NULL,
					class CImageDiffScorerBase *pScorer = NULL,
					bool mbDelayedStart = true);
    virtual ~CCompareManager(void);

	static bool umbOnlyDiffScorer;
	static CCompareManager *umpCompareManager;

private:
    class CMetaDataBase &mFirst;
    class CMetaDataBase &mSecond;

    CMyImage * mpFirstImage;
    CMyImage * mpSecondImage;
    CMyImage * mpAbsDiffImage;
	CTValuesImage<int> * mpDiffImage;
    CMyImage * mpRange;
    CMyImage * mpSmoothRange;
    CMyImage * mpAuxImage1;
    CMyImage * mpAuxImage2;
    CMyImage * mpFirstEdgeImage;
    CMyImage * mpSecondEdgeImage;

    static int umnInstances;
    static class CCompareDlg *umpCompareDlg;
	static DWORD WINAPI StaticStartDlg (LPVOID p);

	static bool umbSaveCompareData;
	static bool umbCompareDicomFields;

public:
    static DWORD WINAPI StaticStartCompareSets(LPVOID p);
    CMyImage * GetAbsDiff(void){return mpAbsDiffImage;}
    CMyImage * GetRange(void){return mpSmoothRange;}
    CMyImage * GetAuxImage1(void){return mpAuxImage1;}
    CMyImage * GetAuxImage2(void){return mpAuxImage2;}
	CMyImage * GetFirstEdge(void){return mpFirstEdgeImage;}
	CMyImage * GetSecondEdge(void){return mpSecondEdgeImage;}

    static int GetNInstance(void){return umnInstances;}
	static bool ShouldSaveCompareData(void);
	static void SetCompareDicomFields(bool flag, const char *zfName);

    void CompareSets(void);
    int mnImagePairs;
    CPosition *mpPosition;
    bool ComparePair(int iImage);
    bool ComparePairDicomFields(int iImage);
    void Print(void);
	void FeedXlsFile(FILE *pf,CString FileNameAndPath);
	bool CreatXlsForCompare(void);
	bool SaveScorersToExcel(void);
	static bool SaveScorersSumToExcel(void);
	static bool SaveScorersSumToExcelFile(const char *zfName, bool bCase);
	bool WriteScorersHeaderToExcelFile(const char *zfName, bool bCases);
	CString msFirstImage;
	CString msSecondImage;
	void StartScorers(void);
	void EndScorers(void);
	void AddScorer(CImageDiffScorerBase * pScorer);

	static CString umsCompareDataDir;
	static CString umsCompareRootDir;
	static bool umbStartNewSummary;
	FILE *mpfLog;
	class CSmoother *mpSmoother;
	class CSegmentation *mpSegmentation;
	void PerformSegmentation(void);
	FILE *mpfClientLog;
	void SetClientLog(FILE * pfLog);
	int GetNDiffs(int *opnImagePairs = NULL);
	int mnPairsDiffer;
	int mnPairsCompared;

	class CXMLParse *mpConfig;
	class CXMLParseNode *mpConfigRoot;
	class CXMLParseNode *mpConfigCur;
	bool ReadConfig(void);
	class CRadiusImage *mpRadiusImage;

	class CCompareResults *mpResults;
	void SetCompareResults (class CCompareResults *pResults){mpResults = pResults;}
};
