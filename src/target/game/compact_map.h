#ifndef TARGET_GAME_COMPACT_MAP_H
#define TARGET_GAME_COMPACT_MAP_H

#include <EASTL/vector.h>
#include <EASTL/functional.h>
#include <EASTL/iterator.h>
#include <EASTL/utility.h>

namespace simstd
{
    template <typename Key, typename T, typename Compare = eastl::less<Key>, typename Allocator = eastl::allocator>
    class compact_map
    {
    public:
        typedef Key key_type;
        typedef T mapped_type;
        typedef eastl::pair<Key, T> value_type;
        typedef eastl::vector<value_type, Allocator> container_type;
        typedef value_type* iterator;
        typedef const value_type* const_iterator;
        typedef size_t size_type;

        compact_map() : _M_t(Allocator(NULL)), _M_key_compare() {}
        compact_map(const compact_map& __x) : _M_t(__x._M_t), _M_key_compare(__x._M_key_compare) {}

        compact_map& operator=(const compact_map& __x)
        {
            if (this != &__x)
            {
                _M_t = __x._M_t;
                _M_key_compare = __x._M_key_compare;
            }
            return *this;
        }

        iterator begin() { return _M_t.begin(); }
        iterator end() { return _M_t.end(); }
        size_type size() const { return _M_t.size(); }
        void clear() { _M_t.clear(); }

        eastl::pair<iterator, bool> insert(const value_type& __v) { return insert_unique(__v); }

        eastl::pair<iterator, bool> insert_unique(const value_type& __v)
        {
            if (_M_t.empty())
                return eastl::pair<iterator, bool>(_M_insert(_M_t.begin(), __v), true);

            iterator __insertIter = _M_lower_bound(__v);
            if (__insertIter != end())
            {
                if (__insertIter->first != __v.first)
                    return eastl::pair<iterator, bool>(_M_insert(__insertIter, __v), true);
                __insertIter->second = __v.second;
                return eastl::pair<iterator, bool>(__insertIter, false);
            }

            return eastl::pair<iterator, bool>(_M_insert(_M_t.end(), __v), true);
        }

        iterator find(const key_type& __key) { return (iterator)_M_find(__key); }

        iterator erase(iterator __position) { return _M_t.erase(__position); }

        size_type erase(const key_type& __key)
        {
            iterator iter = (iterator)_M_find(__key);
            if (iter != _M_t.end())
            {
                _M_t.erase(iter);
                return 1;
            }
            return 0;
        }

        iterator _M_lower_bound(const value_type& __v) { return _M_lower_bound(__v.first); }

        iterator _M_lower_bound(const key_type& __key)
        {
            iterator __first = _M_t.begin();
            ptrdiff_t __len = eastl::distance(__first, _M_t.end());
            ptrdiff_t __half;
            iterator __middle;

            while (__len > 0)
            {
                __half = __len >> 1;
                __middle = __first;
                eastl::advance(__middle, __half);
                if (_M_key_compare(__middle->first, __key))
                {
                    __first = __middle;
                    ++__first;
                    __len = __len - __half - 1;
                }
                else
                {
                    __len = __half;
                }
            }

            return __first;
        }

        const_iterator _M_find(const key_type& __key) const
        {
            const_iterator __first = _M_t.begin();
            ptrdiff_t __len = eastl::distance(__first, _M_t.end());
            ptrdiff_t __half;
            const_iterator __middle;

            while (__len > 0)
            {
                __half = __len >> 1;
                __middle = __first;
                eastl::advance(__middle, __half);
                if (!_M_key_compare(__middle->first, __key))
                {
                    __len = __half;
                }
                else
                {
                    __first = __middle;
                    ++__first;
                    __len = __len - __half - 1;
                }
            }

            if (__first != _M_t.end() && _M_key_compare(__key, __first->first))
                __first = _M_t.end();
            return __first;
        }

        iterator _M_insert(iterator __position, const value_type& __x)
        {
            size_type __n = __position - _M_t.begin();
            _M_t.reserve(_M_t.size() + 1);
            __position = _M_t.begin() + __n;
            return _M_t.insert(__position, __x);
        }

    private:
        container_type _M_t;

    protected:
        Compare _M_key_compare;
    };
} // namespace simstd

#endif
