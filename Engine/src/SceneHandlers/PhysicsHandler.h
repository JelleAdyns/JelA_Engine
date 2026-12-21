#ifndef PHYSICSHANDLER_H
#define PHYSICSHANDLER_H
#include <vector>

namespace jela
{
    class Collider;

    class PhysicsHandler
    {
    public:
        virtual ~PhysicsHandler() = default;

        void RegisterCollider(Collider* pCollider);
        void UnregisterCollider(Collider* pCollider);
        void HandleCollision() const;
        void Clear();

    private:

        std::vector<Collider*> m_pColliderComps{};
    };
} // jela

#endif //PHYSICSHANDLER_H
