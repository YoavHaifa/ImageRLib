#include "StdAfx.h"
#include ".\riceread.h"
// When you view this code you might be puzzled by the ugly casting back
// and forth between Fvals and shorts.  These ugly casts are a result of
// a historical bug in the design which used shorts instead of Fvals .
// This usage of shorts lead to some bugs that were revealed only when 
// there were values greater than 2**15 in the data (Curtesey of Siemens 
// corp) and fixed , however the .h file was not changed to Fvals as it
// should be, in order to be backward compatible , hency the patchy code.

int CRiceRead::iflag = 0;
char CRiceRead::ctab[256];


#define LONGREAD( in, out ) \
	out = (in[0]<<24) + (in[1]<<16)+ (in[2]<<8) + in[3];\
	in += 4; \


//-----------------------------------------------------------------------------

// The next macros are do just the same as the inline functions that
// are in Cmprs_Rice.h file . As explained there they are used for efficiency
// considerations . See the comments there if you want to understand 
// the macros.
// omer3 : I inserted a limits check asked for freeze day of version 2.0 , for disk_server.
// probably because of faulty input files, we're out of bounds when reading the data. See
// also READRICEVAL
#define READVAL(lbits,val)\
	if (lbits <= reg_nbits) \
{\
	val= (int) (reg_word >> ( LONGSIZE-lbits)) ;\
	reg_word <<= lbits;\
	reg_nbits-=lbits;\
}\
else \
{\
	register  PBits nreg_word;\
	if (ptr<end_ptr)	{				/* omer3 */ \
	/*nreg_word = *ptr++;	*/		/* omer3 */ \
	LONGREAD(ptr,  nreg_word );\
	} \
   else								/* omer3 */ \
   nreg_word = 0;					/* omer3 */ \
   /* omer3	 register PBits nreg_word = *ptr++; */ \
   reg_word |= nreg_word >> reg_nbits ;\
   val = (int) (reg_word >> (LONGSIZE-lbits)) ;\
   register int diff= (lbits-reg_nbits);\
   reg_word = nreg_word << diff;\
   reg_nbits = LONGSIZE - diff;\
}\

//-----------------------------------------------------------------------------

#define READRICEVAL(val,label) \
{\
	register int v; \
	val = 0;\
	if (reg_word == 0) \
{\
	val=reg_nbits;\
	if (ptr<end_ptr){				/* omer3 */ \
	/*reg_word = *ptr++;*/			/* omer3 */ \
	LONGREAD(ptr,  reg_word );\
	}\
				else							/* omer3 */ \
				reg_word = 0;					/* omer3 */ \
				/* omer3 reg_word = *ptr++; */ \
				reg_nbits = LONGSIZE;\
}\
	\
	if ((v=ctab[reg_word >> (LONGSIZE-8)]) < 8) \
{\
	val += v;\
	reg_word <<= (v+1);\
	reg_nbits -= (v+1);\
	goto label;\
}\
	reg_word <<= 8;\
	reg_nbits -= 8;\
	val += 8;\
	\
	if ((v=ctab[reg_word >> (LONGSIZE-8)]) < 8) \
{\
	val+=v;\
	reg_word <<= (v+1);\
	reg_nbits -= (v+1);\
	goto label;\
}\
	reg_word <<= 8;\
	reg_nbits -= 8;\
	val += 8;\
	\
	if ((v=ctab[reg_word >> (LONGSIZE-8)]) < 8) \
{\
	val+=v;\
	reg_word <<= (v+1);\
	reg_nbits -= (v+1);\
	goto label;\
}\
	reg_word <<= 8;\
	reg_nbits -= 8;\
	val += 8;\
	\
	v=ctab[reg_word >> (LONGSIZE-8)] ;\
	val += v;\
	reg_word <<= (v+1);\
	reg_nbits -= (v+1);\
label: ; \
}\

//-----------------------------------------------------------------------------

