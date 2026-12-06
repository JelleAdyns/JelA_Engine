#ifndef SCENEMANAGER_H
#define SCENEMANAGER_H

#include <type_traits>
#include "JelA/Scene.h"

namespace jela
{
    template <typename T>
    concept cDerivedScene = std::is_base_of_v<Scene, T> || !std::is_same_v<T, Scene>;
    class SceneManager final
    {
    public:

        SceneManager() = default;
        ~SceneManager() = default;
        SceneManager(const SceneManager&) = delete;
        SceneManager(SceneManager&&) noexcept = delete;
        SceneManager& operator=(const SceneManager&) = delete;
        SceneManager& operator=(SceneManager&&) noexcept = delete;

        void Draw() const;
        void Update();

        template <cDerivedScene SceneType>
        Scene* SetScene()
        {
            while (!m_Scenes.empty())
            {
                m_Scenes.back().pScene->OnExit();
                m_Scenes.pop_back();
            }

            m_pActiveScene = AddScene<SceneType>();
            return m_pActiveScene;
        }

        template <cDerivedScene SceneType>
        Scene* PushScene(bool keepRenderingPrevScene)
        {
            if (!m_Scenes.empty())
            {
                m_Scenes.back().pScene->OnSuspend();
                m_Scenes.back().render = keepRenderingPrevScene;
            }

            m_pActiveScene = AddScene<SceneType>();
            return m_pActiveScene;
        }

        void PopScene()
        {
            if (m_Scenes.empty()) return;

            m_Scenes.back().pScene->OnExit();
            m_Scenes.pop_back();

            if(!m_Scenes.empty())
            {
                m_Scenes.back().pScene->OnResume();
                m_Scenes.back().render = true;
            }

            if (m_Scenes.empty()) m_pActiveScene = nullptr;
            else m_pActiveScene = m_Scenes.back().pScene.get();
        }
    private:

        template <cDerivedScene SceneType>
        Scene* AddScene()
        {
            Scene* pCreatedScene = m_Scenes.emplace_back(true, std::make_unique<SceneType>()).pScene.get();

            pCreatedScene->Load();        // Adding all necessary objects to the scene with their components
            pCreatedScene->Init(); // Initializing the components of the objects
            pCreatedScene->OnEnter();     // Final actions the user might want to perform after all objects are completely initialized
            pCreatedScene->Start();

            return pCreatedScene;
        }

        void FixedUpdate();

        struct SceneInfo
        {
            bool render;
            std::unique_ptr<Scene> pScene;
        };

        bool m_FirstUpdatePassed{false};
        float m_LagTime{};
        Scene* m_pActiveScene {nullptr};
        std::vector<SceneInfo> m_Scenes{}; // Technicaly used as a std::stack, but using std::vector to be able to iterate over all scenes in "Draw()"
    };
}


#endif //SCENEMANAGER_H
