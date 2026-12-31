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

        void DrawWorldGizmos() override;
        void SetWidth(float width);
        void SetHeight(float height);
        Rectf GetRect() const;
        Rectf GetWorldRect() const;
    protected:
        bool CheckCollision(const CircleCollider* pCollider) override;
        bool CheckCollision(const BoxCollider* pCollider) override;
        bool CheckCollision(const AxisAlignedBoxCollider* pCollider) override;
        void ResolveCollision(const AxisAlignedBoxCollider* pCollider) override;
        void ResolveCollision(const CircleCollider* pCollider) override;
        void ResolveCollision(const BoxCollider* pCollider) override;

    private:
        float m_Width;
        float m_Height;
    };
} // jela

#endif //RECTANGLECOLLIDER_H