// PTRANS macro transforms the n+1 bit signed difference into n bit value
// using the known predictor value. This macro will work for signed integers.
// See the algorithms document in order to understand why we have this
// transformation.
// There is somewhat mystical and cryptic line here in this macro which says:
//  diff ^= diff << 31 
// It is somewhat confusing at first sight but what this line does, is a 'not'
// operation on all the bits of a negative number (since << here is an
// arithmetical shift involving sign extension ). Those of you who remember
// what is the two's complement representation of a negative number will
// recognize that this infact is equal to getting the absolute value of the
// negative number - 1. Here this operation is preceded by a left shift
//  diff= diff<<1 , And that heans that after the xor we will also have the
// sign bit in the lsb , just as we wanted (See the document) .
//
// Half and Fmask are constants contained in registers defined at the start
// of the routine and they are 2**(num_bits-1) and (2**num_bits)-1 respectively.

#define PTRANS(pred,val,diff) \
	diff = val - pred;\
	if (pred < Half) \
{ \
	if (val > (pred << 1)) diff = val; \
	else \
{\
	diff = diff<<1;\
	diff ^= diff >> 31;  \
}\
}\
else \
{ \
	if (pred - diff > Fmask ) diff = Fmask - val; \
	else \
{\
	diff = diff<<1;\
	diff^= diff >> 31;  \
}\
}\

//-----------------------------------------------------------------------------

// This is of course the inverse of the PTRANS transformation .
#define DTRANS(pred,diff,val) \
	if (pred < Half ) \
{\
	if (diff > (pred << 1) ) val = (Fval)diff; \
	else \
{\
	int ddiff= (- (diff & 1)) ^ (diff >> 1);\
	val= (Fval)(pred+ddiff);\
}\
}\
else\
{\
	if ( diff > (Fmask - pred) << 1 )  val = (Fval)(Fmask-diff); \
   else \
{\
	int ddiff= (- (diff & 1)) ^ (diff >> 1);\
	val= (Fval)(pred+ddiff);\
}\
}\


//-----------------------------------------------------------------------------

// RiceRead constructor 
CRiceRead::CRiceRead(const unsigned char *iptr, int iinput_size, int inbits,int iblocksz) 
{
	num_bits = inbits;

	if(inbits > 16 || inbits < 0)
	{
		//T_ELOG("illegal nbits parameter %d !!\n",inbits);
		abort();
	}
	blocksz = iblocksz;
	if (blocksz>16 || blocksz < 4)
	{
		//T_ELOG("illegal block size parameter %d !!\n",iblocksz);
		abort();
	}
	if (!iflag)
	{
		// initialize the zero count table
		iflag = 1;
		InitCtab();
	}
	ptr   = iptr;
	end_ptr = ptr + iinput_size;
	word  = 0;
	nbits = 0;
}


CRiceRead::~CRiceRead(void)
{
}
//-----------------------------------------------------------------------------

// Create the zero count table. This table counts the number of M.S.B zero
// bits until the first one bit is encountered.
void CRiceRead::InitCtab(void)
{
	int i;
	ctab[0] = 8;
	for(i = 255;i > 0; i--)
	{
		if (i & 0x80) ctab[i] = 0;
		else ctab[i] = 1  +ctab[i<<1];
	}
}

//-----------------------------------------------------------------------------

// decode a Rice encoded block from the stream.
void CRiceRead::decodeblk(short *block,int len)
{
	int code_ind;

	register int i;
	// reg_word and reg_nbits are used here to put those often used
	// values into registers, a thing which helps the optimizer to do its
	// task.
	register PBits reg_word = word;
	register int   reg_nbits = nbits;

	READVAL(4,code_ind);

	if (code_ind == num_bits-1)
	{ 
		// we had an all zero block

		for (i = 0;i < len; i++) block[i] = 0;
		word  = reg_word;
		nbits = reg_nbits;
		return;
	}

	if (code_ind)
		if (code_ind == num_bits)  /* no encoding just read the values */
			for(i = 0;i < len;i++)
			{
				register int rv;
				READVAL(code_ind,rv);
				block[i]=(short)rv;
			}
		else    // general case , read the LSB's and rice read the MSB's
			for(i = 0;i < len;i++)
			{
				register int val;
				READVAL(code_ind,val);
				register int rv;
				READRICEVAL(rv,lb1);
				block[i]=(short)(val+ (rv << code_ind));
			}
	else
		// only Rice encoded values
		for(i = 0;i < len; i++)
		{
			register int rv;
			READRICEVAL(rv,lb2);
			block[i]=(short)rv;
		}

		word  = reg_word;
		nbits = reg_nbits;
}

