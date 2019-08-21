#pragma once

//*************************************************************************
//**  All pages of this document contain proprietary and confidential    **
//**  information of Philips Medical Systems (Cleveland), Inc. and are   **
//**  intended for exclusive use by current Philips personnel. Copying,  **
//**  disclosure to others or other use is prohibited without the        **
//**  express written authorization of Philips' Law Department. Report   **
//**  violations of this requirement to the Philips Law Department,      **
//**  Cleveland, Ohio 44143 U.S.A.                                       **
//*************************************************************************

namespace Cirs {
namespace Util {

template <typename T> inline void AlignedMalloc( T* p[], size_t len, int align)
{
    unsigned char *pcAllocated;
    unsigned char *pcUserPtr;

    pcAllocated = (unsigned char *)operator new(len*sizeof(T) + 2*align-1);
    //pcUserPtr =  (unsigned char*)((unsigned long)(pcAllocated + (align-1)) & ~(align-1));
    pcUserPtr =  (unsigned char*)((size_t)(pcAllocated + (align-1)) & ~(align-1));
    if ( pcUserPtr == pcAllocated ) {
        pcUserPtr = pcAllocated + align;
    }

    *reinterpret_cast<std::ptrdiff_t*>(pcUserPtr - sizeof(std::ptrdiff_t)) = pcUserPtr - pcAllocated;
    *p = reinterpret_cast<T*>(pcUserPtr);
    return;
}

template <typename T> inline void AlignedFree(T* p)
{
    // Do not delete empty pointers
    if (!p) return;
    unsigned char * pcAllocated;
    unsigned char * pcUserPtr;

    pcUserPtr = reinterpret_cast<unsigned char *> (p);
    pcAllocated = pcUserPtr - *reinterpret_cast<std::ptrdiff_t*>(pcUserPtr - sizeof(std::ptrdiff_t));
    operator delete( pcAllocated );
}

// TEMPLATE FUNCTION _Allocate
template <typename T> inline
T* _AlignedAllocate(size_t count, T *, int align)
{
    // allocate storage for count elements of type T
    T* p;
    AlignedMalloc (&p, count, align);
    return p;
}

// TEMPLATE FUNCTION _AlignedConstruct
template <typename T1, typename T2>
inline void _AlignedConstruct(T1 * ptr, const T2& val)
{
    // construct object at _Ptr with value _Val
    new ((void* )ptr) T1(val);
}
/*
// TEMPLATE FUNCTION _Destroy
template <typename T> inline
void _AlignedDestroy(T * ptr)
{
    // destroy object at ptr
    ptr->~T();
} */

// TEMPLATE CLASS AlignedAllocator
template <
    typename T,
    int Align = 64
>
class AlignedAllocator
{
    // generic AlignedAllocator for objects of typename T
public:
    typedef size_t size_type;
    typedef ptrdiff_t difference_type;
    typedef T* pointer;
    typedef const T* const_pointer;
    typedef T& reference;
    typedef const T& const_reference;
    typedef T value_type;

    template <typename OtherType>
    struct rebind
    {
        // convert an CirsAllignedAllocator<T> to
        // an AllignedAllocator < OtherType>
        typedef AlignedAllocator <OtherType, Align> other;
    };

    pointer address(reference val) const
    {   // return address of mutable val
        return (&val);
    }

    const_pointer address(const_reference val) const
    {   // return address of nonmutable _Val
        return (&val);
    }

    AlignedAllocator()
    {   // construct default AlignedAllocator (do nothing)
    }

    AlignedAllocator(const AlignedAllocator <T> &)
    {   // construct by copying (do nothing)
    }


    template <typename OtherType>
        AlignedAllocator(const AlignedAllocator <OtherType> &)
    {
        // construct from a related AlignedAllocator (do nothing)
    }

    template <typename OtherType>
        AlignedAllocator <T> & operator=(const AlignedAllocator <OtherType> &)
    {
        // assign from a related AlignedAllocator (do nothing)
        return (*this);
    }

    pointer allocate(size_type count, const void *)
    {   // allocate array of count elements, ignore hint
        return (_AlignedAllocate(count, (pointer)0, Align));
    }

    pointer allocate(size_type count)
    {   // allocate array of count elements
        return (_AlignedAllocate(count, (pointer)0, Align));
    }

    void deallocate(pointer ptr, size_type)
    {
        // deallocate object at ptr, ignore size
        AlignedFree(ptr);
    }

    void construct(pointer ptr, const T& val)
    {
        // since we only deal with simple data types, do nothing here
        // construct object at ptr with value val
        _AlignedConstruct(ptr, val);
        return;
    }

    void destroy(pointer ptr)
    {
        // since we only deal with simple data types, do nothing here
        // destroy object at ptr
        _AlignedDestroy (ptr);
    }

    size_t max_size() const
    {
        // estimate maximum array size
        size_t count = (size_t)(-1) / sizeof (T);
        return (0 < count ? count : 1);
    }
};


// allocator template operators
template<
	class ThisType,
	class OtherType
>
inline	bool operator == ( const AlignedAllocator<ThisType>&, const AlignedAllocator<OtherType>& )
{
	// test for allocator equality (always true)
	return true;
}

template<
	class ThisType,
	class OtherType
>
inline	bool operator != ( const AlignedAllocator<ThisType>&, const AlignedAllocator<OtherType>& )
{
	// test for allocator inequality (always false)
	return false;
}


// CLASS AlignedAllocator<void>
template<> class __declspec(dllimport) AlignedAllocator <void>
{
    // generic AlignedAllocator for type void
public:
    typedef void T;
    typedef T *pointer;
    typedef const T *const_pointer;
    typedef T value_type;

    template <typename OtherType>
    struct rebind
    {
        // convert an AlignedAllocator<void> to an AlignedAllocator <OtherType>
        typedef AlignedAllocator <OtherType> other;
    };

    AlignedAllocator()
    {
        // construct default AlignedAllocator (do nothing)
    }

    AlignedAllocator(const AlignedAllocator <T> &)
    {
        // construct by copying (do nothing)
    }

    template <typename OtherType>
        AlignedAllocator(const AlignedAllocator <OtherType> &)
    {
        // construct from related AlignedAllocator (do nothing)
    }

    template <typename OtherType>
        AlignedAllocator <T> & operator=(const AlignedAllocator <OtherType> &)
    {
        // assign from a related AlignedAllocator (do nothing)
        return (*this);
    }
};

} // namespace Util
} // namespace Cirs

//**********************************************************************
//  Common Image Reconstruction System (CIRS) Library
//  Copyright (c) 2002-2005, Philips Medical Systems (Cleveland), Inc.
//  Written Xiangyu Z. Huang
//
//  Filename:      CirsAlignedAllocator.h
//  Created:       12-June-2002
//
//  Description:   CIRS Aligned Allocator class
//
//  Modifications:
//     12-Jun-02  XHuang  Created.
//     16-Sep-02  XHuang  Remove the limitation of only capable of
//                         handling basic types and Added Cirs::Util
//                         ::AlignedAlloctor
//*********************************************************************
