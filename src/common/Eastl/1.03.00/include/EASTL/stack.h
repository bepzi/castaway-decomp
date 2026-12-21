/*
Copyright (C) 2009-2010 Electronic Arts, Inc.  All rights reserved.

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

#ifndef EASTL_STACK_H
#define EASTL_STACK_H

#include <EASTL/internal/config.h>
#include <EASTL/vector.h>
#include <stddef.h>

namespace eastl
{
    /// EASTL_STACK_DEFAULT_NAME
    ///
    /// Defines a default container name in the absence of a user-provided name.
    ///
    #ifndef EASTL_STACK_DEFAULT_NAME
        #define EASTL_STACK_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " stack" // Unless the user overrides something, this is "EASTL stack".
    #endif

    /// stack
    ///
    /// stack is an adapter class provides a LIFO (last-in, first-out) interface
    /// via wrapping a sequence that provides at least the following operations:
    ///     push_back
    ///     pop_back
    ///     back
    ///
    template <typename T, typename Container = eastl::vector<T> >
    class stack
    {
    public:
        typedef stack<T, Container>                 this_type;
        typedef Container                           container_type;
        typedef typename Container::value_type      value_type;
        typedef typename Container::reference       reference;
        typedef typename Container::const_reference const_reference;
        typedef typename Container::size_type       size_type;

    public:
        container_type c; // The C++ standard specifies that you declare a protected member variable of type Container called 'c'.

    public:
        stack() : c() { }
        explicit stack(const container_type& x) : c(x) { }

        bool            empty() const { return c.empty(); }
        size_type       size() const  { return c.size(); }

        reference       top()         { return c.back(); }
        const_reference top() const   { return c.back(); }

        void            push(const value_type& value) { c.push_back(value); }
        void            pop()         { c.pop_back(); }

        container_type&       get_container()       { return c; }
        const container_type& get_container() const { return c; }

    }; // class stack

} // namespace eastl

#endif // Header include guard
