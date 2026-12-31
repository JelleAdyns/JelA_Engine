#include "JelA/Components/Collision/AxisAlignedBoxCollider.h"

#include "JelA/Engine.h"

namespace jela
{
    AxisAlignedBoxCollider::AxisAlignedBoxCollider():
        AxisAlignedBoxCollider{50, 50}
    {}
    AxisAlignedBoxCollider::AxisAlignedBoxCollider(float width, float height):
        AxisAlignedBoxCollider{{}, width, height}
    {}
    AxisAlignedBoxCollider::AxisAlignedBoxCollider(const Vector2f& offset, float width, float height):
        Collider{offset, this},
        m_Width{width},
        m_Height{height}
    {}
    void AxisAlignedBoxCollider::DrawWorldGizmos()
    {
        if (m_Fill) ENGINE.RenderMngr()->FillRectangle(GetWorldRect());
        else ENGINE.RenderMngr()->DrawRectangle(GetWorldRect());
        Collider::DrawWorldGizmos();
    }
    void AxisAlignedBoxCollider::SetWidth(float width)
    {
        m_Width = width;
    }
    void AxisAlignedBoxCollider::SetHeight(float height)
    {
        m_Height = height;
    }

    Rectf AxisAlignedBoxCollider::GetRect() const
    {
        const auto& offset = GetOffset();
        return {- m_Width/2 + offset.x, - m_Height/2 + offset.y, m_Width, m_Height};
    }
    Rectf AxisAlignedBoxCollider::GetWorldRect() const
    {
        const auto rect = GetRect();

        const auto& worldTransform = GetOwner()->Transform()->WorldTransform();
        const auto worldScale = GetOwner()->Transform()->WorldScale();
        return Rectf{worldTransform.TransformPoint(rect.Pos()), m_Width * worldScale.x, m_Height * worldScale.y};
    }
    bool AxisAlignedBoxCollider::CheckCollision(const CircleCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    bool AxisAlignedBoxCollider::CheckCollision(const BoxCollider* pCollider)
    {
        return Collider::CheckCollision(pCollider, this);
    }
    bool AxisAlignedBoxCollider::CheckCollision(const AxisAlignedBoxCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    void AxisAlignedBoxCollider::ResolveCollision(const AxisAlignedBoxCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
    void AxisAlignedBoxCollider::ResolveCollision(const CircleCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
    void AxisAlignedBoxCollider::ResolveCollision(const BoxCollider* pCollider)
    {
        Collider::ResolveCollision(pCollider, this);
    }
}