//-----------------------------------------------------------------------------

// Rice Decode a data stream 
void CRiceRead::RiceDecodeData(short *data,int len)
{
	while (len > blocksz)
	{
		decodeblk(data,blocksz);
		data += blocksz;
		len  -= blocksz;
	}
	if (len)
		decodeblk(data,len);
}

//-----------------------------------------------------------------------------

// The counterpart to EncodePict of course , this routine is also
// recursive and is left without comments since once Encode is understood
// decode is quite the same.
void CRiceRead::RiceDecodePict(unsigned short *ipict,int w,int h)
{
	Fval  *pict = (Fval *)ipict;
	register const int Half = 1 << (num_bits-1);
	register const int Fmask = (1 << num_bits) -1;
	if (w == 1 && h == 1)
	{
		// again the patchy code is needed because of historical bug backwards
		// compatibility.
		pict[0] = (Fval)ReadVal(12);  
		if (pict[0] == 0xfff) 
			pict[0] = (Fval)ReadVal(num_bits);
		return;
	}
	int pw = (w+1) >> 1;
	int ph = (h+1) >> 1;

	Fval *spict = new Fval[2*pw*ph];
	short *respict = (short *)spict+pw*ph;

	RiceDecodePict(spict,pw,ph);

	for(int i = 0;i < pw*ph; i++) 
		respict[i]=(short)ReadVal(2);
	int dlen = w * h - pw * ph;
	Fval *stpict = new Fval[dlen];
	Fval *dpict  = stpict;

	RiceDecodeData((short *)stpict,dlen);

	Fval *sp  = spict;
	short *rs = respict;

	for(int j = 0;j < h>>1; j++)
	{  
		for(int i = 0;i < w >> 1;i++,rs++,sp++,pict += 2)
		{
			int pred = *sp;
			DTRANS(pred,dpict[0],pict[0]);

			DTRANS(pred,dpict[1],pict[1]);

			DTRANS(pred,dpict[2],pict[w]);
			dpict += 3;

			pict[w+1] = (*sp<<2)+ *rs - (pict[0] + pict[1] + pict[w]);
		}
		if (w & 1)
		{
			int pred = *sp;
			DTRANS(pred,*dpict,pict[0]);
			pict[w] = (*sp<<1) + *rs - pict[0];
			dpict++;
			sp++;
			rs++;
			pict++;
		}
		pict += w;
	}
	if (h & 1)
	{
		for(int i = 0;i < w >> 1;i++,sp++,rs++,pict += 2)
		{
			int pred = *sp;
			DTRANS(pred,*dpict,pict[0]);
			pict[1] = (*sp<<1) + *rs - pict[0];
			dpict++;
		}
		if (w & 1) pict[0] = *sp;
	}
	delete spict;
	delete stpict;
}

//-----------------------------------------------------------------------------

// The next two routines ReadVal and ReadRiceVal are not actually used in
// the CRiceRead code because for maximum efficiency of the decoding
// they are implemented as macros. ( I have tried using this more elegant
// inline functions , but the optimizer is not smart enough to inline them
// as well as when macros are used. )
// However you might want to read the comments here when attempting to
// understand the macros

// Read an 'lbits' bits values from the stream
inline int CRiceRead::ReadVal(int lbits)
{
	register int val;
	if (lbits <= nbits)
	{
		// val is contained entirely in word. just read it and shift word
		val= (int) (word >> (LONGSIZE-lbits));
		word <<= lbits;
		nbits-=lbits;
		return val;
	}
	else
	{
		// we need to read also the next word in order to form val
		//register PBits nword = *ptr++;
		register PBits nword;
		LONGREAD(ptr,nword);
		word |= nword >> nbits;
		val= (int) (word >> (LONGSIZE-lbits));
		register int diff= (lbits-nbits);
		word = nword << diff;
		nbits = LONGSIZE - diff;
		return val;
	}
}

