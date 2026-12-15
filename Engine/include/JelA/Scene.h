#ifndef SCENE_H
#define SCENE_H
#include <typeindex>

#include "Memory/SingleLinkAllocators.h"
#include "Components/Component.h"

namespace jela
{
    class Collider;
    class GameObject;

    class Scene
    {
    private:
        class GameObjectHandler final
        {
        public:
            explicit GameObjectHandler(SingleLinkAllocator& alloc, std::size_t maxObjects);
            ~GameObjectHandler() { Clear(); }
            GameObjectHandler(const GameObjectHandler& other) = delete;
            GameObjectHandler(GameObjectHandler&& other) noexcept = default;
            GameObjectHandler& operator=(const GameObjectHandler& other) = delete;
            GameObjectHandler& operator=(GameObjectHandler&& other) noexcept = delete;

            std::size_t GetCapacity() const {return m_GameObjectAlloc.GetCapacity();}
            GameObject& ConsumeGameObject(GameObject&& gameObject);
            void RemoveDead();
            void Clear();

            const std::vector<GameObject*>& GameObjects() const {return m_pGameObjects;}
        private:

            void DestroyGameObject(GameObject* pGameObject);

            FixedSizeAllocator m_GameObjectAlloc;
            std::vector<GameObject*> m_pGameObjects{};
        };

        class ComponentHandler final
        {
        private:
            class AnyComponent final
            {
            public:

                template <cDerivedComponent T, typename ...Args>
                static AnyComponent make_component(ComponentAllocator& alloc, Args&& ... args);

                template <cDerivedComponent T> T* Get() const;
                Component* GetBasePointer() const;

                ~AnyComponent();

                AnyComponent(const AnyComponent&) = delete;
                AnyComponent& operator=(const AnyComponent&) = delete;
                AnyComponent(AnyComponent&& other) noexcept;
                AnyComponent& operator=(AnyComponent&& other) noexcept;

                void swap(AnyComponent& other) noexcept;
                friend void swap(AnyComponent& a, AnyComponent& b) noexcept { a.swap(b); }

                void DestroyObject();
            private:
                template <cDerivedComponent T> AnyComponent(T* component, ComponentAllocator& alloc);

                Component* m_pComponent;
                std::reference_wrapper<ComponentAllocator> m_Alloc;
            };
        public:
            explicit ComponentHandler(SingleLinkAllocator& alloc);
            ~ComponentHandler() { Clear(); }
            ComponentHandler(const ComponentHandler& other) = delete;
            ComponentHandler(ComponentHandler&& other) noexcept = delete;
            ComponentHandler& operator=(const ComponentHandler& other) = delete;
            ComponentHandler& operator=(ComponentHandler&& other) noexcept = delete;

            template <cDerivedComponent T, typename ...Args> T* AddComponent(Args&& ...args);
            void RemoveComponent(const Component* pCompToRemove);
            template <template<typename> typename Container>
            void RemoveComponents(const Container<Component*>& pCompsToRemove);
            template <cDerivedComponent T> T* GetComponent(std::size_t vecIndex);

            void InitComponents() const;
            void StartComponents() const;
            void HandleCollision() const;

            void Clear();

        private:
            bool TryRemoveCollider(const void* pComponentAddress);
            SingleLinkAllocator& m_rAlloc;
            std::vector<AnyComponent> m_Components{};
            std::vector<Collider*> m_pColliderComps{};
            std::unordered_map<std::type_index, ComponentAllocator> m_Allocs{};
        };

    public:

        static constexpr std::size_t DEFAULT_MAX_GAME_OBJECTS = 100;
        static constexpr std::size_t DEFAULT_POOL_SIZE = 50'000'000;

        explicit Scene(std::size_t maxGameObjects):
            Scene{maxGameObjects, DEFAULT_POOL_SIZE, false}
        {}
        explicit Scene(std::size_t poolSize, bool allowLargerSize):
            Scene{DEFAULT_MAX_GAME_OBJECTS, poolSize, allowLargerSize}
        {}
        explicit Scene(std::size_t maxGameObjects, std::size_t poolSize, bool allowLargerPoolSize):
            m_MemoryPool{poolSize, allowLargerPoolSize},
            m_GameObjectHandler{m_MemoryPool, maxGameObjects}
        {}
        Scene():
            m_MemoryPool{DEFAULT_POOL_SIZE},
            m_GameObjectHandler{m_MemoryPool, DEFAULT_MAX_GAME_OBJECTS}
        {}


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

