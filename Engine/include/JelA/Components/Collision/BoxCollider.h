#ifndef BOXCOLLIDER_H
#define BOXCOLLIDER_H
#include "Collider.h"

namespace jela
{
    class BoxCollider : public Collider
    {
    public:
        struct Box
        {
            Point2f bottomLeft;
            Point2f topLeft;
            Point2f bottomRight;
            Point2f topRight;
        };
        BoxCollider();
        explicit BoxCollider(float width, float height);
        explicit BoxCollider(const Vector2f& offset, float width, float height);

        void DrawWorldGizmos() override;
        void SetWidth(float width);
        void SetHeight(float height);
        Rectf GetRect() const;
        Box GetWorldBox() const;
    protected:
        bool CheckCollision(const AxisAlignedBoxCollider* pCollider) override;
        bool CheckCollision(const BoxCollider* pCollider) override;
        bool CheckCollision(const CircleCollider* pCollider) override;
        void ResolveCollision(const AxisAlignedBoxCollider* pCollider) override;
        void ResolveCollision(const BoxCollider* pCollider) override;
        void ResolveCollision(const CircleCollider* pCollider) override;
    private:
        float m_Width;
        float m_Height;
    };
} // jela

#endif //BOXCOLLIDER_H
