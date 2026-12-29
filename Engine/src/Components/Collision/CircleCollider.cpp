#include "JelA/Components/Collision/CircleCollider.h"

#include "JelA/Engine.h"
#include "JelA/Utils.h"
#include "JelA/Components/Collision/AxisAlignedBoxCollider.h"

namespace jela
{
    CircleCollider::CircleCollider():
        Collider{this}
    {}
    CircleCollider::CircleCollider(Vector2f centerOffset, float radius):
        Collider{centerOffset, this},
        m_Radius{radius}
    {}
    CircleCollider::CircleCollider(float radius):
        CircleCollider{Vector2f{}, radius}
    {}
    void CircleCollider::DrawGizmos()
    {
        ENGINE.RenderMngr()->DrawCircle(GetCircle());
    }
    bool CircleCollider::CheckCollision(const AxisAlignedBoxCollider* pCollider)
    {
        return Collider::CheckCollision(pCollider, this);
    }
    bool CircleCollider::CheckCollision(const CircleCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    void CircleCollider::ResolveCollision(const AxisAlignedBoxCollider* pCollider)
    {
        Collider::ResolveCollision(pCollider, this);
    }
    void CircleCollider::ResolveCollision(const CircleCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
    void CircleCollider::SetRadius(float radius)
    {
        m_Radius = radius;
    }
    Circlef CircleCollider::GetCircle() const
    {
        return {GetOffset(), m_Radius};
    }
    Circlef CircleCollider::GetWorldCircle() const
    {
        const auto& worldTransform = GetOwner()->Transform()->WorldTransform();
        return Circlef{ worldTransform.TransformPoint(GetOffset()), m_Radius };
    }
}
