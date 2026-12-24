#include "common/base/core/e_nlattice.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_vec3.h"

ENLattice::ENLattice() {}

ENLattice::~ENLattice()
{
    int nSize = m_processControlPointsArray.GetSize();
    for (int i = 0; i < nSize; i++)
    {
        m_processControlPointsArray[i].m_controlPoints.Deallocate();
    }
    m_processControlPointsArray.Deallocate();

    nSize = m_controlPointsArray.GetSize();
    for (int i = 0; i < nSize; i++)
    {
        m_controlPointsArray[i].m_controlPoints.Deallocate();
    }
    m_controlPointsArray.Deallocate();
}

void ENLattice::Write(EStream& s)
{
    s << kVersion;
    s.Write(m_szName, sizeof(m_szName));
    s << m_nID;

    if (m_processControlPointsArray.GetSize())
    {
        s << (m_nNumXControlPoints + kNumBorderControlPoints);
        s << (m_nNumYControlPoints + kNumBorderControlPoints);
        s << (m_nNumZControlPoints + kNumBorderControlPoints);
        s << m_nKeys;

        int numProcessControlPoints = (m_nNumXControlPoints + kNumBorderControlPoints) *
                                      (m_nNumYControlPoints + kNumBorderControlPoints) *
                                      (m_nNumZControlPoints + kNumBorderControlPoints);
        for (int i = 0; i < m_nKeys; i++)
        {
            ENLatticePoints& pts = m_processControlPointsArray[i];
            for (int j = 0; j < numProcessControlPoints; j++)
            {
                s << pts.m_controlPoints[j];
            }
        }
        return;
    }

    s << m_nNumXControlPoints;
    s << m_nNumYControlPoints;
    s << m_nNumZControlPoints;
    s << m_nKeys;

    for (int i = 0; i < m_nKeys; i++)
    {
        ENLatticePoints& pts = m_controlPointsArray[i];
        for (int j = 0; j < m_nNumXControlPoints * m_nNumYControlPoints * m_nNumZControlPoints; j++)
        {
            s << pts.m_controlPoints[j];
        }
    }
}

void ENLattice::Read(EStream& s)
{
    int nVersion;
    s >> nVersion;
    switch (nVersion)
    {
        case kVersion:
        {
            s.Read(m_szName, sizeof(m_szName));
            s >> m_nID;
            s >> m_nNumXControlPoints;
            s >> m_nNumYControlPoints;
            s >> m_nNumZControlPoints;
            s >> m_nKeys;

            Allocate();
            for (int i = 0; i < m_nKeys; i++)
            {
                ENLatticePoints& pts = m_controlPointsArray[i];
                pts.m_controlPoints.SetSize(m_nNumXControlPoints * m_nNumYControlPoints * m_nNumZControlPoints, 0);
                for (int j = 0; j < m_nNumXControlPoints * m_nNumYControlPoints * m_nNumZControlPoints; j++)
                {
                    s >> pts.m_controlPoints[j];
                }
            }

            EString strName(m_szName);
            TArray<EString, TArrayDefaultAllocator> tokens;
            strName.Tokenize("_", tokens);

            const char* id = NULL;
            if (tokens.GetSize() > 0)
            {
                id = tokens[tokens.GetSize() - 1];
            }

            if (id)
            {
                m_nID = 0;
                int idx = 0;
                for (int i = strlen(id) - 1; i >= 0; i--)
                {
                    m_nID += (int)((id[i] - '0') * powf(10.0f, idx++));
                }
            }

            ProcessControlPoints();
            break;
        }
    }
}

void ENLattice::ProcessControlPoints()
{
    int nSize = (m_nNumXControlPoints + kNumBorderControlPoints) * (m_nNumYControlPoints + kNumBorderControlPoints) *
                (m_nNumZControlPoints + kNumBorderControlPoints);

    m_processControlPointsArray.SetSize(m_nKeys, 0);
    for (int i = 0; i < m_nKeys; i++)
    {
        m_processControlPointsArray[i].m_controlPoints.SetSize(nSize, 0);
    }

    for (int i = 0; i < m_nKeys; i++)
    {
        for (int x = 0; x < m_nNumXControlPoints + kNumBorderControlPoints; x++)
        {
            for (int y = 0; y < m_nNumYControlPoints + kNumBorderControlPoints; y++)
            {
                for (int z = 0; z < m_nNumZControlPoints + kNumBorderControlPoints; z++)
                {
                    int gid = x * (m_nNumZControlPoints + kNumBorderControlPoints) *
                                  (m_nNumYControlPoints + kNumBorderControlPoints) +
                              y * (m_nNumZControlPoints + kNumBorderControlPoints) + z;
                    m_processControlPointsArray[i].m_controlPoints[gid] = GetProcessPoint(i, x - 1, y - 1, z - 1);
                }
            }
        }
    }
}

