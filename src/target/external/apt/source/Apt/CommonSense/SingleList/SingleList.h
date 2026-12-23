#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_COMMONSENSE_SINGLELIST_SINGLELIST_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_COMMONSENSE_SINGLELIST_SINGLELIST_H
#include <stddef.h>

namespace CommonSense
{
    namespace SingleList
    {
        template <class T, class Policy>
        class SingleList
        {
        public:
            typedef typename Policy::Allocator Allocator;

            struct Node
            {
                Node(const T& value, Node* y) : mData(value), mNext(y) {}
                void* operator new(size_t nSize) { return Allocator::Alloc(nSize); }
                void operator delete(void* p, size_t nSize) { Allocator::Free(p, nSize); }

                T mData;
                Node* mNext;
            };
            class Iterator
            {
            public:
                Iterator(Node* pNode) : mRep(pNode) {}
                Iterator(const Iterator& other) : mRep(other.mRep) {}

                Iterator& operator=(const Iterator& other)
                {
                    mRep = other.mRep;
                    return *this;
                }

                Iterator& operator++()
                {
                    mRep = mRep->mNext;
                    return *this;
                }

                Iterator operator++(int)
                {
                    Iterator tmp(*this);
                    mRep = mRep->mNext;
                    return tmp;
                }
                T& operator*() const { return mRep->mData; }

                bool operator==(const Iterator& other) const { return mRep == other.mRep; }

                bool operator!=(const Iterator& other) const { return mRep != other.mRep; }

            private:
                friend class SingleList;

                Node* mRep;
            };

            SingleList() : mHead(0) {}
            ~SingleList() { Clear(); }
            void Clear()
            {
                while (!Empty())
                {
                    PopFront();
                }
            }
            void PushFront(const T& x)
            {
                Node* pNode = new Node(x, 0);
                pNode->mNext = mHead;
                mHead = pNode;
            }
            void PopFront()
            {
                if (mHead)
                {
                    Node* newhead = mHead->mNext;
                    delete mHead;
                    mHead = newhead;
                }
            }
            bool Empty() { return mHead == 0; }
            Iterator Begin() { return Iterator(mHead); }
            Iterator End() { return Iterator(0); }
            void EraseAfter(Iterator& it)
            {
                Node* pVictim = it.mRep->mNext;
                if (it.mRep->mNext)
                {
                    it.mRep->mNext = it.mRep->mNext->mNext;
                }
                delete pVictim;
            }

            void Erase(Iterator& it)
            {
                if (it.mRep == mHead)
                {
                    PopFront();
                    return;
                }

                Node* tmp = mHead;
                while (tmp && tmp->mNext != it.mRep)
                {
                    tmp = tmp->mNext;
                }

                Node* pVictim = tmp->mNext;
                if (tmp->mNext)
                {
                    tmp->mNext = tmp->mNext->mNext;
                }
                delete pVictim;
            }

        private:
            Node* mHead;
        };
    } // namespace SingleList
} // namespace CommonSense

#endif
