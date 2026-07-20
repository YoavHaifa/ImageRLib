#pragma once
#include "NamedObject.h"

// Exstensive Comments by Claude AI - July 20, 2026
// 
// CEdger - computes "edge" (high-pass / local-contrast) images from a raster.
//
// The core idea (see the algorithm description at the top of Edger.cpp):
//   1) For every pixel, compute the average value of its surrounding
//      N x M rectangle (the "environment").
//   2) The edge value is (roughly) the pixel value minus that local average.
//   3) The final output blends the original pixel value with the edge value
//      using mSrcWeight.
//
// A CEdger instance is tied to a fixed raster size (mnLines x mnCols) and to
// one numeric type family (float vs. int/short), chosen once at construction
// time via bFloat. Internally it keeps a scratch buffer (mpSumLinesInt /
// mpSumLinesFloat) sized to the raster, used to hold running sums of pixel
// values so that the environment average can be computed incrementally
// (add the next line/column, subtract the one that fell out of range)
// instead of re-summing the whole rectangle for every pixel.
class AFX_EXT_CLASS CEdger :
	public CNamedObject
{
public:
	// nLines, nCols : dimensions of the raster this Edger will process.
	// bFloat        : true  -> raster/scratch buffers use float
	//                 false -> raster/scratch buffers use int (short pixels, int sums)
	CEdger(int nLines, int nCols, bool bFloat);
	virtual ~CEdger(void);

	// Main entry point: computes the edge-filtered raster.
	//   pEdgeRaster  : [out] destination raster, same size as pImageRaster
	//   pImageRaster : [in]  source raster to process
	//   pSumLines    : [scratch] buffer used internally to hold per-pixel
	//                  running sums (must be sized nLines * nCols; matches
	//                  the mpSumLinesInt/mpSumLinesFloat buffer type)
	//   nLinesInEnv  : height of the averaging environment (must be odd)
	//   nColsInEnv   : width of the averaging environment (must be odd)
	// T is the pixel type (float or short), S is the accumulator/sum type
	// (float or int) - kept separate so integer pixels can be summed in a
	// wider/exact type without overflow or precision loss.
	template<typename T, typename S>
	void AFX_EXT_CLASS ComputeEdge (T *pEdgeRaster, const T *pImageRaster, S *pSumLines, int nLinesInEnv, int nColsInEnv);

	// Returns true if this Edger was constructed for a raster of exactly
	// this size. Callers use this to detect stale/reused Edger instances
	// before calling ComputeEdge.
	bool CheckSize(int nLines, int nCols);

private:
	// Scratch buffers holding the running column/line sums used while
	// computing the environment average. Only one of these two is
	// allocated, depending on mbFloat (int buffer for short/int pixels,
	// float buffer for float pixels).
	int *mpSumLinesInt;
	float *mpSumLinesFloat;

	int mnLines;    // raster height this Edger was constructed for
	int mnCols;     // raster width this Edger was constructed for
	bool mbFloat;   // true if this Edger operates on float data (see mpSumLinesFloat)
	FILE *mpfLog;   // optional debug log file (opened in the constructor)

	// Combines the original pixel value with its local edge value:
	//   result = src * mSrcWeight - (average of the environment)
	// where "average" = sum / nSummed.
	template<typename T, typename S>
	inline T ComputeResultValue(T src, S sum, int nSummed);

	// Second pass: walks column-by-column down the raster, turning the
	// per-line partial sums (from SumLines) into full 2D rectangle sums by
	// accumulating over nLinesInEnv lines (add the line entering the
	// window, subtract the line leaving it), then converts each rectangle
	// sum into an edge value via ComputeResultValue. Handles the raster
	// edges specially, where the environment is clipped to fewer lines.
	template<typename T, typename S>
	void SumCols(const T *pImageRaster, T *pEdgeRaster, S *pSumLines, int nLinesInEnv, int nColsInEnv);

	// First pass: for each line of the raster independently, computes a
	// running horizontal sum over a window of nColsInEnv pixels (add the
	// column entering the window, subtract the one leaving it) and stores
	// one sum per pixel into pSumLines. This is the per-line "row sum"
	// that SumCols later combines vertically into full rectangle sums.
	// Handles the left/right raster edges, where the window is clipped.
	template<typename T, typename S>
	bool SumLines(const T *pImageRaster, S *pSumLines, int nColsInEnv);

	// Weight applied to the original pixel value in ComputeResultValue
	// (pixel * mSrcWeight - environment average). Default 1.05.
	float mSrcWeight;
	//bool Verify(const char * zText);
};
