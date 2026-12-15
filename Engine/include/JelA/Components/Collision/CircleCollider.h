#ifndef CIRCLECOLLIDER_H
#define CIRCLECOLLIDER_H
#include "Collider.h"
#include "JelA/Structs.h"

namespace jela
{
    class CircleCollider : public Collider
    {
    public:
        CircleCollider();

        explicit CircleCollider(Vector2f centerOffset, float radius = 10.f);
        explicit CircleCollider(float radius);

        void DrawGizmos() override;
        void SetOffset(Vector2f centerOffset);
        void SetRadius(float radius);

        Circlef GetCircle() const;
        Point2f GetWorldPos() const;
    protected:
        bool CheckCollision(RectangleCollider* /*pCollider*/) override;
        bool CheckCollision(CircleCollider* pCollider) override;
        void ResolveCollision(RectangleCollider* /*pCollider*/) override;
        void ResolveCollision(CircleCollider* pCollider) override;

    private:
        Circlef m_Circle{};
    };
}


#endif //CIRCLECOLLIDER_H
