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
        m_Rect{- width/2, - height/2, width, height}
    {}
    void AxisAlignedBoxCollider::DrawGizmos()
    {
        ENGINE.RenderMngr()->DrawRectangle(GetRect());
    }
    void AxisAlignedBoxCollider::SetWidth(float width)
    {
        m_Rect = {- width/2, - m_Rect.height/2, width, m_Rect.height};
    }
    void AxisAlignedBoxCollider::SetHeight(float height)
    {
        m_Rect = {- m_Rect.width/2, - height/2, m_Rect.width, height};
    }

    Rectf AxisAlignedBoxCollider::GetRect() const
    {
        return m_Rect;
    }
    Rectf AxisAlignedBoxCollider::GetWorldRect() const
    {
        const auto& worldTransform = GetOwner()->Transform()->WorldTransform();
        const auto transformedPos = worldTransform.TransformPoint(
            (USE_MATHEMATICAL_COORDINATESYSTEM ? m_Rect.BottomLeft() : m_Rect.TopLeft()) + GetOffset()
            );
        return Rectf{transformedPos, m_Rect.width, m_Rect.height};
    }
    bool AxisAlignedBoxCollider::CheckCollision(const CircleCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    bool AxisAlignedBoxCollider::CheckCollision(const AxisAlignedBoxCollider* pCollider)
    {
        return Collider::CheckCollision(this, pCollider);
    }
    void AxisAlignedBoxCollider::ResolveCollision(AxisAlignedBoxCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
    void AxisAlignedBoxCollider::ResolveCollision(CircleCollider* pCollider)
    {
        Collider::ResolveCollision(this, pCollider);
    }
}
