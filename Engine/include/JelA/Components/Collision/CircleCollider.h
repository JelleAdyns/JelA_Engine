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

        void DrawWorldGizmos() override;
        void SetRadius(float radius);

        Circlef GetCircle() const;
        Circlef GetWorldCircle() const;
    protected:
        bool CheckCollision(const AxisAlignedBoxCollider* pCollider) override;
        bool CheckCollision(const BoxCollider* pCollider) override;
        bool CheckCollision(const CircleCollider* pCollider) override;
        void ResolveCollision(const AxisAlignedBoxCollider* pCollider) override;
        void ResolveCollision(const CircleCollider* pCollider) override;
        void ResolveCollision(const BoxCollider* pCollider) override;

    private:
        float m_Radius{};
    };
}


#endif //CIRCLECOLLIDER_H
