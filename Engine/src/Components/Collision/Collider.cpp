#include "JelA/Components/Collision/Collider.h"
#include "JelA/Components/Collision/CircleCollider.h"
#include "JelA/Components/Collision/RectangleCollider.h"

namespace jela
{
    Collider::Collider(ColliderVariant&& pCollider):
        m_pCollider{std::forward<ColliderVariant&&>(pCollider)}
    {
    }
    Collider::~Collider()
    {
        Scene::ColliderDoor::UnregisterCollider(GetOwner()->OwnerScene(),this);
    }
    void Collider::Init()
    {
        Scene::ColliderDoor::RegisterCollider(GetOwner()->OwnerScene(),this);
    }
    void Collider::OnTriggerStart()
    {
        m_IsColliding = true;
    }
    void Collider::OnTrigger()
    {
        m_IsColliding = true;
    }
    void Collider::OnTriggerEnd()
    {
        m_IsColliding = false;
    }
    void Collider::OnCollisionStart()
    {
        m_IsColliding = true;
    }
    void Collider::OnCollision()
    {
        m_IsColliding = true;
    }
    void Collider::OnCollisionEnd()
    {
        m_IsColliding = false;
    }
    bool Collider::CheckCollision(const SpecificColliderPtr& pCollider)
    {
        bool collided = false;
        auto l = [this, &collided]<cDerivedComponentPointer T>(const T pCol){ collided = this->CheckCollision(pCol);};
        InvokeColliderFunction(l, pCollider, ColliderPtrTypes{});
        return collided;
    }
    void Collider::ResolveCollision(const SpecificColliderPtr& pCollider)
    {
        auto l = [this]<cDerivedComponentPointer T>(const T pCol){ this->ResolveCollision(pCol);};
        InvokeColliderFunction(l, pCollider, ColliderPtrTypes{});
    }
    void Collider::HandleCollisionResult(bool collided)
    {
        if (collided)
        {
            if (m_IsTrigger)
            {
                if (m_IsColliding) GetOwner()->OnTrigger();
                else               GetOwner()->OnTriggerStart();
            }
            else
            {
                if (m_IsColliding) GetOwner()->OnCollision();
                else               GetOwner()->OnCollisionStart();
            }
        }
        else
        {
            if (m_IsColliding)
            {
                if (m_IsTrigger) GetOwner()->OnTriggerEnd();
                else             GetOwner()->OnCollisionEnd();
            }
        }
    }
    void Collider::SetIsTrigger(bool isTrigger)
    {
        m_IsTrigger = isTrigger;
    }
    void Collider::ToggleIsTrigger()
    {
        m_IsTrigger = !m_IsTrigger;
    }
    bool Collider::IsTrigger() const
    {
        return m_IsTrigger;
    }
    const Collider::SpecificColliderPtr& Collider::GetSpecificCollider() const
    {
        return m_pCollider;
    }
}
