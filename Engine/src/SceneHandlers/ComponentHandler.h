#ifndef COMPONENTHANDLER_H
#define COMPONENTHANDLER_H
#include <typeindex>

#include "JelA/Observer.h"
#include "JelA/Components/Component.h"

namespace jela
{
    class Collider;
    class SingleLinkAllocator;

    class ComponentHandler final
    {
    private:
        class AnyComponent final
        {
        public:

            template <cDerivedComponent T, typename ...Args>
            static AnyComponent make_component(ComponentAllocator& alloc, Args&& ... args);

            template <cDerivedComponent T> T* Get() const;
            Component* GetBasePointer() const;

            ~AnyComponent();

            AnyComponent(const AnyComponent&) = delete;
            AnyComponent& operator=(const AnyComponent&) = delete;
            AnyComponent(AnyComponent&& other) noexcept;
            AnyComponent& operator=(AnyComponent&& other) noexcept;

            void swap(AnyComponent& other) noexcept;
            friend void swap(AnyComponent& a, AnyComponent& b) noexcept { a.swap(b); }

            void DestroyObject();
        private:
            template <cDerivedComponent T> AnyComponent(T* component, ComponentAllocator& alloc);

            Component* m_pComponent;
            std::reference_wrapper<ComponentAllocator> m_Alloc;
        };

        using Obs = Observer<Collider*, bool>;
    public:
        explicit ComponentHandler(SingleLinkAllocator& alloc);
        ~ComponentHandler() { Clear(); }
        ComponentHandler(const ComponentHandler& other) = delete;
        ComponentHandler(ComponentHandler&& other) noexcept = delete;
        ComponentHandler& operator=(const ComponentHandler& other) = delete;
        ComponentHandler& operator=(ComponentHandler&& other) noexcept = delete;

        template <cDerivedComponent T, typename ...Args> T* AddComponent(Args&& ...args);
        void RemoveComponent(const Component* pCompToRemove);
        template <template<typename> typename Container>
        void RemoveComponents(const Container<Component*>& pCompsToRemove);
        template <cDerivedComponent T> T* GetComponent(std::size_t vecIndex);

        void InitComponents() const;
        void StartComponents() const;

        void Clear();

    private:
        SingleLinkAllocator& m_rAlloc;
        std::vector<AnyComponent> m_Components{};
        std::unordered_map<std::type_index, ComponentAllocator> m_Allocs{};
    };

    // ---------------------------------------------------------------------------------------------------------------
    // TEMPLATED DEFINITONS

    // AnyComponent
    template <cDerivedComponent T, typename ... Args>
    ComponentHandler::AnyComponent ComponentHandler::AnyComponent::make_component(ComponentAllocator& alloc, Args&& ... args)
    {
        return AnyComponent{new (alloc) T{std::forward<Args>(args)...}, alloc};
    }
    template <cDerivedComponent T>
    T* ComponentHandler::AnyComponent::Get() const
    {
        assert((m_pComponent && "Trying to get a destroyed component"));

        if (auto p = dynamic_cast<T*>(m_pComponent); p != nullptr)
            return p;

        throw std::bad_typeid();
    }
    template <cDerivedComponent T>
    ComponentHandler::AnyComponent::AnyComponent(T* component, ComponentAllocator& alloc):
            m_pComponent{component},
            m_Alloc{alloc}
    {}

    // ComponentHandler
    template <cDerivedComponent T, typename ... Args>
    T* ComponentHandler::AddComponent(Args&& ... args)
    {
        const auto& typeID = typeid(T);
        if (!m_Allocs.contains(typeID))
        {
            auto [it, succeeded] = m_Allocs.try_emplace(typeID, std::type_identity<T>{}, m_rAlloc);
            if (!succeeded) throw std::runtime_error{std::format("Couldn't add typeID '{}'.", typeID.name())};
        }

        m_Components.emplace_back(AnyComponent::make_component<T>(m_Allocs.at(typeID),std::forward<Args>(args)...));
        auto typeComp = m_Components.back().Get<T>();
        auto compIndex = m_Components.size() - 1;
        typeComp->SetBufferIndex(BufferOwnerKey{}, compIndex);

        return typeComp;
    }
    template <template <typename> class Container>
    void ComponentHandler::RemoveComponents(const Container<Component*>& pCompsToRemove)
    {
        if (pCompsToRemove.empty()) return;

        // Destroy Component Objects
        for (Component* pCompToRemove : pCompsToRemove)
            m_Components.at(pCompToRemove->GetBufferIndex()).DestroyObject();

        // Erase AnyComponent-objects holding the destroyed components
        std::size_t firstRemovedIndex{std::numeric_limits<std::size_t>::max()};
        std::erase_if(m_Components, [this, &firstRemovedIndex, i = 0](const AnyComponent& anyComp) mutable
        {
            const bool remove = anyComp.GetBasePointer() == nullptr;

            if (remove && i < firstRemovedIndex) firstRemovedIndex = i;

            ++i;
            return remove;
        });

        // Update indices of the remaining components (starting from the first removed one)
        std::ranges::for_each(m_Components | std::views::drop(firstRemovedIndex),
            [i = firstRemovedIndex](const AnyComponent& anyComp) mutable
            {
                anyComp.GetBasePointer()->SetBufferIndex(BufferOwnerKey{}, i);
                ++i;
            });
    }
    template <cDerivedComponent T>
    T* ComponentHandler::GetComponent(std::size_t vecIndex)
    {
        return m_Components.at(vecIndex).Get<T>();
    }
} // jela

#endif //COMPONENTHANDLER_H
