#pragma once
#include "atltypes.h"
#include <math.h>

class AFX_EXT_CLASS CCoordinates :
    public CPoint
{
public:
    CCoordinates(void);
    CCoordinates(CPoint point);
    CCoordinates(const CCoordinates &other);
    CCoordinates(int setX, int setY);
    ~CCoordinates(void);
};


class AFX_EXT_CLASS CFloatCoordinates 
{
public:
    CFloatCoordinates(void);
    CFloatCoordinates(const CFloatCoordinates &other);
    CFloatCoordinates(float setX, float setY);
    void SetPoint(float setX, float setY){fx = setX; fy = setY;}
    ~CFloatCoordinates(void);
    int X(void)
    {
        if (fx < 0.0f) 
            return (int)(fx - 0.5f);
        return (int)(fx + 0.5f);
    }
    int Y(void)
    {
        if (fy < 0.0f) 
            return (int)(fy - 0.5f);
        return (int)(fy + 0.5f);
    }

    operator CPoint(void){return CPoint(X(),Y());}
    bool operator == (CFloatCoordinates &other) {return fx == other.fx && fy == other.fy;}
    bool operator != (CFloatCoordinates &other) {return fx != other.fx || fy != other.fy;}
    CFloatCoordinates &operator -= (CFloatCoordinates &other) {fx -= other.fx; fy -= other.fy; return *this;}
    CFloatCoordinates &operator *= (float multiplier) {fx *= multiplier; fy *= multiplier; return *this;}
	float DistanceFrom(CFloatCoordinates &other)
	{
		float dx = fx - other.fx;
		float dy = fy - other.fy;
		return sqrtf((float)(dx * dx + dy * dy));
	}
    float fx;
    float fy;
};

class AFX_EXT_CLASS CDataCoordinates :
    public CFloatCoordinates
{
public:
    CDataCoordinates(class CMyImage &image, float setX, float setY);
    CDataCoordinates(float setX, float setY);
    CDataCoordinates(class CMyImage &image);
    CDataCoordinates(void);
    CDataCoordinates(const CDataCoordinates &other);
    ~CDataCoordinates(void);

    CDataCoordinates &operator = (const CDataCoordinates &other);
    CDataCoordinates &operator += (CPoint &other)
    {
        fx += other.x;
        fy += other.y;
        return *this;
    }
    void Set (float x, float y)
    {
        fx = x;
        fy = y;
    }
    bool Equals (float x, float y)
    {
        return ((fx == x) && (fy == y));
    }
    void SetOn(class CMyImage *pImage)
    {
        mpImage = pImage;
    }
    bool IsOnRaster(void){return mbOnRaster;}
    bool CheckOnRaster(void);
    bool IsLike(CDataCoordinates &other)
    {
        return (fx == other.fx && fy == other.fy);
    }
	void Average(CDataCoordinates &other)
	{
		fx = (fx + other.fx) / 2.0f;
		fy = (fy + other.fy) / 2.0f;
	}
    void SaveState(class CXMLDump & xmlDump);
    bool InitFromXml(class CXMLParseNode *pPointXml);

    bool mbOnRaster;
    class CMyImage *mpImage;
};
