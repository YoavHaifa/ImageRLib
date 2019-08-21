#pragma once
#include "Dependant.h"

class AFX_EXT_CLASS CImageRIFBase :
    public CDependant
{
public:
    CImageRIFBase(const char *zName);
    virtual ~CImageRIFBase(void);
    virtual void SetPosition(const char * zPosName, int iImage) = 0;
    virtual void SetRelativePosition(const char * zPosName, int iImage) = 0;
    virtual void SetDisplayCenter(const char * zDataName, class CFloatCoordinates &dataCenterCoo) = 0;
    virtual void SetAutoWindow(const char * zDataName, class CFloatCoordinates &dataCenterCoo) = 0;
    virtual void Refresh(void) = 0;
	virtual bool FileOpen(const char * /*zfName*/){return true;}
	virtual bool FileOpenAt(const char * /*zfName*/, int /*i*/){return true;}
	virtual bool FileReplaceAt(const char * /*zfName*/, int /*i*/){return true;}
	virtual void AddDiff(void){}
	virtual void DisablePaint(void){}
	virtual void EnablePaint(void){}
	virtual void DeleteAll(void){}

    virtual bool DisplayGraphic(class CGraphicElement *pGE) = 0;

};
