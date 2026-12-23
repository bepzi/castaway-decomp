#ifndef COMMON_ENGINE_RESOURCE_QUEUELIST_H
#define COMMON_ENGINE_RESOURCE_QUEUELIST_H

struct QueueList
{
    unsigned int& Msg() { return m_pMsgs; }
    QueueList*& Prev() { return m_prev; }
    QueueList*& Next() { return m_next; }

    unsigned int m_pMsgs;
    QueueList* m_prev;
    QueueList* m_next;
};

#endif
