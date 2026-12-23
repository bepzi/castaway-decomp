#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

class EScene
{
public:
    virtual ~EScene();
    EScene();
    void SetLights(ELights* pLights);

protected:
    ELights m_lights;
    EMat4 m_mLookAt;
    EVec3 m_vCurrentPos;
};

EScene _scene;
EScene* _pScene = NULL;

EScene::EScene()
{
    _pScene = this;

    ELights l;
    l.numDir = 1;
    l.numPoint = 0;
    l.amb.vColor = EVec3(0.0f);
    l.dir[0].vColor = EVec3(0.0f);
    l.dir[0].vDir.Set(0.0f, 1.0f, 0.0f);
    SetLights(&l);

    EMat4 mLookAt;
    mLookAt.Id();
    m_mLookAt = mLookAt;
    m_vCurrentPos = EVec3(0.0f);
}

EScene::~EScene() { _pScene = NULL; }

void EScene::SetLights(ELights* pLights)
{
    int numDir = pLights ? pLights->numDir : 0;
    int numPoint = pLights ? pLights->numPoint : 0;
    m_lights.numDir = numDir;
    m_lights.numPoint = numPoint;

    if (pLights)
    {
        m_lights.amb = pLights->amb;

        int i;
        for (i = 0; i < numDir; i++)
        {
            m_lights.dir[i] = pLights->dir[i];
        }

        for (i = 0; i < numPoint; i++)
        {
            m_lights.point[i] = pLights->point[i];
        }
    }
    else
    {
        m_lights.amb.vColor = EVec3(0.0f);
    }
}
