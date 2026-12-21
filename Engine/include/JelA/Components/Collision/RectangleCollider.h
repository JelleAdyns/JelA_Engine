#ifndef RECTANGLECOLLIDER_H
#define RECTANGLECOLLIDER_H
#include "Collider.h"

namespace jela
{
    class RectangleCollider : public Collider
    {
    public:
        RectangleCollider(): Collider{this} {};

    protected:
        bool CheckCollision(CircleCollider* /*pCollider*/) override
        {
            return false;
        }
        bool CheckCollision(RectangleCollider* /*pCollider*/) override
        {
            return false;
        }
        void ResolveCollision(RectangleCollider* /*pCollider*/) override{}
        void ResolveCollision(CircleCollider* /*pCollider*/) override{}
    };
} // jela

#endif //RECTANGLECOLLIDER_H
