#ifndef PHYSICSHANDLER_H
#define PHYSICSHANDLER_H
#include <vector>

namespace jela
{
    class Collider;

    class PhysicsHandler
    {
    public:

        void RegisterCollider(Collider* pCollider);
        void UnregisterCollider(Collider* pCollider);
        void HandleCollision();
        void Clear();

    private:
        decltype(auto) CollidingPairPosition(Collider* pCollider, Collider* pOtherCollider) const
        {
            return std::ranges::find_if(m_CollidingObjects, [pCollider, pOtherCollider](const std::pair<Collider*, Collider*>& colliderPair)
            {
                const auto [pColliderA, pColliderB] = colliderPair;
                return (pColliderA == pCollider && pColliderB == pOtherCollider) || (pColliderA == pOtherCollider && pColliderB == pCollider);
            });
        }

        std::vector<Collider*> m_pColliderComps{};
        std::vector<std::pair<Collider*, Collider*>> m_CollidingObjects{};
    };
} // jela

#endif //PHYSICSHANDLER_H
