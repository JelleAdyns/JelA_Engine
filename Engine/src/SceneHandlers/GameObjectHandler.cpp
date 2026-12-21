#include "GameObjectHandler.h"

#include "JelA/GameObject.h"
#include "JelA/Memory/SingleLinkAllocators.h"

namespace jela
{
    GameObjectHandler::GameObjectHandler(SingleLinkAllocator& alloc, std::size_t maxObjects):
        m_GameObjectAlloc{std::type_identity<GameObject>{}, maxObjects, alloc}
    {}
    std::size_t GameObjectHandler::GetCapacity() const
    {
        return m_GameObjectAlloc.GetCapacity();
    }
    GameObject& GameObjectHandler::ConsumeGameObject(GameObject&& gameObject)
    {
        auto* p = static_cast<GameObject*>(m_GameObjectAlloc.Acquire(sizeof(GameObject)));
        p = new (p) GameObject{std::move(gameObject)};
        return *(m_pGameObjects.emplace_back(p));
    }
    void GameObjectHandler::RemoveDead()
    {
        std::ranges::for_each(m_pGameObjects, [this](GameObject*& pGameObject)
        {
            if (pGameObject && pGameObject->IsDead())
            {
                DestroyGameObject(pGameObject);
                pGameObject = nullptr;
            }
        });

        std::erase(m_pGameObjects, nullptr);
    }
    void GameObjectHandler::Clear()
    {
        for (const auto pObject : m_pGameObjects)
            DestroyGameObject(pObject);

        m_pGameObjects.clear();
    }
    const std::vector<GameObject*>& GameObjectHandler::GameObjects() const
    {
        return m_pGameObjects;
    }
    void GameObjectHandler::DestroyGameObject(GameObject* pGameObject)
    {
        if (!pGameObject) return;
        std::destroy_at(pGameObject);
        operator delete(pGameObject, m_GameObjectAlloc);
    }
} // jela