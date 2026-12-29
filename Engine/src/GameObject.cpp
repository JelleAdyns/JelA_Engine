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
    void GameObject::OnCollisionStart(Collider* pCollider)
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->OnCollisionStart(pCollider);
    }
    void GameObject::OnCollision(Collider* pCollider)
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->OnCollision(pCollider);
    }
    void GameObject::OnCollisionEnd(Collider* pCollider)
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->OnCollisionEnd(pCollider);
    }
    void GameObject::OnTriggerStart(Collider* pCollider)
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->OnTriggerStart(pCollider);
    }
    void GameObject::OnTrigger(Collider* pCollider)
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->OnTrigger(pCollider);
    }
    void GameObject::OnTriggerEnd(Collider* pCollider)
    {
        for (Component* pComp : m_Components | std::views::values)
            pComp->OnTriggerEnd(pCollider);
    }

    void GameObject::MarkDead()
    {
        MarkDead(true);
    }
    void GameObject::SetParent(GameObject& pNewParent, bool keepWorldPosition)
    {
        SetParent(&pNewParent, keepWorldPosition);
    }
    void GameObject::SetParent(GameObject* pNewParent, bool keepWorldPosition)
    {
        if (pNewParent == nullptr) return SetParent(nullptr);

        if (pNewParent == m_pParent || pNewParent == this || IsChild(pNewParent))
            throw std::invalid_argument("Trying to set an invalid parent!");

        const auto t = m_pTransform;
        if (keepWorldPosition) t->SetLocalPos(t->WorldPosition() - pNewParent->m_pTransform->WorldPosition());
        else t->SetTransformDirty();

        RemoveFromCurrentParent();
        m_pParent = pNewParent;

        if (m_pParent != nullptr) m_pParent->m_pChildren.emplace_back(this);
    }
    void GameObject::SetParent(std::nullptr_t)
    {
        SetParent(nullptr, true);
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
    void GameObject::MarkDead(bool isRootOfTheDead)
    {
        m_IsDead = true;

        // Only the root should erase itself from its parents children,
        SetParent(nullptr, isRootOfTheDead);

        // otherwise the 'm_pChildren' vector changes in size while we're iterating over it, causing UB.
        std::ranges::for_each(m_pChildren, [](GameObject* pChild){ pChild->MarkDead(false); });

        // So, we erase the children AFTER iterating over them.
        m_pChildren.clear();
    }
    void GameObject::SetParent(std::nullptr_t, bool eraseFromParentsChildren)
    {
        if (m_pParent == nullptr) return;

        m_pTransform->SetLocalPos(m_pTransform->WorldPosition());

        if (eraseFromParentsChildren) RemoveFromCurrentParent();
        m_pParent = nullptr;
    }
    void GameObject::RemoveFromCurrentParent()
    {
        if (!m_pParent) return;

        auto& children = m_pParent->m_pChildren;
        if (const auto it = std::ranges::find(children, this);
            it != children.cend())
            children.erase(it);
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

            OutputDebugString(_T("GameObject object had a parent, but wasn't found amongst its children!"));
        }
        std::ranges::for_each(m_Components | std::views::values, [pOwner = this](Component* component)
        {
            component->SetOwner(ComponentOwnerKey{}, pOwner);
        });
    }
}
