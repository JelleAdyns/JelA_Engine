#include "JelA/GameObject.h"

#include "JelA/Components/Transform.h"
#include "JelA/Components/Renderers/Renderer.h"
#include "JelA/Scene.h"
#include "JelA/Engine.h"

namespace jela
{
    GameObject& GameObject::Create(Scene& scene)
    {
        auto& obj = Scene::GameObjectDoor::ConsumeGameObject(&scene, std::move(GameObject{scene}));
        obj.m_IsPartOfScene = true;
        return obj;
    }
    void GameObject::DrawGizmos()
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->DrawGizmos();
    }
    void GameObject::DrawWorldGizmos()
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->DrawWorldGizmos();
    }
    void GameObject::BeforeDraw() const
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->BeforeDraw();
    }
    void GameObject::Draw() const
    {
        if (m_pRenderer) m_pRenderer->Draw();
    }
    void GameObject::FixedUpdate()
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->FixedUpdate();
    }
    void GameObject::Update()
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->Update();
    }
    void GameObject::MarkDead()
    {
        m_IsDead = true;
        if(m_pParent != nullptr) SetParent(nullptr, true);

        std::ranges::for_each(m_pChildren, [&](GameObject* pChild)
            {
                pChild->MarkDead();
            });
    }
    void GameObject::SetParent(GameObject& pParent, bool keepWorldPosition)
    {
        SetParent(&pParent, keepWorldPosition);
    }
    void GameObject::SetParent(GameObject* pParent, bool keepWorldPosition)
    {
        if (pParent == m_pParent || pParent == this || IsChild(pParent))
            throw std::invalid_argument("Trying to set an invalid parent!");

        const auto t = m_pTransform;

        if (pParent == nullptr) t->SetLocalPos(t->WorldPosition());
        else if (keepWorldPosition) t->SetLocalPos(t->WorldPosition() - pParent->m_pTransform->WorldPosition());
        else t->SetTransformDirty();

        if (m_pParent != nullptr) std::erase(m_pParent->m_pChildren, this);
        m_pParent = pParent;
        if (m_pParent != nullptr) m_pParent->m_pChildren.emplace_back(this);
    }
    bool GameObject::IsChild(const GameObject& pGameObject) const
    {
        return IsChild(&pGameObject);
    }
    bool GameObject::IsChild(const GameObject* pGameObject) const
    {
        if (pGameObject == nullptr || pGameObject == m_pParent || pGameObject == this)
            return false;

        return std::ranges::find(m_pChildren, pGameObject) != m_pChildren.end();
    }
    GameObject::GameObject(Scene& scene):
        m_pScene{&scene},
        m_TransformTypeID{typeid(jela::Transform)},
        m_RendererTypeID{typeid(Renderer)}
    {
        AddComponent<jela::Transform>();
    }
    GameObject::~GameObject()
    {
        if (m_IsPartOfScene && !m_pScene->IsBeingDestroyed())
            Scene::GameObjectDoor::RemoveComponents<std::vector>(m_pScene, m_Components | std::views::values | std::ranges::to<std::vector>());
        m_Components.clear();
    }
    GameObject::GameObject(GameObject&& other) noexcept:
        m_IsPartOfScene{std::exchange(other.m_IsPartOfScene, false)},
        m_IsDead{std::exchange(other.m_IsDead, false)},
        m_pScene{std::exchange(other.m_pScene, nullptr)},
        m_pParent{std::exchange(other.m_pParent, nullptr)},
        m_pChildren{std::exchange(other.m_pChildren, {})},
        m_Components{std::exchange(other.m_Components, {})},
        m_TransformTypeID{std::exchange(other.m_TransformTypeID, typeid(jela::Transform))},
        m_pTransform{std::exchange(other.m_pTransform, nullptr)},
        m_RendererTypeID{std::exchange(other.m_RendererTypeID, typeid(jela::Renderer))},
        m_pRenderer{std::exchange(other.m_pRenderer, nullptr)}
    {
        if (m_pParent)
        {
            if (const auto it = std::ranges::find(m_pParent->m_pChildren, &other);
                it != m_pParent->m_pChildren.cend())
                (*it) = this;

            OutputDebugString(_T("GamObject object had a parent, but wasn't found amongst its children!"));
        }
        std::ranges::for_each(m_Components | std::views::values, [pOwner = this](Component* component)
        {
            component->SetOwner(ComponentOwnerKey{}, pOwner);
        });
    }
}
