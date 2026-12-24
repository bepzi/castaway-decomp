#include "common/base/core/e_ncamera.h"
#include <stddef.h>
#include <string.h>
#include "common/base/core/e_storage.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_buffercopy.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

ENCamera::ENCamera()
{
    m_szName[0] = 0;
    m_nID = 0;
    m_nKeys = 0;
}

ENCamera::~ENCamera() {}

void ENCamera::Init(const char* szName, int nID, int nKeys)
{
    strcpy(m_szName, szName);
    m_nID = nID;
    m_nKeys = nKeys;
    Allocate();
}

void ENCamera::Write(EStream& s)
{
    int nVersion = kVersion;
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
        case kVersion:
        {
            s.Read(m_szName, sizeof(m_szName));
            s >> m_nID;
            s >> m_nKeys;

            Allocate();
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
        case kVersion:
        {
            s->Read(m_szName, sizeof(m_szName));
            s->Read(&m_nID, sizeof(m_nID));
            s->Read(&m_nKeys, sizeof(m_nKeys));

            Allocate();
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
    buff += CopyFromBuffer(nVersion, buff);

    switch (nVersion)
    {
        case kVersion:
        {
            buff += CopyFromBuffer(m_szName, buff);
            buff += CopyFromBuffer(m_nID, buff);
            buff += CopyFromBuffer(m_nKeys, buff);

            Allocate();
            for (int i = 0; i < m_nKeys; i++)
            {
                ENCameraPoint& cp = m_cameraPointsArray[i];
                buff += CopyFromBuffer(cp.m_nTime, buff);
                buff += CopyFromBuffer(cp.m_position, buff);
                buff += CopyFromBuffer(cp.m_orientation, buff);
                buff += CopyFromBuffer(cp.m_fFOV, buff);
                buff += CopyFromBuffer(cp.m_fTargetDistance, buff);
                buff += CopyFromBuffer(cp.m_fNearRange, buff);
                buff += CopyFromBuffer(cp.m_fFarRange, buff);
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
