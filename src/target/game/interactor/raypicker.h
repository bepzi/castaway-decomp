#ifndef TARGET_GAME_INTERACTOR_RAYPICKER_H
#define TARGET_GAME_INTERACTOR_RAYPICKER_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec3.h"
#include <float.h>

class E3DWindow;
class EBound3;
class EInstance;
class ERC;
class ESimsCam;
class ETexture;
class EVec3;
class ISimInstance;

static const float kMaxRayLength = 1000.0f;
static const float kMinPickRadius = 1.0f;

class RayPicker
{
public:
    static const int kTestInterval = 5; // in frames

    void SetMultisamplingOn(bool on) { m_bUseMultisampling = on; }

    static bool IntersectRayAABB(const EVec3 p, const EVec3& d, const EBound3& a, float& tmin, EVec3& q)
    {
        float maxS = -FLT_MAX;
        float minT = FLT_MAX;

        for (int i = 0; i < 3; i++)
        {
            if (fabsf(d[i]) < 0.0001f)
            {
                if (p[i] < a.vMin[i] || p[i] > a.vMax[i])
                {
                    return false;
                }
                continue;
            }

            float s = (a.vMin[i] - p[i]) / d[i];
            float t = (a.vMax[i] - p[i]) / d[i];
            if (s > t)
            {
                float temp = s;
                s = t;
                t = temp;
            }

            if (s > maxS)
            {
                maxS = s;
            }
            if (t < minT)
            {
                minT = t;
            }
            if (minT < 0.0f || maxS > minT)
            {
                return false;
            }
        }

        tmin = minT;
        q = p + d * (double)minT;
        return true;
    }

    RayPicker();
    ~RayPicker();
    void GetColorFromFrameBuffer(ETexture* tex, int x, int y, unsigned char* final_colors);
    void InitWindow(E3DWindow& window, ERC* prc);
    eastl::vector<ISimInstance*, eastl::allocator>& CreateImage(
        const eastl::vector<ISimInstance*, eastl::allocator>& hit_objects_vector,
        int,
        int,
        const eastl::vector<EInstance*, eastl::allocator>&,
        eastl::vector<ISimInstance*, eastl::allocator>& final_hit_list,
        bool&,
        bool&);
    eastl::vector<EInstance*, eastl::allocator>& CreateImageMultiSampledWithWalls(
        const eastl::vector<ISimInstance*, eastl::allocator>& hit_objects_vector,
        int screen_x,
        int screen_y,
        const eastl::vector<EInstance*, eastl::allocator>& vWalls,
        eastl::vector<EInstance*, eastl::allocator>& final_hit_list,
        bool& out_hitFloor,
        bool& out_hitWall);
    EInstance* FindClosestArchitectureHit(ESimsCam* pCamera,
                                          unsigned int screen_x,
                                          unsigned int screen_y,
                                          float& dist,
                                          eastl::vector<EInstance*, eastl::allocator>& vNearestWalls,
                                          bool increase_bbox);
    eastl::vector<ISimInstance*, eastl::allocator>& CreateImageMultiSampled(
        const eastl::vector<ISimInstance*, eastl::allocator>& hit_objects_vector,
        int screen_x,
        int screen_y,
        const eastl::vector<EInstance*, eastl::allocator>&,
        eastl::vector<ISimInstance*, eastl::allocator>& final_hit_list,
        bool& out_hitFloor,
        bool&);
    EInstance* FindClosestBasedOnBBox(const eastl::vector<EInstance*, eastl::allocator>& vObjects,
                                      ESimsCam* pCamera,
                                      unsigned int screen_x,
                                      unsigned int screen_y,
                                      float& dist,
                                      EVec3& hit_point);

protected:
    float m_ScreenWidth;
    float m_ScreenHeight;
    unsigned short m_FinalRenderTargetWidth;
    unsigned short m_FinalRenderTargetHeight;
    unsigned short m_RenderTargetBitDepth;
    ETexture* m_RenderTargetTexture;
    bool m_bUseMultisampling;
    int m_SamplingValue;
};

#endif
