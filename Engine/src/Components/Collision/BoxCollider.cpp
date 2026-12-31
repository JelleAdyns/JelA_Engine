#include "JelA/Components/Collision/BoxCollider.h"

#include "JelA/Engine.h"

namespace jela
{
    BoxCollider::BoxCollider():
           BoxCollider{50, 50}
    {}
    BoxCollider::BoxCollider(float width, float height):
        BoxCollider{{}, width, height}
    {}
    BoxCollider::BoxCollider(const Vector2f& offset, float width, float height):
        Collider{offset, this},
        m_Width{width},
        m_Height{height}
    {}

    void BoxCollider::DrawWorldGizmos()
    {
        const auto r = ENGINE.RenderMngr();

        const auto [bottomLeft, topLeft, bottomRight, topRight] = GetWorldBox();
        r->DrawLine(bottomLeft, topLeft);
        r->DrawLine(topLeft, topRight);
        r->DrawLine(topRight, bottomRight);
        r->DrawLine(bottomRight, bottomLeft);
        if (m_Fill)
        {
            r->DrawLine(bottomRight, topLeft);
            r->DrawLine(topRight, bottomLeft);
        }
        Collider::DrawWorldGizmos();
    }
    void BoxCollider::SetWidth(float width)
    {
        m_Width = width;
    }
    void BoxCollider::SetHeight(float height)
    {
        m_Height = height;
    }
    Rectf BoxCollider::GetRect() const
    {
        const auto& offset = GetOffset();
        return {- m_Width/2 + offset.x, - m_Height/2 + offset.y, m_Width, m_Height};
    }
    BoxCollider::Box BoxCollider::GetWorldBox() const
    {
        const auto rect = GetRect();
        const auto& worldTransform = GetOwner()->Transform()->WorldTransform();

        return Box {
            .bottomLeft = worldTransform.TransformPoint(rect.BottomLeft()),
            .topLeft = worldTransform.TransformPoint(rect.TopLeft()),
            .bottomRight = worldTransform.TransformPoint(rect.BottomRight()),
            .topRight = worldTransform.TransformPoint(rect.TopRight())
        };

    }
    bool BoxCollider::CheckCollision(const AxisAlignedBoxCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    bool BoxCollider::CheckCollision(const BoxCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    bool BoxCollider::CheckCollision(const CircleCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    void BoxCollider::ResolveCollision(const AxisAlignedBoxCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
    void BoxCollider::ResolveCollision(const BoxCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
    void BoxCollider::ResolveCollision(const CircleCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
} // jela