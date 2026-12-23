#ifndef TARGET_GAME_BYTE_KEY_MAP_H
#define TARGET_GAME_BYTE_KEY_MAP_H

#include <EASTL/bitset.h>
#include <EASTL/vector.h>
#include <EASTL/utility.h>
#include <stddef.h>

namespace simstd
{
    extern unsigned char _S_bit_count[256];

    template <int Bytes>
    struct _WordCount;

    template <>
    struct _WordCount<4>
    {
        static size_t _M_count_bytes(const unsigned int& w)
        {
            const unsigned char* __byte_ptr = (const unsigned char*)&w;
            size_t __result = 0;
            __result += _S_bit_count[__byte_ptr[0]];
            __result += _S_bit_count[__byte_ptr[1]];
            __result += _S_bit_count[__byte_ptr[2]];
            __result += _S_bit_count[__byte_ptr[3]];
            return __result;
        }
    };

    template <class T>
    struct _Const_traits
    {
        typedef const T& reference;
    };
    template <class T>
    struct _Nonconst_traits
    {
        typedef T& reference;
    };

    template <size_t N, class T>
    class byte_key_map
    {
    public:
        typedef eastl::bitset<N> keys_type;
        typedef eastl::vector<T> data_type;

        struct _Byte_key_map_base_iterator
        {
            bool operator==(const _Byte_key_map_base_iterator& o) const
            { return _M_base_bitset == o._M_base_bitset && _M_bit_pos == o._M_bit_pos; }
            bool operator!=(const _Byte_key_map_base_iterator& o) const
            { return _M_base_bitset != o._M_base_bitset || _M_bit_pos != o._M_bit_pos; }

            keys_type* _M_base_bitset;
            data_type* _M_values;
            size_t _M_bit_pos;
            size_t _M_key_index;
        };

        template <class V, class Traits>
        struct _Byte_key_map_iterator : public _Byte_key_map_base_iterator
        {
            _Byte_key_map_iterator()
            {
                this->_M_base_bitset = 0;
                this->_M_values = 0;
                this->_M_bit_pos = N;
                this->_M_key_index = 0;
            }
            _Byte_key_map_iterator(keys_type* k, data_type* d, size_t key, size_t index)
            {
                this->_M_base_bitset = k;
                this->_M_values = d;
                this->_M_bit_pos = key;
                this->_M_key_index = index;
            }
            _Byte_key_map_iterator(const keys_type* k, const data_type* d, size_t key, size_t index)
            {
                this->_M_base_bitset = (keys_type*)k;
                this->_M_values = (data_type*)d;
                this->_M_bit_pos = key;
                this->_M_key_index = index;
            }
            _Byte_key_map_iterator(const _Byte_key_map_iterator<V, _Nonconst_traits<V> >& o)
            {
                this->_M_base_bitset = o._M_base_bitset;
                this->_M_values = o._M_values;
                this->_M_bit_pos = o._M_bit_pos;
                this->_M_key_index = o._M_key_index;
            }

            typename Traits::reference value() const { return (*this->_M_values)[this->_M_key_index]; }
            size_t key() const { return this->_M_bit_pos; }
            _Byte_key_map_iterator& operator++()
            {
                _M_increment();
                return *this;
            }
            void _M_increment()
            {
                size_t newPos = this->_M_base_bitset->find_next(this->_M_bit_pos);
                if (newPos != -1)
                {
                    this->_M_bit_pos = newPos;
                    this->_M_key_index++;
                }
                else
                {
                    this->_M_key_index = this->_M_values->size();
                    this->_M_bit_pos = N;
                }
            }
        };

        typedef _Byte_key_map_iterator<T, _Nonconst_traits<T> > iterator;
        typedef _Byte_key_map_iterator<T, _Const_traits<T> > const_iterator;

        byte_key_map(const eastl::allocator& __a = eastl::allocator()) : _M_data_t(__a) {}
        byte_key_map(const byte_key_map& __x) : _M_keys_t(__x._M_keys_t), _M_data_t(__x._M_data_t) {}

        byte_key_map& operator=(const byte_key_map& __x)
        {
            if (this != &__x)
            {
                _M_keys_t = __x._M_keys_t;
                _M_data_t = __x._M_data_t;
            }
            return *this;
        }

        iterator begin()
        {
            size_t bitPos = _M_keys_t.find_first();
            if (bitPos == -1)
            {
                bitPos = N;
            }
            return iterator(&_M_keys_t, &_M_data_t, bitPos, 0);
        }

        iterator end() { return iterator(&_M_keys_t, &_M_data_t, N, _M_data_t.size()); }
        const_iterator end() const { return const_iterator(&_M_keys_t, &_M_data_t, N, _M_data_t.size()); }

        size_t size() const { return _M_data_t.size(); }

        T& operator[](const size_t& k)
        {
            size_t __i = _M_do_find_key_index(k);
            return _M_data_t[__i];
        }

