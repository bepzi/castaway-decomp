#include "common/base/core/e_math.h"

unsigned int _urandseed = 1;

static const int kMaxMatrixSize = 256;

bool MatrixInvert(float* const* a, int n)
{
    int indxc[kMaxMatrixSize];
    int indxr[kMaxMatrixSize];
    int ipiv[kMaxMatrixSize];
    int irow;

    for (int c = 0; c < n; c++)
    {
        ipiv[c] = -1;
    }

    irow = 0;
    int icol = 0;
    for (int i = 0; i < n; i++)
    {
        float big = 0.0f;
        for (int j = 0; j < n; j++)
        {
            if (ipiv[j] == 0)
            {
                continue;
            }

            for (int k = 0; k < n; k++)
            {
                if (ipiv[k] == -1)
                {
                    float absval = EFABS(a[j][k]);
                    if (absval >= big)
                    {
                        big = absval;
                        irow = j;
                        icol = k;
                    }
                }
                else if (ipiv[k] > 0)
                {
                    return false;
                }
            }
        }

        ++(ipiv[icol]);
        if (irow != icol)
        {
            for (int l1 = 0; l1 < n; l1++)
            {
                float temp = a[irow][l1];
                a[irow][l1] = a[icol][l1];
                a[icol][l1] = temp;
            }
        }

        indxr[i] = irow;
        indxc[i] = icol;

        if (a[icol][icol] == 0.0f)
        {
            return false;
        }

        float pivinv = 1.0f / a[icol][icol];
        a[icol][icol] = 1.0f;
        for (int l2 = 0; l2 < n; l2++)
        {
            a[icol][l2] *= pivinv;
        }

        for (int ll = 0; ll < n; ll++)
        {
            if (ll == icol)
            {
                continue;
            }

            float dum = a[ll][icol];
            a[ll][icol] = 0.0f;
            for (int l3 = 0; l3 < n; l3++)
            {
                a[ll][l3] -= a[icol][l3] * dum;
            }
        }
    }

    for (int l4 = n - 1; l4 >= 0; l4--)
    {
        if (indxr[l4] == indxc[l4])
        {
            continue;
        }

        for (int k = 0; k < n; k++)
        {
            float temp = a[k][indxr[l4]];
            a[k][indxr[l4]] = a[k][indxc[l4]];
            a[k][indxc[l4]] = temp;
        }
    }

    return true;
}

float SignedRndf()
{
    float r = (((_urandseed = _urandseed * 0x41c64e6f + 0x303b) >> 16) & 0x7fff) / 32768.0f;
    return 2.0f * r - 1.0f;
}
