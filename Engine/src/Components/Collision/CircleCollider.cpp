#include "JelA/Components/Collision/CircleCollider.h"

#include "JelA/Engine.h"

namespace jela
{
    CircleCollider::CircleCollider():
        Collider{this}
    {}
    CircleCollider::CircleCollider(Vector2f centerOffset, float radius):
        Collider{this},
        m_Circle{centerOffset, radius}
    {}
    CircleCollider::CircleCollider(float radius):
        CircleCollider{Vector2f{}, radius}
    {}
    void CircleCollider::DrawGizmos()
    {
        ENGINE.RenderMngr()->DrawCircle(m_Circle);
    }
    bool CircleCollider::CheckCollision(RectangleCollider*)
    {

        return false;
    }
    bool CircleCollider::CheckCollision(CircleCollider* pCollider)
    {
        const auto thisPos = GetWorldPos();
        const auto pos = pCollider->GetWorldPos();
        const auto sqDist = (thisPos - pos).SquaredLength();
        const auto radiusDist = pCollider->m_Circle.rad + m_Circle.rad;

        return (sqDist < radiusDist * radiusDist);
    }
    void CircleCollider::ResolveCollision(RectangleCollider*)
    {

    }
    void CircleCollider::ResolveCollision(CircleCollider* pCollider)
    {
        const auto thisPos = GetWorldPos();
        const auto pos = pCollider->GetWorldPos();
        auto direction = thisPos - pos;
        const auto dist = (direction).Length();
        const auto radiusDist = pCollider->m_Circle.rad + m_Circle.rad;

        const auto penetration = radiusDist - dist;
        const auto separation = penetration / 2;

        const auto scale = 1/dist;
        direction.Scale(scale, scale); // workaround for 'Normalize', so we don't call expensive 'Length' twice.

        const auto thisTransform = GetOwner()->Transform();
        thisTransform->SetWorldPos(thisTransform->WorldPosition() + direction * separation);

        const auto otherTransform = pCollider->GetOwner()->Transform();
        otherTransform->SetWorldPos(otherTransform->WorldPosition() + (-direction) * separation);
    }
    void CircleCollider::SetOffset(Vector2f centerOffset)
    {
        m_Circle.center = centerOffset;
    }
    void CircleCollider::SetRadius(float radius)
    {
        m_Circle.rad = radius;
    }
    Circlef CircleCollider::GetCircle() const
    {
        return m_Circle;
    }
    Point2f CircleCollider::GetWorldPos() const
    {
        const auto& worldTransform = GetOwner()->Transform()->WorldTransform();
        return worldTransform.TransformPoint(m_Circle.center);
    }
}
