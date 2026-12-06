#include "JelA/Managers/SceneManager.h"

#include "JelA/Engine.h"
#include "JelA/Scene.h"

namespace jela
{
    void SceneManager::Draw() const
    {
        if (!m_FirstUpdatePassed) return;

        for (const auto& [render, pScene] : m_Scenes)
            if(render) pScene->Draw();
    }
    void SceneManager::FixedUpdate()
    {
        if (!m_pActiveScene) return;

        m_LagTime += ENGINE.GetDeltaTime();

        while (m_LagTime >= ENGINE.GetFixedTimeStep())
        {
            m_pActiveScene->FixedUpdate();
            m_LagTime -= ENGINE.GetFixedTimeStep();
        }

    }
    void SceneManager::Update()
    {
        FixedUpdate();
        if (m_pActiveScene) m_pActiveScene->Update();

        m_FirstUpdatePassed = true;
    }
}
