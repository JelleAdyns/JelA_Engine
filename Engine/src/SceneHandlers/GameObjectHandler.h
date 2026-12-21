#ifndef GAMEOBJECTHANDLER_H
#define GAMEOBJECTHANDLER_H
#include "JelA/Memory/FixedSizeAllocators.h"

namespace jela
{
    class GameObject;
    class SingleLinkAllocator;

    class GameObjectHandler final
    {
    public:
        explicit GameObjectHandler(SingleLinkAllocator& alloc, std::size_t maxObjects);
        ~GameObjectHandler() { Clear(); }
        GameObjectHandler(const GameObjectHandler& other) = delete;
        GameObjectHandler(GameObjectHandler&& other) noexcept = default;
        GameObjectHandler& operator=(const GameObjectHandler& other) = delete;
        GameObjectHandler& operator=(GameObjectHandler&& other) noexcept = delete;

        std::size_t GetCapacity() const;
        GameObject& ConsumeGameObject(GameObject&& gameObject);
        void RemoveDead();
        void Clear();

        const std::vector<GameObject*>& GameObjects() const;

    private:

        void DestroyGameObject(GameObject* pGameObject);
        FixedSizeAllocator m_GameObjectAlloc;
        std::vector<GameObject*> m_pGameObjects{};
    };
} // jela

#endif //GAMEOBJECTHANDLER_H
