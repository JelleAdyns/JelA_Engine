#include "JelA/Scene.h"

#include <execution>

#include "JelA/Engine.h"
#include "JelA/GameObject.h"
#include "JelA/Components/Transform.h"
#include "JelA/Utils.h"

namespace jela
{
    Scene::~Scene()
    {
        m_IsBeingDestroyed = true;
        m_GameObjectHandler.Clear();
        m_ComponentHandler.Clear();
    }
    void Scene::Init() const
    {
        m_ComponentHandler.InitComponents();
    }
    void Scene::Start() const
    {
        m_ComponentHandler.StartComponents();
    }
    void Scene::Draw() const
    {
        const auto& objs = m_GameObjectHandler.GameObjects();
        const auto r = ENGINE.RenderMngr();

        for (const auto & obj : objs)
            obj->BeforeDraw();

        for (const auto & obj : objs)
        {
            const auto t = obj->Transform();
            r->PushTransform();
            r->ApplyMatrix(t->WorldTransform());
            obj->Draw();
#ifndef NDEBUG
            if (m_DrawGizmos) obj->DrawGizmos();
#endif
            r->PopTransform();
#ifndef NDEBUG
            if (m_DrawGizmos) obj->DrawWorldGizmos();
#endif
        }
    }
    void Scene::FixedUpdate()
    {
        for (const auto& objs = m_GameObjectHandler.GameObjects();
            GameObject* obj : objs)
            obj->FixedUpdate();
    }
    void Scene::Update()
    {
        for (const auto& objs = m_GameObjectHandler.GameObjects();
            GameObject* obj : objs)
            obj->Update();

        m_GameObjectHandler.RemoveDead();
    }
    GameObject& Scene::AddGameObject()
    {
        return GameObject::Create(*this);
    }
    GameObject& Scene::ConsumeGameObject(GameObject&& gameObject)
    {
        if (gameObject.IsPartOfScene()) throw std::runtime_error("Cannot consume game object, bacause its already part of a scene!");
        return std::forward<GameObject&>(m_GameObjectHandler.ConsumeGameObject(std::move(gameObject)));
    }
    void Scene::RemoveComponent(const Component* pCompToRemove)
    {
        m_ComponentHandler.RemoveComponent(pCompToRemove);
    }

    void Scene::GameObjectDoor::RemoveComponent(Scene* pScene, const Component* pCompToRemove)
    {
        return pScene->RemoveComponent(pCompToRemove);
    }
    GameObject& Scene::GameObjectDoor::ConsumeGameObject(Scene* pScene, GameObject&& gameObject)
    {
        return pScene->ConsumeGameObject(std::forward<GameObject&&>(gameObject));
    }

    Scene::GameObjectHandler::GameObjectHandler(SingleLinkAllocator& alloc, std::size_t maxObjects):
        m_GameObjectAlloc{std::type_identity<GameObject>{}, maxObjects, alloc}
    {}
    GameObject& Scene::GameObjectHandler::ConsumeGameObject(GameObject&& gameObject)
    {
        auto* p = static_cast<GameObject*>(m_GameObjectAlloc.Acquire(sizeof(GameObject)));
        p = new (p) GameObject{std::move(gameObject)};
        return *(m_pGameObjects.emplace_back(p));
    }
    void Scene::GameObjectHandler::RemoveDead()
    {
        std::ranges::for_each(m_pGameObjects, [this](GameObject*& pGameObject)
        {
            if (pGameObject && pGameObject->IsDead())
            {
                DestroyGameObject(pGameObject);
                pGameObject = nullptr;
            }
        });

        std::erase(m_pGameObjects, nullptr);
    }
    void Scene::GameObjectHandler::Clear()
    {
        for (const auto pObject : m_pGameObjects)
            DestroyGameObject(pObject);

        m_pGameObjects.clear();
    }
    void Scene::GameObjectHandler::DestroyGameObject(GameObject* pGameObject)
    {
        if (!pGameObject) return;
        std::destroy_at(pGameObject);
        operator delete(pGameObject, m_GameObjectAlloc);
    }

    Component* Scene::ComponentHandler::AnyComponent::GetBasePointer() const
    {
        return m_pComponent;
    }
    Scene::ComponentHandler::AnyComponent::~AnyComponent()
    {
        DestroyObject();
    }
    Scene::ComponentHandler::AnyComponent::AnyComponent(AnyComponent&& other) noexcept:
        m_pComponent{std::exchange(other.m_pComponent, nullptr)},
        m_Alloc{other.m_Alloc}
    {}
    Scene::ComponentHandler::AnyComponent& Scene::ComponentHandler::AnyComponent::operator=(AnyComponent&& other) noexcept
    {
        AnyComponent{std::move(other)}.swap(*this);
        return *this;
    }
    void Scene::ComponentHandler::AnyComponent::swap(AnyComponent& other) noexcept
    {
        std::swap(m_pComponent, other.m_pComponent);
        std::swap(m_Alloc, other.m_Alloc);
    }
    void Scene::ComponentHandler::AnyComponent::DestroyObject()
    {
        if (m_pComponent)
        {
            std::destroy_at(m_pComponent);
            operator delete(m_pComponent, m_Alloc);
            m_pComponent = nullptr;
        }
    }
    Scene::ComponentHandler::ComponentHandler(SingleLinkAllocator& alloc):
        m_rAlloc{alloc}
    {}
    void Scene::ComponentHandler::RemoveComponent(const Component* pCompToRemove)
    {
        auto index = pCompToRemove->GetBufferIndex();
        utils::SwapEraseOnVector(m_Components, index);
        if (m_Components.empty()) return;
        if (index == m_Components.size()) --index;
        m_Components.at(index).GetBasePointer()->SetBufferIndex(BufferOwnerKey{}, index);
    }
    void Scene::ComponentHandler::InitComponents() const
    {
        std::ranges::for_each(m_Components,
            [](const AnyComponent& pComp)
            {
                pComp.GetBasePointer()->Init();
            });
    }
    void Scene::ComponentHandler::StartComponents() const
    {
        std::ranges::for_each(m_Components,
             [](const AnyComponent& pComp)
             {
                 pComp.GetBasePointer()->Start();
             });
    }
    void Scene::ComponentHandler::Clear()
    {
        // First destroy the components, then the allocators.
        m_Components.clear();
        m_Allocs.clear();
    }
}
