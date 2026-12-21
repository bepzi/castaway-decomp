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


#ifndef EASTL_FIXED_MAP_H
#define EASTL_FIXED_MAP_H

#include <EASTL/map.h>
#include <EASTL/internal/fixed_pool.h>

namespace eastl
{
    template <typename Key, typename T, size_t nodeCount, bool bEnableOverflow = true, typename Compare = eastl::less<Key> >
    class fixed_map : public map<Key, T, Compare, fixed_node_pool<sizeof(typename map<Key, T>::node_type),
                                 nodeCount, map<Key, T>::kValueAlignment, map<Key, T>::kValueAlignmentOffset, bEnableOverflow> >
    {
    public:
        typedef fixed_node_pool<sizeof(typename map<Key, T>::node_type), nodeCount,
                    map<Key, T>::kValueAlignment, map<Key, T>::kValueAlignmentOffset, bEnableOverflow> fixed_allocator_type;
        typedef map<Key, T, Compare, fixed_allocator_type>                                         base_type;
        typedef fixed_map<Key, T, nodeCount, bEnableOverflow, Compare>                             this_type;

        static const size_t kMaxSize = nodeCount;

    protected:
        char mBuffer[fixed_allocator_type::kBufferSize];

    public:
        fixed_map()
            : base_type(fixed_allocator_type(mBuffer))
        {
        }

    private:
        fixed_map(const this_type&);
        this_type& operator=(const this_type&);
    }; // fixed_map

} // namespace eastl

#endif // Header include guard