    protected:

        GameObject& AddGameObject();

    private:

        template <cDerivedComponent T, typename ...Args> T* AddComponent(Args&& ...args);
        void RemoveComponent(const Component* pCompToRemove);

        template <template<typename> typename Container>
        void RemoveComponents(const Container<Component*>& pCompsToRemove);

        GameObject& ConsumeGameObject(GameObject&& gameObject);

        bool m_DrawGizmos{true};
        bool m_IsBeingDestroyed{false};
        SingleLinkAllocator m_MemoryPool;

        GameObjectHandler m_GameObjectHandler;
        ComponentHandler m_ComponentHandler{m_MemoryPool};
    };


    // ---------------------------------------------------------------------------------------------------------------
    // TEMPLATED DEFINITONS

    // AnyComponent
    template <cDerivedComponent T, typename ... Args>
    Scene::ComponentHandler::AnyComponent Scene::ComponentHandler::AnyComponent::make_component(ComponentAllocator& alloc, Args&& ... args)
    {
        return AnyComponent{new (alloc) T{std::forward<Args>(args)...}, alloc};
    }
    template <cDerivedComponent T>
    T* Scene::ComponentHandler::AnyComponent::Get() const
    {
        assert((m_pComponent && "Trying to get a destroyed component"));

        if (auto p = dynamic_cast<T*>(m_pComponent); p != nullptr)
            return p;

        throw std::bad_typeid();
    }
    template <cDerivedComponent T>
    Scene::ComponentHandler::AnyComponent::AnyComponent(T* component, ComponentAllocator& alloc):
            m_pComponent{component},
            m_Alloc{alloc}
    {}

    // ComponentHandler
    template <cDerivedComponent T, typename ... Args>
    T* Scene::ComponentHandler::AddComponent(Args&& ... args)
    {
        const auto& typeID = typeid(T);
        if (!m_Allocs.contains(typeID))
        {
            auto [it, succeeded] = m_Allocs.try_emplace(typeID, std::type_identity<T>{}, m_rAlloc);
            if (!succeeded) throw std::runtime_error{std::format("Couldn't add typeID '{}'.", typeID.name())};
        }

        m_Components.emplace_back(AnyComponent::make_component<T>(m_Allocs.at(typeID),std::forward<Args>(args)...));
        auto typeComp = m_Components.back().Get<T>();
        auto compIndex = m_Components.size() - 1;
        typeComp->SetBufferIndex(BufferOwnerKey{}, compIndex);

        if constexpr (std::derived_from<T, Collider>)
            m_pColliderComps.emplace_back(typeComp);

        return typeComp;
    }
    template <template <typename> class Container>
    void Scene::ComponentHandler::RemoveComponents(const Container<Component*>& pCompsToRemove)
    {
        if (pCompsToRemove.empty()) return;

        // Destroy Component Objects
        for (Component* pCompToRemove : pCompsToRemove)
            m_Components.at(pCompToRemove->GetBufferIndex()).DestroyObject();

        // Erase AnyComponent-objects holding the destroyed components
        std::size_t firstRemovedIndex{std::numeric_limits<std::size_t>::max()};
        std::erase_if(m_Components, [this, &firstRemovedIndex, i = 0](const AnyComponent& anyComp) mutable
        {
            const auto basePointer = anyComp.GetBasePointer();
            const bool remove = basePointer == nullptr;

            if (remove)
            {
                TryRemoveCollider(basePointer);
                if (i < firstRemovedIndex) firstRemovedIndex = i;
            }

            ++i;
            return remove;
        });

        // Update indices of the remaining components (starting from the first removed one)
        std::ranges::for_each(m_Components | std::views::drop(firstRemovedIndex),
            [i = firstRemovedIndex](const AnyComponent& anyComp) mutable
            {
                anyComp.GetBasePointer()->SetBufferIndex(BufferOwnerKey{}, i);
                ++i;
            });
    }
    template <cDerivedComponent T>
    T* Scene::ComponentHandler::GetComponent(std::size_t vecIndex)
    {
        return m_Components.at(vecIndex).Get<T>();
    }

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