EVec3 ENLattice::ReflectVector(EVec3 d0, EVec3 d1)
{
    d0 = d0.Normalize();
    EVec3 m = (d0 / d1).Normalize() / d0;
    EVec3 a = (d1 * d0) * d0;
    EVec3 b = (d1 * m) * m;
    return a - b;
}

EVec3 ENLattice::GetProcessPoint(int i, int x, int y, int z)
{
    int xx = x, yy = y, zz = z;

    if (x < 0)
    {
        x = 0;
    }
    if (x > m_nNumXControlPoints - 1)
    {
        x = m_nNumXControlPoints - 1;
    }

    if (y < 0)
    {
        y = 0;
    }
    if (y > m_nNumYControlPoints - 1)
    {
        y = m_nNumYControlPoints - 1;
    }

    if (z < 0)
    {
        z = 0;
    }
    if (z > m_nNumZControlPoints - 1)
    {
        z = m_nNumZControlPoints - 1;
    }

    int idx = x * m_nNumZControlPoints * m_nNumYControlPoints + y * m_nNumZControlPoints + z;
    EVec3 p = m_controlPointsArray[i].m_controlPoints[idx];

    if (xx != x || yy != y || zz != z)
    {
        EVec3 pp = p, pp1, pp2;

        if (xx < 0)
        {
            pp = GetProcessPoint(i, x, yy, zz);
            pp1 = GetProcessPoint(i, x + 1, yy, zz);
            if (m_nNumXControlPoints > 2)
            {
                pp2 = GetProcessPoint(i, x + 2, yy, zz);
                p += ReflectVector(pp - pp1, pp1 - pp2);
            }
            else
            {
                p += pp - pp1;
            }
        }

        if (xx > m_nNumXControlPoints - 1)
        {
            pp = GetProcessPoint(i, x, yy, zz);
            pp1 = GetProcessPoint(i, x - 1, yy, zz);
            if (m_nNumXControlPoints > 2)
            {
                pp2 = GetProcessPoint(i, x - 2, yy, zz);
                p += ReflectVector(pp - pp1, pp1 - pp2);
            }
            else
            {
                p += pp - pp1;
            }
        }

        if (yy < 0)
        {
            pp = GetProcessPoint(i, xx, y, zz);
            pp1 = GetProcessPoint(i, xx, y + 1, zz);
            if (m_nNumYControlPoints > 2)
            {
                pp2 = GetProcessPoint(i, xx, y + 2, zz);
                p += ReflectVector(pp - pp1, pp1 - pp2);
            }
            else
            {
                p += pp - pp1;
            }
        }

        if (yy > m_nNumYControlPoints - 1)
        {
            pp = GetProcessPoint(i, xx, y, zz);
            pp1 = GetProcessPoint(i, xx, y - 1, zz);
            if (m_nNumYControlPoints > 2)
            {
                pp2 = GetProcessPoint(i, xx, y - 2, zz);
                p += ReflectVector(pp - pp1, pp1 - pp2);
            }
            else
            {
                p += pp - pp1;
            }
        }

        if (zz < 0)
        {
            pp = GetProcessPoint(i, xx, yy, z);
            pp1 = GetProcessPoint(i, xx, yy, z + 1);
            if (m_nNumZControlPoints > 2)
            {
                pp2 = GetProcessPoint(i, xx, yy, z + 2);
                p += ReflectVector(pp - pp1, pp1 - pp2);
            }
            else
            {
                p += pp - pp1;
            }
        }

        if (zz > m_nNumZControlPoints - 1)
        {
            pp = GetProcessPoint(i, xx, yy, z);
            pp1 = GetProcessPoint(i, xx, yy, z - 1);
            if (m_nNumZControlPoints > 2)
            {
                pp2 = GetProcessPoint(i, xx, yy, z - 2);
                p += ReflectVector(pp - pp1, pp1 - pp2);
            }
            else
            {
                p += pp - pp1;
            }
        }
    }

    return p;
}

void ENLatticeCopyPoints(ENLatticePoints& dst, ENLatticePoints src) { dst = src; }
