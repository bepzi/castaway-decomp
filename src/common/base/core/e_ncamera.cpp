#include "common/base/core/e_ncamera.h"
#include <stddef.h>
#include <string.h>
#include "common/base/core/e_storage.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

ENCamera::ENCamera()
{
    m_szName[0] = 0;
    m_nID = 0;
    m_nKeys = 0;
}

ENCamera::~ENCamera() {}

void ENCamera::Write(EStream& s)
{
    int nVersion = 0;
    s << nVersion;
    s.Write(m_szName, sizeof(m_szName));
    s << m_nID;
    s << m_nKeys;

    for (int i = 0; i < m_nKeys; i++)
    {
        ENCameraPoint& cameraPoint = m_cameraPointsArray[i];
        s << cameraPoint.m_nTime;
        s << cameraPoint.m_position;
        s << cameraPoint.m_orientation;
        s << cameraPoint.m_fFOV;
        s << cameraPoint.m_fTargetDistance;
        s << cameraPoint.m_fNearRange;
        s << cameraPoint.m_fFarRange;
    }
}

void ENCamera::Read(EStream& s)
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

            m_cameraPointsArray.SetSize(m_nKeys, 0);
            for (int i = 0; i < m_nKeys; i++)
            {
                ENCameraPoint& cp = m_cameraPointsArray[i];
                s >> cp.m_nTime;
                s >> cp.m_position;
                s >> cp.m_orientation;
                s >> cp.m_fFOV;
                s >> cp.m_fTargetDistance;
                s >> cp.m_fNearRange;
                s >> cp.m_fFarRange;
            }

            char copyName[sizeof(m_szName)];
            strcpy(copyName, m_szName);
            int j = 0;
            for (int i = 0; i < (int)strlen(copyName); i++)
            {
                if (copyName[i] != ' ')
                {
                    m_szName[j++] = copyName[i];
                }
            }
            m_szName[j] = 0;
            break;
        }
    }
}

void ENCamera::Read(EFile* s)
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

            m_cameraPointsArray.SetSize(m_nKeys, 0);
            for (int i = 0; i < m_nKeys; i++)
            {
                ENCameraPoint& cp = m_cameraPointsArray[i];
                s->Read(&cp.m_nTime, sizeof(cp.m_nTime));
                s->Read(&cp.m_position, sizeof(cp.m_position));
                s->Read(&cp.m_orientation, sizeof(cp.m_orientation));
                s->Read(&cp.m_fFOV, sizeof(cp.m_fFOV));
                s->Read(&cp.m_fTargetDistance, sizeof(cp.m_fTargetDistance));
                s->Read(&cp.m_fNearRange, sizeof(cp.m_fNearRange));
                s->Read(&cp.m_fFarRange, sizeof(cp.m_fFarRange));
            }

            char copyName[sizeof(m_szName)];
            strcpy(copyName, m_szName);
            int j = 0;
            for (int i = 0; i < (int)strlen(copyName); i++)
            {
                if (copyName[i] != ' ')
                {
                    m_szName[j++] = copyName[i];
                }
            }
            m_szName[j] = 0;
            break;
        }
    }
}

unsigned int ENCamera::Read(unsigned char* buff)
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

            m_cameraPointsArray.SetSize(m_nKeys, 0);
            for (int i = 0; i < m_nKeys; i++)
            {
                ENCameraPoint* cp = &m_cameraPointsArray[i];
                memcpy(&cp->m_nTime, buff, sizeof(cp->m_nTime));
                memcpy(&cp->m_position, buff + offsetof(ENCameraPoint, m_position), sizeof(cp->m_position));
                memcpy(&cp->m_orientation, buff + offsetof(ENCameraPoint, m_orientation), sizeof(cp->m_orientation));
                memcpy(&cp->m_fFOV, buff + offsetof(ENCameraPoint, m_fFOV), sizeof(cp->m_fFOV));
                memcpy(&cp->m_fTargetDistance, buff + offsetof(ENCameraPoint, m_fTargetDistance),
                       sizeof(cp->m_fTargetDistance));
                memcpy(&cp->m_fNearRange, buff + offsetof(ENCameraPoint, m_fNearRange), sizeof(cp->m_fNearRange));
                memcpy(&cp->m_fFarRange, buff + offsetof(ENCameraPoint, m_fFarRange), sizeof(cp->m_fFarRange));
                buff += sizeof(ENCameraPoint);
            }

            char copyName[sizeof(m_szName)];
            strcpy(copyName, m_szName);
            int j = 0;
            for (int i = 0; i < (int)strlen(copyName); i++)
            {
                if (copyName[i] != ' ')
                {
                    m_szName[j++] = copyName[i];
                }
            }
            m_szName[j] = 0;
            break;
        }
    }

    return buff - start;
}
