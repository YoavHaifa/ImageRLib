#pragma once
#include "afxtempl.h"

// CMask - a binary mask raster (nLines x nCols, row-major), where each pixel
// is either:
//   0             -> background
//   non-zero (conventionally 255) -> foreground
//
// A CMask owns its own raster buffer (allocated in the constructor, freed in
// the destructor). Dilate/Erode/Threshold all fill *this* object's raster
// from another source (a CMask for Dilate/Erode, a raw typed raster for
// Threshold) - the object being called is always the destination.
//
// Dilate expands foreground regions (grows the mask) using a 3x3 structuring
// element: a pixel becomes foreground if ANY of its 3x3 neighbors (including
// itself) in the source mask is foreground.
//
// Erode shrinks foreground regions (contracts the mask) using the same 3x3
// neighborhood: a pixel stays foreground only if ALL of its 3x3 neighbors
// (including itself) in the source mask are foreground.
//
// Pixels outside the raster (at the border) are treated as background, so
// foreground regions never "grow" past the raster edges during Dilate, and
// border foreground pixels get eroded away during Erode unless their whole
// 3x3 neighborhood (as far as it exists inside the raster) is foreground.
class AFX_EXT_CLASS CMask
{
public:
	// Allocates an nLines x nCols raster (uninitialized - call Dilate,
	// Erode, or Threshold to fill it, or GetRaster() to fill it yourself).
	CMask(int nLines, int nCols);
	virtual ~CMask(void);

	int GetNLines() const { return mnLines; }
	int GetNCols() const { return mnCols; }
	int GetNPixels() const { return mnPixels; }

	const unsigned char* GetMaskRaster() const { return mpMask; }
	unsigned char* GetMaskRaster() { return mpMask; }

	// Fills *this* from srcMask, dilated by one pixel in every direction
	// (3x3 structuring element). srcMask must be the same size as *this*.
	void Dilate(const CMask& srcMask);

	// Fills *this* from srcMask, eroded by one pixel in every direction
	// (3x3 structuring element by defaulet). srcMask must be the same size as *this*.
	void Erode(const CMask& srcMask, int kernelSide = 1);// 1 --> 3*3, 2 --> 5*5, etc.
	void FastErode(const CMask& srcMask, int kernelSide = 1);// 1 --> 3*3, 2 --> 5*5, etc.

	void Zero();

	// Fills *this* from a raw typed raster: pixel (iLine, iCol) becomes
	// foreground (1) if pSrcRaster[iLine * mnCols + iCol] is within
	// [tMin, tMax] (inclusive), background (0) otherwise.
	// pSrcRaster must be sized mnLines * mnCols, same layout as GetRaster().
	template<typename T>
	void Threshold(const T *pSrcRaster, T tMin, T tMax);

private:
	int mnLines;
	int mnCols;
	int mnPixels;   // == mnLines * mnCols, cached so raster-wide loops (e.g. Threshold) don't need to re-derive it or track a row/col pair
	unsigned char *mpMask;

	// Returns true if pMask(iLine, iCol) is foreground (non-zero).
	// Coordinates outside the raster are treated as background, which is
	// what gives Dilate/Erode their edge behavior described above.
	bool IsForeground(const unsigned char *pMask, int iLine, int iCol) const;

	// Reports an explicit error (in all build configurations, not just
	// debug) if srcMask isn't the same size as *this*. Used by Dilate and
	// Erode before they touch the rasters.
	bool CheckSameSize(const CMask &srcMask) const;

	// CMask owns a raw raster buffer (mpMask), so the default copy
	// constructor/assignment (shallow pointer copy) would cause a double
	// delete. Disabled for now - implement a deep copy here if you ever
	// need to copy a CMask.
	CMask(const CMask&);
	CMask& operator=(const CMask&);
};

// Threshold is implemented here (in the header) rather than explicitly
// instantiated in the .cpp, since - unlike CEdger's ComputeEdge - the set of
// T types callers will need isn't fixed in advance (raw pixel types, HU
// values, etc.). This lets any translation unit instantiate it for
// whatever T it needs.
template<typename T>
void CMask::Threshold(const T *pSrcRaster, T tMin, T tMax)
{
	// Thresholding doesn't care about 2D neighbors (unlike Dilate/Erode),
	// so it can just walk the raster as one flat array of mnPixels values -
	// mnPixels is what makes that a single loop instead of a nested
	// iLine/iCol loop with a recomputed index.
	for (int i = 0; i < mnPixels; i++)
	{
		T value = pSrcRaster[i];
		mpMask[i] = (value >= tMin && value <= tMax) ? 1 : 0;
	}
}
