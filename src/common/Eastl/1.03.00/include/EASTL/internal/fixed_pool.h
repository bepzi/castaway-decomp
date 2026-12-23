/*
Copyright (C) 2005,2009-2010 Electronic Arts, Inc.  All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1.  Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
2.  Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.
3.  Neither the name of Electronic Arts, Inc. ("EA") nor the names of
    its contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY ELECTRONIC ARTS AND ITS CONTRIBUTORS "AS IS" AND ANY
EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL ELECTRONIC ARTS OR ITS CONTRIBUTORS BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

///////////////////////////////////////////////////////////////////////////////
// EASTL/internal/fixed_pool.h
// Written and maintained by Paul Pedriana - 2005.
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// This file implements the following
//     aligned_buffer
//     fixed_pool_base
//     fixed_pool
//     fixed_pool_with_overflow
//     fixed_hashtable_allocator
//     fixed_vector_allocator
//     fixed_swap
//
///////////////////////////////////////////////////////////////////////////////


#ifndef EASTL_INTERNAL_FIXED_POOL_H
#define EASTL_INTERNAL_FIXED_POOL_H


#include <EASTL/internal/config.h>
#include <EASTL/functional.h>
#include <EASTL/memory.h>
#include <EASTL/allocator.h>
#include <EASTL/type_traits.h>

#ifdef _MSC_VER
    #pragma warning(push, 0)
    #include <new>
    #pragma warning(pop)
#else
    #include <new>
#endif



namespace eastl
{

    /// EASTL_FIXED_POOL_DEFAULT_NAME
    ///
    /// Defines a default allocator name in the absence of a user-provided name.
    ///
    #ifndef EASTL_FIXED_POOL_DEFAULT_NAME
        #define EASTL_FIXED_POOL_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " fixed_pool" // Unless the user overrides something, this is "EASTL fixed_pool".
    #endif



    ///////////////////////////////////////////////////////////////////////////
    // aligned_buffer
    ///////////////////////////////////////////////////////////////////////////

    /// aligned_buffer
    ///
    /// This is useful for creating a buffer of the same size and alignment 
    /// of a given struct or class. This is useful for creating memory pools
    /// that support both size and alignment requirements of stored objects
    /// but without wasting space in over-allocating. 
    ///
    /// Note that we implement this via struct specializations, as some 
    /// compilers such as VC++ do not support specification of alignments
    /// in any way other than via an integral constant.
    ///
    /// Example usage:
    ///    struct Widget{ }; // This class has a given size and alignment.
    ///
    ///    Declare a char buffer of equal size and alignment to Widget.
    ///    aligned_buffer<sizeof(Widget), EASTL_ALIGN_OF(Widget)> mWidgetBuffer; 
    ///
    ///    Declare an array this time.
    ///    aligned_buffer<sizeof(Widget), EASTL_ALIGN_OF(Widget)> mWidgetArray[15]; 
    ///
    typedef char EASTL_MAY_ALIAS aligned_buffer_char; 

    template <size_t size, size_t alignment>
    struct aligned_buffer { aligned_buffer_char buffer[size]; };

    template<size_t size>
    struct aligned_buffer<size, 2>    { EA_PREFIX_ALIGN(2) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(2); };

    template<size_t size>
    struct aligned_buffer<size, 4>    { EA_PREFIX_ALIGN(4) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(4); };

    template<size_t size>
    struct aligned_buffer<size, 8>    { EA_PREFIX_ALIGN(8) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(8); };

    template<size_t size>
    struct aligned_buffer<size, 16>   { EA_PREFIX_ALIGN(16) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(16); };

    template<size_t size>
    struct aligned_buffer<size, 32>   { EA_PREFIX_ALIGN(32) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(32); };

    template<size_t size>
    struct aligned_buffer<size, 64>   { EA_PREFIX_ALIGN(64) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(64); };

    template<size_t size>
    struct aligned_buffer<size, 128>  { EA_PREFIX_ALIGN(128) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(128); };

    #if !defined(EA_PLATFORM_PSP) // This compiler fails to compile alignment >= 256 and gives an error.

    template<size_t size>
    struct aligned_buffer<size, 256>  { EA_PREFIX_ALIGN(256) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(256); };

    template<size_t size>
    struct aligned_buffer<size, 512>  { EA_PREFIX_ALIGN(512) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(512); };

    template<size_t size>
    struct aligned_buffer<size, 1024> { EA_PREFIX_ALIGN(1024) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(1024); };

    template<size_t size>
    struct aligned_buffer<size, 2048> { EA_PREFIX_ALIGN(2048) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(2048); };

    template<size_t size>
    struct aligned_buffer<size, 4096> { EA_PREFIX_ALIGN(4096) aligned_buffer_char buffer[size] EA_POSTFIX_ALIGN(4096); };

    #endif // EA_PLATFORM_PSP





    struct EASTL_API fixed_pool_base
    {
    public:
        fixed_pool_base(void* pMemory = NULL)
            : mpHead((Link*)pMemory)
        {
        }

        fixed_pool_base& operator=(const fixed_pool_base&)
        {
            // By design we do nothing. We don't attempt to deep-copy member data.
            return *this;
        }

        void init(void* pMemory, size_t memorySize, size_t nodeSize,
                  size_t alignment, size_t alignmentOffset = 0);

        bool can_allocate() const
        {
            return (mpHead != NULL);
        }

    public:
        struct Link
        {
            Link* mpNext;
        };

        Link* mpHead;

    }; // fixed_pool_base


    class EASTL_API fixed_pool : public fixed_pool_base
    {
    public:
        fixed_pool(void* pMemory = NULL)
            : fixed_pool_base(pMemory)
        {
        }

        fixed_pool(void* pMemory, size_t memorySize, size_t nodeSize,
                    size_t alignment, size_t alignmentOffset = 0)
        {
            init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);
        }

        fixed_pool& operator=(const fixed_pool&)
        {
            // By design we do nothing. We don't attempt to deep-copy member data.
            return *this;
        }

        void* allocate()
        {
            Link* pLink = mpHead;
            if(pLink)
            {
                mpHead = pLink->mpNext;
                return pLink;
            }
            else
            {
                return NULL;
            }
        }

        void deallocate(void* p)
        {
            ((Link*)p)->mpNext = mpHead;
            mpHead = (Link*)p;
        }

        const char* get_name() const
        {
            return EASTL_FIXED_POOL_DEFAULT_NAME;
        }

        void set_name(const char*)
        {
        }

    }; // fixed_pool


    template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
    class fixed_node_pool
    {
    public:
        typedef fixed_pool pool_type;
        typedef fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> this_type;

        static const size_t kNodeSize            = nodeSize;
        static const size_t kNodeCount           = nodeCount;
        static const size_t kNodesSize           = nodeCount * nodeSize;
        static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0) + nodeAlignmentOffset;
        static const size_t kNodeAlignment       = nodeAlignment;
        static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

    protected:
        pool_type mPool;

    public:
        fixed_node_pool(void* pNodeBuffer)
            : mPool(pNodeBuffer, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset)
        {
        }

        fixed_node_pool(const this_type& x)
            : mPool(x.mPool.mpHead, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset)
        {
        }

        this_type& operator=(const this_type& x)
        {
            mPool = x.mPool;
            return *this;
        }

        void* allocate(size_t /*n*/, int /*flags*/ = 0)
        {
            return mPool.allocate();
        }

        void* allocate(size_t /*n*/, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
        {
            return mPool.allocate();
        }

        void deallocate(void* p, size_t)
        {
            mPool.deallocate(p);
        }

        bool can_allocate() const
        {
            return mPool.can_allocate();
        }

        const char* get_name() const
        {
            return EASTL_FIXED_POOL_DEFAULT_NAME;
        }

        void set_name(const char*)
        {
        }

    }; // fixed_node_pool

    template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
    inline bool operator==(const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow>& a,
                           const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow>& b)
    {
        return (&a == &b);
    }

    template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
    inline bool operator!=(const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow>& a,
                           const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow>& b)
    {
        return (&a != &b);
    }

} // namespace eastl

#endif // Header include guard
