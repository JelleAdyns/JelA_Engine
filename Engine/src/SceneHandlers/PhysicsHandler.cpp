#include "PhysicsHandler.h"

#include "JelA/Components/Collision/Collider.h"

namespace jela
{
    void PhysicsHandler::RegisterCollider(Collider* pCollider)
    {
        m_pColliderComps.emplace_back(pCollider);
    }
    void PhysicsHandler::UnregisterCollider(Collider* pCollider)
    {
        if (const auto it = std::ranges::find(m_pColliderComps, pCollider);
               it != m_pColliderComps.cend())
        {
            m_pColliderComps.erase(it);
        }
        else OutputDebugString(_T("Tried to remove Collider from buffer, but couldn't find it!"));
    }
    void PhysicsHandler::HandleCollision() const
    {
        auto size = m_pColliderComps.size();
        for (decltype(size) indexA = 0; indexA < size; ++indexA)
        {
            const auto pColliderA = m_pColliderComps[indexA];
            const bool AIsTrigger = pColliderA->IsTrigger();

            for (decltype(size) indexB = indexA + 1; indexB < size; ++indexB)
            {
                const auto pColliderB = m_pColliderComps[indexB];
                if (pColliderA == pColliderB) continue;

                const bool BIsTrigger = pColliderB->IsTrigger();

                if (AIsTrigger && BIsTrigger) continue;

                const bool collided = pColliderA->CheckCollision(pColliderB->GetSpecificCollider());

                pColliderA->HandleCollisionResult(collided);
                pColliderB->HandleCollisionResult(collided);

                if (collided && !AIsTrigger && !BIsTrigger)
                {
                    pColliderA->ResolveCollision(pColliderB->GetSpecificCollider());
                }

            }
        }
    }
    void PhysicsHandler::Clear()
    {
        m_pColliderComps.clear();
    }
} // jela