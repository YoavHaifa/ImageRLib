#pragma once
#include "NamedObject.h"

class AFX_EXT_CLASS CMultiPosition :
	public CNamedObject
{
public:
	CMultiPosition(class CMetaDataBase *pData);
	virtual ~CMultiPosition(void);

	int GetNDataUnits(void);
	void SaveState(class CXMLDump& xmlDump);
	void RestoreState(class CXMLParseNode * pMultiPos);
	int GetRelativePosition(void);
	void Add(class CPosition * pPosition, int iAt = -1);
	bool SetAt(int i, CPosition * pPosition);
	class CPosition *GetPosition(void);
	class CPosition *GetPosition(int i);
	bool HasPosition(void);
	int StartLoopI(void);
	int StartReverseLoopI(void);
	int LoopNext(int maxLevels = -1);
	int LoopPrev(void);
	bool Scroll(int iDim, bool bForward, bool *pbPropagate = NULL);
	void PropagateLeaf(CMultiPosition &other, int iDim);
	void PropagateMultiPos(CMultiPosition &other);
	void AdjustPosition(CMultiPosition &other);
	void SetLike(CMultiPosition &other);
	void AddFirst(class CPosition *pPosition);
	bool SetRelativePosition(int iRelative);
	bool SetCurrentPosition(int iCurrent, int iPos);
	int ComputeRelativePosition(int iPos0, int iPos1, int iPos2, int iPos3);
	void SaveCurrentPosition(void);
	void RestoreSavedPosition(void);
	int GetNDimensions(void);
	void SetSyncPosition();
	bool Verify(const char* zAt);

	CString msType;

private:
	void Clear(void);
	class CMetaDataBase *mpData;
    CList<class CPosition*,class CPosition*> mPositionsList;
    class CPosition *mpCurrentPosition;
	int miLoop;
	void FixDimensions(void);
};
