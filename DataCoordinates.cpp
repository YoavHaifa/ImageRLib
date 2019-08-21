#include "StdAfx.h"
#include "DataCoordinates.h"
#include "MyImage.h"
#include "..\yUtils\XMLDump.h"
#include "..\yUtils\XMLParse.h"

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
CCoordinates::CCoordinates(void)
: CPoint (0,0)
{
}
CCoordinates::CCoordinates(CPoint point)
: CPoint (point)
{
}

CCoordinates::CCoordinates(const CCoordinates &other)
: CPoint (other)
{
}
CCoordinates::CCoordinates(int setX, int setY)
: CPoint (setX,setY)
{
}
CCoordinates::~CCoordinates(void)
{
}
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
CFloatCoordinates::CFloatCoordinates(void)
: fx (0.0f)
, fy (0.0f)
{
}
CFloatCoordinates::CFloatCoordinates(const CFloatCoordinates &other)
: fx (other.fx)
, fy (other.fy)
{
}

CFloatCoordinates::CFloatCoordinates(float setX, float setY)
: fx (setX)
, fy (setY)
{
}
CFloatCoordinates::~CFloatCoordinates(void)
{
}



//------------------------------------------------------------------------------
//------------------------------------------------------------------------------

CDataCoordinates::CDataCoordinates(class CMyImage &image, float setX, float setY)
: CFloatCoordinates (setX,setY)
, mpImage (&image)
{
    CheckOnRaster();
}
CDataCoordinates::CDataCoordinates(float setX, float setY)
: CFloatCoordinates (setX,setY)
, mpImage (NULL)
{
    CheckOnRaster();
}
CDataCoordinates::CDataCoordinates(CMyImage &image)
:mpImage (&image)
{
    fx = 0;
    fy = 0;
    CheckOnRaster();
}
CDataCoordinates::CDataCoordinates(void)
: mpImage (NULL)
, mbOnRaster (false)
{
}
CDataCoordinates::CDataCoordinates(const CDataCoordinates &other)
: CFloatCoordinates(other)
, mpImage (other.mpImage)
, mbOnRaster (other.mbOnRaster)
{
}
CDataCoordinates::~CDataCoordinates(void)
{
};
bool CDataCoordinates::CheckOnRaster(void)
{
    if (!mpImage)
        mbOnRaster = false;
    else
    {
        if (fx < 0.0f || fy < 0.0f)
            mbOnRaster = false;
        else if (fx > mpImage->GetNCols() - 1)
            mbOnRaster = false;
        else if (fy > mpImage->GetNLines() - 1)
            mbOnRaster = false;
        else
            mbOnRaster = true;
    }
    return mbOnRaster;
}
CDataCoordinates &CDataCoordinates::operator = (const CDataCoordinates &other)
{
    fx = other.fx;
    fy = other.fy;
    mpImage = other.mpImage;
    mbOnRaster = other.mbOnRaster;
    return *this;
}
void CDataCoordinates::SaveState(class CXMLDump & xmlDump)
{
    CXMLDumpScope graph("data_coo",xmlDump);
    xmlDump.Write ("data_x", fx);
    xmlDump.Write ("data_y", fy);
}
bool CDataCoordinates::InitFromXml(CXMLParseNode *pPointXml)
{
	float saveX = fx;
	float saveY = fy;

    pPointXml->GetValue ("data_x", fx);
    pPointXml->GetValue ("data_y", fy);
	return (saveX != fx || saveY != fy);
}
