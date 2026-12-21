#ifndef COMMON_EASTL_1_03_00_INCLUDE_EASTL_INTRUSIVE_LIST_H
#define COMMON_EASTL_1_03_00_INCLUDE_EASTL_INTRUSIVE_LIST_H

#include "target/game/simulator/core/intrusive_list_node.h"

namespace eastl {

template <class T, class Pointer, class Reference>
class intrusive_list_iterator {
public:
    intrusive_list_iterator(T* pNode) { mpNode = pNode; }
    intrusive_list_iterator() {}
    typedef intrusive_list_iterator<T, T*, T&> iterator;
    intrusive_list_iterator(const iterator& x) { mpNode = x.mpNode; }
    Pointer operator->() const { return mpNode; }
    Reference operator*() const { return *mpNode; }
    intrusive_list_iterator& operator++() { mpNode = static_cast<T*>(mpNode->mpNext); return *this; }
public:
    T* mpNode;
};

template <class T, class Pointer, class Reference>
inline bool operator!=(const intrusive_list_iterator<T, Pointer, Reference>& a, const intrusive_list_iterator<T, Pointer, Reference>& b) {
    return a.mpNode != b.mpNode;
}

class intrusive_list_base {
public:
    intrusive_list_base() { mAnchor.mpPrev = &mAnchor; mAnchor.mpNext = &mAnchor; }
    bool empty() const { return mAnchor.mpPrev == &mAnchor; }
protected:
    intrusive_list_node mAnchor;
};

template <class T>
class intrusive_list : public intrusive_list_base {
public:
    typedef intrusive_list_iterator<T, T*, T&> iterator;
    intrusive_list() {}
    iterator begin() { return iterator(static_cast<T*>(mAnchor.mpNext)); }
    iterator end() { return iterator(static_cast<T*>(&mAnchor)); }
    void push_front(T& x) {
        x.mpNext = mAnchor.mpNext;
        x.mpPrev = &mAnchor;
        mAnchor.mpNext = &x;
        x.mpNext->mpPrev = &x;
    }
    static void remove(T& x) {
        intrusive_list_node& prev = *x.mpPrev;
        intrusive_list_node& next = *x.mpNext;
        prev.mpNext = &next;
        next.mpPrev = &prev;
    }
};

} // namespace eastl

#endif
