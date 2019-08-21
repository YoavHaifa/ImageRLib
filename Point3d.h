#pragma once
#include "atltypes.h"

class AFX_EXT_CLASS CPoint3d :
	public CPoint
{
public:
	CPoint3d(void);
	CPoint3d(int initX, int initY, int initZ)
		: CPoint(initX, initY)
		, z(initZ)
	{
	}
public:
	~CPoint3d(void);
	void Set(int initX, int initY, int initZ)
	{
		x = initX;
		y = initY;
		z = initZ;
	}
	int z;
};
class AFX_EXT_CLASS CPoint4d : public CPoint3d
{
public:
	CPoint4d(void)
		: t(0)
	{
	}
	CPoint4d(int initX, int initY, int initZ, int initT)
		: CPoint3d(initX, initY, initZ)
		, t(initT)
	{
	}
	void Set(int initX, int initY, int initZ, int initT)
	{
		CPoint3d::Set(initX, initY, initZ);
		t = initT;
	}
	int t;
};
