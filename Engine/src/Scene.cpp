#include "JelA/Scene.h"

#include <execution>

#include "JelA/Engine.h"
#include "JelA/GameObject.h"
#include "JelA/Components/Transform.h"

namespace jela
{
    Scene::Scene(std::size_t maxGameObjects, std::size_t poolSize, bool allowLargerPoolSize):
        m_MemoryPool{poolSize, allowLargerPoolSize},
        m_GameObjectHandler{m_MemoryPool, maxGameObjects}
    {
    }
    Scene::~Scene()
    {
        m_IsBeingDestroyed = true;

        m_PhysicsHandler.Clear();
        m_ComponentHandler.Clear();
        m_GameObjectHandler.Clear();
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

        m_PhysicsHandler.HandleCollision();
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
    void Scene::RemoveComponent(const Component* pCompToRemove)
    {
        m_ComponentHandler.RemoveComponent(pCompToRemove);
    }
    GameObject& Scene::ConsumeGameObject(GameObject&& gameObject)
    {
        if (gameObject.IsPartOfScene()) throw std::runtime_error("Cannot consume game object, bacause its already part of a scene!");
        return std::forward<GameObject&>(m_GameObjectHandler.ConsumeGameObject(std::move(gameObject)));
    }
    void Scene::RegisterCollider(Collider* pCollider)
    {
        if (m_IsBeingDestroyed) return;
        m_PhysicsHandler.RegisterCollider(pCollider);
    }
    void Scene::UnregisterCollider(Collider* pCollider)
    {
        if (m_IsBeingDestroyed) return;
        m_PhysicsHandler.UnregisterCollider(pCollider);
    }
    void Scene::GameObjectDoor::RemoveComponent(Scene* pScene, const Component* pCompToRemove)
    {
        return pScene->RemoveComponent(pCompToRemove);
    }
    GameObject& Scene::GameObjectDoor::ConsumeGameObject(Scene* pScene, GameObject&& gameObject)
    {
        return pScene->ConsumeGameObject(std::forward<GameObject&&>(gameObject));
    }
    void Scene::ColliderDoor::RegisterCollider(Scene* pScene, Collider* pCollider)
    {
        pScene->RegisterCollider(pCollider);
    }
    void Scene::ColliderDoor::UnregisterCollider(Scene* pScene, Collider* pCollider)
    {
        pScene->UnregisterCollider(pCollider);
    }
}
