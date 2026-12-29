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


            // If the collider was colliding with others, trigger a 'end collision' event for the other colliders before erasing the pair
            std::erase_if(m_CollidingObjects,[pCollider](const std::pair<Collider*, Collider*>& pair)
            {
                if (pair.first != pCollider && pair.second != pCollider) return false;

                if      (pair.first  == pCollider) pair.second->HandleCollisionResult(pair.first,  false, true);
                else if (pair.second == pCollider) pair.first ->HandleCollisionResult(pair.second, false, true);

                return true;
            });
        }
        else OutputDebugString(_T("Tried to remove Collider from buffer, but couldn't find it!"));
    }
    void PhysicsHandler::HandleCollision()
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
                const auto collidingPairIt = CollidingPairPosition(pColliderA, pColliderB);
                const bool wereColliding = collidingPairIt != m_CollidingObjects.cend();

                pColliderA->HandleCollisionResult(pColliderB, collided, wereColliding);
                pColliderB->HandleCollisionResult(pColliderA, collided, wereColliding);

                if (collided)
                {
                    if (!wereColliding) m_CollidingObjects.emplace_back(pColliderA, pColliderB);

                    if (!AIsTrigger && !BIsTrigger)
                        pColliderA->ResolveCollision(pColliderB->GetSpecificCollider());
                }
                else if (wereColliding)
                    m_CollidingObjects.erase(collidingPairIt);
            }
        }
    }
    void PhysicsHandler::Clear()
    {
        m_pColliderComps.clear();
        m_CollidingObjects.clear();
    }

} // jela