#pragma once

class AFX_EXT_CLASS CImDiff
{
public:
	CImDiff(const char *zfName1, const char *zfName2);
	CImDiff (int iImage, FILE *pf);
	~CImDiff(void);

    int miImage;
    int miRank;
    float mScore;
    int mx;
    int my;
	CString msfImage1;
	CString msfImage2;

    void Print (FILE *pf);
	void CImDiff::PrintExcel (FILE *pf);

};
