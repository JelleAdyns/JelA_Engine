#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H
#include <complex>
#include <stdexcept>
#include <typeindex>
#include <unordered_map>
#include "Components/Component.h"
#include "Scene.h"

namespace jela
{
    class Renderer;
    class Transform;

    template <typename T>
    concept cDerivedRenderer = std::is_base_of_v<Renderer, T> && !std::is_same_v<Renderer,T>;
    template <typename T>
    concept cIsTransform = std::is_base_of_v<Transform, T> || std::is_same_v<Transform,T>;

    class GameObject final
    {
    public:

        static GameObject& Create(Scene& scene);

        ~GameObject();

        // disable copying because it would mean creating new components
        GameObject(const GameObject& other) = delete;
        GameObject& operator=(const GameObject& other) = delete;

        GameObject(GameObject&& other) noexcept; // Defined
        GameObject& operator=(GameObject&& other) noexcept = delete;

        template <cDerivedComponent T, typename ...Args>
        T* AddComponent(Args&&... args)
        {
            if (const auto& typeID = typeid(T);
                !HasComponent(typeID))
            {
                T* pComp = Scene::GameObjectDoor::AddComponent<T>(m_pScene, std::forward<Args>(args)...);
                pComp->SetOwner(ComponentOwnerKey{}, this);

                if constexpr (cDerivedRenderer<T>)
                {
                    if (m_pRenderer) RemoveComponent(m_RendererTypeID);

                    m_RendererTypeID = typeid(T);
                    m_pRenderer = pComp;
                }
                if constexpr (cIsTransform<T>)
                {
                    if (m_pTransform) RemoveComponent(m_TransformTypeID);

                    m_TransformTypeID = typeid(T);
                    m_pTransform = pComp;
                }

                m_Components[typeID] = pComp;

                return pComp;
            }

            throw std::runtime_error("Object already owns a reference to an instance of the passed component type." );
        }

        template <cDerivedComponent T>
        void RemoveComponent() { RemoveComponent(typeid(T));}

        void RemoveComponent(const std::type_index& typeID)
        {
            if (HasComponent(typeID))
            {
                const auto pComp = m_Components.at(typeID);
                Scene::GameObjectDoor::RemoveComponent(m_pScene, pComp);
                m_Components.erase(typeID);
            }
        }

        template <cDerivedComponent T>
        T* GetComponent() const
        {
            if constexpr (cIsTransform<T>)
            {
                if constexpr (!std::derived_from<T, jela::Transform>)
                    return m_pTransform;
                return CastComponent<T>(m_pTransform);
            }
            else if constexpr (cDerivedRenderer<T>)
            {
                return CastComponent<T>(m_pRenderer);
            }
            else
            {
                if (const auto& typeID = typeid(T);
                    HasComponent(typeID))
                {
                    return CastComponent<T>(m_Components.at(typeID));
                }
                return nullptr;
            }
        }

        template <cDerivedComponent T>
        bool HasComponent() const { return HasComponent(typeid(T)); }
        bool HasComponent(const std::type_index& typeID) const { return m_Components.contains(typeID); }

        void DrawGizmos();
        void DrawWorldGizmos();
        void BeforeDraw() const;
        void Draw() const;
        void FixedUpdate();
        void Update();
        void OnCollisionStart(Collider*);
        void OnCollision(Collider*);
        void OnCollisionEnd(Collider*);
        void OnTriggerStart(Collider*);
        void OnTrigger(Collider*);
        void OnTriggerEnd(Collider*);

        void MarkDead();
        bool IsDead() const { return m_IsDead; }

        Transform* Transform() const { return m_pTransform; }

        const std::vector<GameObject*>& Children() const { return m_pChildren; }
        GameObject* Parent() const { return m_pParent; }

        void SetParent(GameObject& pNewParent, bool keepWorldPosition);
        void SetParent(GameObject* pNewParent, bool keepWorldPosition);
        void SetParent(std::nullptr_t pNewParent);
        bool IsChild(const GameObject& pGameObject) const;
        bool IsChild(const GameObject* pGameObject) const;

        bool IsPartOfScene() const { return m_IsPartOfScene; }
        Scene* OwnerScene() const { return m_pScene; }
    private:
        explicit GameObject(Scene& scene);
        template <cDerivedComponent T>
        T* CastComponent(Component* pCompTocast) const
        {
            if (!pCompTocast) return nullptr;

            auto p = dynamic_cast<T*>(pCompTocast);
            if (p == nullptr) throw std::bad_typeid();

            return p;
        }
        void MarkDead(bool isRootOfTheDead);
        void SetParent(std::nullptr_t pNewParent, bool eraseFromParentsChildren);
        void RemoveFromCurrentParent();

        bool m_IsPartOfScene{false};
        bool m_IsDead{false};
        Scene* m_pScene;

        // Tree
        GameObject* m_pParent{};
        std::vector<GameObject*> m_pChildren{};

        // Components
        std::unordered_map<std::type_index, Component*> m_Components{};
        std::type_index m_TransformTypeID;
        jela::Transform* m_pTransform{nullptr};
        std::type_index m_RendererTypeID;
        Renderer* m_pRenderer{nullptr};

    };
}

#endif //GAMEOBJECT_H
