#ifndef RECTANGLECOLLIDER_H
#define RECTANGLECOLLIDER_H
#include "Collider.h"

namespace jela
{
    class AxisAlignedBoxCollider : public Collider
    {
    public:
        AxisAlignedBoxCollider();
        explicit AxisAlignedBoxCollider(float width, float height);
        explicit AxisAlignedBoxCollider(const Vector2f& offset, float width, float height);

        void DrawGizmos() override;
        void SetWidth(float width);
        void SetHeight(float height);
        Rectf GetRect() const;
        Rectf GetWorldRect() const;
    protected:
        bool CheckCollision(const CircleCollider* pCollider) override;
        bool CheckCollision(const AxisAlignedBoxCollider* pCollider) override;
        void ResolveCollision(AxisAlignedBoxCollider* pCollider) override;
        void ResolveCollision(CircleCollider* pCollider) override;

    private:
        Rectf m_Rect{};
    };
} // jela

#endif //RECTANGLECOLLIDER_H