        void swap(byte_key_map& __x)
        {
            _M_data_t.swap(__x._M_data_t);
            eastl::swap(_M_keys_t, __x._M_keys_t);
        }

        void reserve(size_t n) { _M_data_t.reserve(n); }

        size_t capacity() const { return _M_data_t.capacity(); }

        eastl::pair<iterator, bool> insert(const eastl::pair<size_t, T>& v) { return insert_unique(v); }

        void erase(iterator __position)
        {
            _M_data_t.erase(_M_data_t.begin() + __position._M_key_index);
            _M_keys_t[__position._M_bit_pos] = false;
        }

        iterator find(const size_t& k) { return _M_find(k); }
        const_iterator find(const size_t& k) const { return const_iterator(_M_find(k)); }

        size_t _M_do_count_to(size_t __pos) const
        {
            size_t __result = N + 1;
            if (__pos >= N)
            {
                return N + 1;
            }

            typename keys_type::reference bitRef(_M_keys_t, __pos);
            if (bitRef)
            {
                int wordCount = (__pos >> eastl::kBitsPerWordShift) + 1;
                __result = 0;
                int curWord = 0;
                do
                {
                    if (curWord + 1 == wordCount)
                    {
                        unsigned int lastWord;
                        lastWord = ((const unsigned int*)&_M_keys_t)[curWord];
                        lastWord &= (~0u >> (eastl::kBitsPerWord - ((__pos & eastl::kBitsPerWordMask) + 1)));

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
                        const unsigned char* __byte_ptr = (const unsigned char*)&lastWord;
                        const unsigned char* __end_ptr = __byte_ptr + ((__pos & eastl::kBitsPerWordMask) >> 3) + 1;
                        for (; __byte_ptr < __end_ptr; __byte_ptr++)
                        {
                            __result += _S_bit_count[*__byte_ptr];
                        }
#else
                        const unsigned char* __byte_ptr = (const unsigned char*)&lastWord + 3;
                        const unsigned char* __end_ptr = __byte_ptr - ((__pos >> 3) & 3);
                        for (; __byte_ptr >= __end_ptr; __byte_ptr--)
                        {
                            __result += _S_bit_count[*__byte_ptr];
                        }
#endif
                    }
                    else
                    {
                        const unsigned int& word = ((const unsigned int*)&_M_keys_t)[curWord];
                        __result += _WordCount<4>::_M_count_bytes(word);
                    }
                    curWord++;
                } while (curWord < wordCount);
            }

            return __result;
        }

        size_t _M_do_find_key_index(size_t k) const
        {
            size_t count = _M_do_count_to(k);
            if (count != N + 1)
            {
                count--;
            }
            return count;
        }

        eastl::pair<iterator, bool> insert_unique(const eastl::pair<size_t, T>& __v)
        {
            if (_M_data_t.empty())
            {
                return eastl::pair<iterator, bool>(_M_insert(_M_data_t.begin(), __v), true);
            }

            size_t __keyIndex = _M_do_find_key_index(__v.first);
            size_t nextIndex = N;
            if (__keyIndex == N + 1)
            {
                size_t findNext = _M_keys_t.find_next(__v.first);
                if (findNext != -1)
                {
                    nextIndex = findNext;
                }
            }

            if (__keyIndex != N + 1 || (__keyIndex == N + 1 && nextIndex != N))
            {
                if (!_M_keys_t.test(__v.first))
                {
                    nextIndex = _M_do_find_key_index(nextIndex);
                    return eastl::pair<iterator, bool>(_M_insert(_M_data_t.begin() + nextIndex, __v), true);
                }

                _M_data_t[__keyIndex] = __v.second;
                return eastl::pair<iterator, bool>(iterator(&_M_keys_t, &_M_data_t, __v.first, __keyIndex), false);
            }

            return eastl::pair<iterator, bool>(_M_insert(_M_data_t.end(), __v), true);
        }

        iterator _M_insert(T* __position, const eastl::pair<size_t, T>& __x)
        {
            size_t __n = __position - _M_data_t.begin();
            _M_data_t.reserve(_M_data_t.size() + 1);
            __position = _M_data_t.begin() + __n;
            _M_data_t.insert(__position, __x.second);
            _M_keys_t.set(__x.first, true);
            return iterator(&_M_keys_t, &_M_data_t, __x.first, __n);
        }

        iterator _M_find(const size_t& __key) const
        {
            if (_M_data_t.empty())
            {
                return iterator(&_M_keys_t, &_M_data_t, N, _M_data_t.size());
            }

            size_t __keyIndex = _M_do_find_key_index(__key);
            if (__keyIndex != N + 1)
            {
                return iterator(&_M_keys_t, &_M_data_t, __key, __keyIndex);
            }
            return iterator(&_M_keys_t, &_M_data_t, N, _M_data_t.size());
        }

        static size_t _S_end_index;

    private:
        keys_type _M_keys_t;
        data_type _M_data_t;
    };
} // namespace simstd

#endif
