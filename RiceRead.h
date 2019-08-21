#pragma once

typedef unsigned long PBits;
typedef unsigned short Fval;

class AFX_EXT_CLASS CRiceRead
{
public:
    static const int LONGSZ = 5;
    static const int LONGMS = 31;

    static const int LONGSIZE = LONGMS+1;


	// The constructor gets as input a pointer to a buffer containing the
	// encoded bit stream produced by a Cmprs_RiceWrite object. 

	// the nbits parameter determines how many significant bits there are
	// in the data (least bits of course) .

	// blsz is the block size parameter of the encoding, and I think the default
	// value is just ok , but you may try to experiment with it to see if
	// you can get better compression.
    CRiceRead(const unsigned char* iptr, int iinput_size, int nbits=12,int blsz=16);
    ~CRiceRead(void);
	// This is the routine which decodes 2-D picture data from the stream
	// written by RiceEncodePict . 
	void RiceDecodePict(unsigned short *pict,int w,int h);

	// This is the routine which decodes 1-D data from the stream written
	// by RiceEncodeData , Data compression is achieved whenever this data
	// tends to be small values.
	void RiceDecodeData(short *data,int len);

	int GetBlockSz(void) { return blocksz; }
	int GetNbits(void) { return num_bits; }

private:
	int ReadVal(int nbits); // read a val of specified bit length
	int ReadRiceVal(void);  // read a Rice encoded value , I.E. read until the
	// first encountered one bit and return the number
	// of bits read-1.
	const unsigned char* ptr;
	const unsigned char* end_ptr;  /* omer */

	PBits word;             // The current word read from the buffer. it is
	// always assumed that the first bit to be read
	// is in the m.s.b of word and when bits are
	// read word gets left shifted

	int nbits;          // The number bits remaining to be read in word.
	int num_bits;
	int blocksz;
	void decodeblk(short *buf,int len); // perfrom a one block rice decoding 

	static char ctab[256];              // A table to count the number of zero
	// bits before the first one bit in an
	// 8 bit value.
	static int iflag;
	static void InitCtab(void);
};
