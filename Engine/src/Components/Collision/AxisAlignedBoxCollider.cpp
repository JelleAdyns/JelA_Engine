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
    void AxisAlignedBoxCollider::DrawGizmos()
    {
        ENGINE.RenderMngr()->DrawRectangle(GetRect());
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
        return {- m_Width/2, - m_Height/2, m_Width, m_Height};
    }
    Rectf AxisAlignedBoxCollider::GetWorldRect() const
    {
        const auto rect = GetRect();
        const auto& worldTransform = GetOwner()->Transform()->WorldTransform();
        const auto transformedPos = worldTransform.TransformPoint(
            (USE_MATHEMATICAL_COORDINATESYSTEM ? rect.BottomLeft() : rect.TopLeft()) + GetOffset()
            );
        return Rectf{transformedPos, m_Width, m_Height};
    }
    bool AxisAlignedBoxCollider::CheckCollision(const CircleCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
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
}
