#ifndef SCENE_H
#define SCENE_H

#include "../../src/SceneHandlers/PhysicsHandler.h"
#include "../../src/SceneHandlers/GameObjectHandler.h"
#include "../../src/SceneHandlers/ComponentHandler.h"
#include "Memory/SingleLinkAllocators.h"
#include "Components/Component.h"


namespace jela
{
    class Collider;

    class Scene
    {
    public:
        static constexpr std::size_t DEFAULT_MAX_GAME_OBJECTS = 100;
        static constexpr std::size_t DEFAULT_POOL_SIZE = 50'000'000;

        explicit Scene(std::size_t maxGameObjects):
            Scene{maxGameObjects, DEFAULT_POOL_SIZE, false}
        {}
        explicit Scene(std::size_t poolSize, bool allowLargerSize):
            Scene{DEFAULT_MAX_GAME_OBJECTS, poolSize, allowLargerSize}
        {}
        Scene():
            Scene{DEFAULT_MAX_GAME_OBJECTS, DEFAULT_POOL_SIZE, true}
        {}
        explicit Scene(std::size_t maxGameObjects, std::size_t poolSize, bool allowLargerPoolSize);


        virtual ~Scene();
        Scene(const Scene&) = delete;
        Scene(Scene&&) noexcept = delete;
        Scene& operator=(const Scene&) = delete;
        Scene& operator=(Scene&&) noexcept = delete;

        std::size_t GetMaxObjects() const { return m_GameObjectHandler.GetCapacity(); }

        virtual void Load() = 0;
        virtual void OnEnter() {}
        virtual void OnExit() {}
        virtual void OnSuspend() {}
        virtual void OnResume() {}

        void Init() const;
        void Start() const;
        void Draw() const;
        void FixedUpdate();
        void Update();

        bool IsBeingDestroyed() const { return m_IsBeingDestroyed; }
        void SetDrawGizmos(bool draw) { m_DrawGizmos = draw; }

        class GameObjectDoor
        {
            friend class GameObject;

            template <cDerivedComponent T, typename ...Args>
            static T* AddComponent(Scene* pScene, Args&& ...args);
            static void RemoveComponent(Scene* pScene, const Component* pCompToRemove);
            template <template<typename> typename Container>
            static void RemoveComponents(Scene* pScene, const Container<Component*>& pCompsToRemove);
            static GameObject& ConsumeGameObject(Scene* pScene, GameObject&& gameObject);
        };

        class ColliderDoor
        {
            friend class Collider;

            static void RegisterCollider(Scene* pScene, Collider* pCollider);
            static void UnregisterCollider(Scene* pScene, Collider* pCollider);
        };

    protected:

        GameObject& AddGameObject();

    private:

        template <cDerivedComponent T, typename ...Args> T* AddComponent(Args&& ...args);
        void RemoveComponent(const Component* pCompToRemove);

        template <template<typename> typename Container>
        void RemoveComponents(const Container<Component*>& pCompsToRemove);

        GameObject& ConsumeGameObject(GameObject&& gameObject);

        void RegisterCollider(Collider* pCollider);
        void UnregisterCollider(Collider* pCollider);

        bool m_DrawGizmos{true};
        bool m_IsBeingDestroyed{false};
        SingleLinkAllocator m_MemoryPool;

        GameObjectHandler m_GameObjectHandler;
        ComponentHandler m_ComponentHandler{m_MemoryPool};
        PhysicsHandler m_PhysicsHandler{};
    };

    //GameObjectDoor
    template <cDerivedComponent T, typename ... Args>
    T* Scene::GameObjectDoor::AddComponent(Scene* pScene, Args&&... args)
    {
        return pScene->AddComponent<T>(std::forward<Args>(args)...);
    }
    template <template <typename> class Container>
    void Scene::GameObjectDoor::RemoveComponents(Scene* pScene, const Container<Component*>& pCompsToRemove)
    {
        pScene->RemoveComponents<Container>(pCompsToRemove);
    }


    //Scene
    template <cDerivedComponent T, typename ... Args>
    T* Scene::AddComponent(Args&&... args)
    {
        return m_ComponentHandler.AddComponent<T>(std::forward<Args>(args)...);
    }
    template <template <typename> class Container>
    void Scene::RemoveComponents(const Container<Component*>& pCompsToRemove)
    {
        m_ComponentHandler.RemoveComponents<Container>(pCompsToRemove);
    }

    // ---------------------------------------------------------------------------------------------------------------
}

#endif //SCENE_H
