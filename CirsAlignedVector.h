#if !defined ( __CIRS_SHARED_CIRSALIGNEDVECTOR_H__)
#define __CIRS_SHARED_CIRSALIGNEDVECTOR_H__

//*************************************************************************
//**  All pages of this document contain proprietary and confidential    **
//**  information of Philips Medical Systems (Cleveland), Inc. and are   **
//**  intended for exclusive use by current Philips personnel. Copying,  **
//**  disclosure to others or other use is prohibited without the        **
//**  express written authorization of Philips' Law Department. Report   **
//**  violations of this requirement to the Philips Law Department,      **
//**  Cleveland, Ohio 44143 U.S.A.                                       **
//*************************************************************************

//  Description:   CIRS Aligned Vector class helper
//                 This container class is the same as std::vector except
//                 the default allocator is an AlignedAllocator

#include <vector>

//#include "CirsAlignedAllocator.h"

//template < typename T, int align = 64> struct CirsAlignedVector {
//    typedef std::vector < T, Cirs::Util::AlignedAllocator <T, align> > vector_type;
//};
template < typename T> struct CirsAlignedVector {
    typedef std::vector < T > vector_type;
};

namespace Cirs {
namespace Util {

//template < typename T, int align = 64> struct AlignedVector {
//    typedef std::vector < T, AlignedAllocator <T, align> > vector_type;
template < typename T> struct AlignedVector {
    typedef std::vector < T > vector_type;
};

} // namespace Util
} // namespace Cirs

//**********************************************************************
//  Common Image Reconstruction System (CIRS) Library
//  Copyright (c) 2002-2005, Philips Medical Systems (Cleveland), Inc.
//  Written Xiangyu Z. Huang
//
//  Filename:      CirsAlignedVector.h
//  Created:       12-June-2002
//
//  Modifications:
//     12-Jun-02  XHuang  Created.
//**********************************************************************
#endif // __CIRS_SHARED_CIRSALIGNEDVECTOR_H__