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
            struct Node
            {
                Node(const T& value, Node* y) : mData(value), mNext(y) {}
                void* operator new(size_t nSize) { return Policy::Allocator::Alloc(nSize); }
                void operator delete(void* p, size_t nSize) { Policy::Allocator::Free(p, nSize); }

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

                void operator++() { mRep = mRep->mNext; }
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
                Node* pNode = mHead;
                if (pNode)
                {
                    Node* newhead = pNode->mNext;
                    delete pNode;
                    mHead = newhead;
                }
            }
            bool Empty() { return mHead == 0; }
            Iterator Begin() { return Iterator(mHead); }
            Iterator End() { return Iterator(0); }
            void EraseAfter(Iterator& it)
            {
                Node* pNode = it.mRep;
                Node* pVictim = pNode->mNext;
                if (pVictim)
                {
                    pNode->mNext = pVictim->mNext;
                }
                delete pVictim;
            }

            void Erase(Iterator& it)
            {
                Node* tmp = mHead;
                if (it.mRep == tmp)
                {
                    PopFront();
                }
                else
                {
                    while (tmp && tmp->mNext != it.mRep)
                    {
                        tmp = tmp->mNext;
                    }
                    Node* pVictim = tmp->mNext;
                    if (pVictim)
                    {
                        tmp->mNext = pVictim->mNext;
                    }
                    delete pVictim;
                }
            }

        private:
            Node* mHead;
        };
    } // namespace SingleList
} // namespace CommonSense

#endif
