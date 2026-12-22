#include "common/base/core/e_ndummy.h"
#include <stddef.h>
#include "common/base/core/e_array.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

ENDummy::ENDummy()
{
    m_szName[0] = 0;
    m_nID = 0;
    m_nKeys = 0;
}

ENDummy::~ENDummy() {}

void ENDummy::Write(EStream& s)
{
    int nVersion = 0;
    s << nVersion;
    s.Write(m_szName, sizeof(m_szName));
    s << m_nID;
    s << m_nKeys;

    for (int i = 0; i < m_nKeys; i++)
    {
        ENDummyPoint& dummyPoint = m_dummyPointsArray[i];
        s << dummyPoint.m_nTime;
        s << dummyPoint.m_position;
        s << dummyPoint.m_orientation;
    }
}

void ENDummy::Read(EStream& s)
{
    int nVersion;
    s >> nVersion;
    switch (nVersion)
    {
        case 0:
        {
            s.Read(m_szName, sizeof(m_szName));
            s >> m_nID;
            s >> m_nKeys;

            m_dummyPointsArray.SetSize(m_nKeys, 0);
            for (int i = 0; i < m_nKeys; i++)
            {
                ENDummyPoint& pt = m_dummyPointsArray[i];
                s >> pt.m_nTime;
                s >> pt.m_position;
                s >> pt.m_orientation;
            }
            break;
        }
    }
}

void ENDummy::Read(EFile* s)
{
    int nVersion;
    s->Read(&nVersion, sizeof(nVersion));
    switch (nVersion)
    {
        case 0:
        {
            s->Read(m_szName, sizeof(m_szName));
            s->Read(&m_nID, sizeof(m_nID));
            s->Read(&m_nKeys, sizeof(m_nKeys));

            m_dummyPointsArray.SetSize(m_nKeys, 0);
            for (int i = 0; i < m_nKeys; i++)
            {
                ENDummyPoint& pt = m_dummyPointsArray[i];
                s->Read(&pt.m_nTime, sizeof(pt.m_nTime));
                s->Read(&pt.m_position, sizeof(pt.m_position));
                s->Read(&pt.m_orientation, sizeof(pt.m_orientation));
            }
            break;
        }
    }
}

unsigned int ENDummy::Read(unsigned char* buff)
{
    unsigned char* start = buff;
    int nVersion;
    memcpy(&nVersion, buff, sizeof(nVersion));
    buff += sizeof(nVersion);

    switch (nVersion)
    {
        case 0:
        {
            memcpy(m_szName, buff, sizeof(m_szName));
            memcpy(&m_nID, buff + sizeof(m_szName), sizeof(m_nID));
            memcpy(&m_nKeys, buff + sizeof(m_szName) + sizeof(m_nID), sizeof(m_nKeys));
            buff += sizeof(m_szName) + sizeof(m_nID) + sizeof(m_nKeys);

            m_dummyPointsArray.SetSize(m_nKeys, 0);
            for (int i = 0; i < m_nKeys; i++)
            {
                ENDummyPoint& pt = m_dummyPointsArray[i];
                memcpy(&pt.m_nTime, buff, sizeof(pt.m_nTime));
                memcpy(&pt.m_position, buff + offsetof(ENDummyPoint, m_position), sizeof(pt.m_position));
                memcpy(&pt.m_orientation, buff + offsetof(ENDummyPoint, m_orientation), sizeof(pt.m_orientation));
                buff += sizeof(ENDummyPoint);
            }
            break;
        }
    }
    return buff - start;
}
