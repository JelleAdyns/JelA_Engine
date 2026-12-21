#include "ComponentHandler.h"

#include "JelA/Utils.h"
#include "JelA/Components/Collision/Collider.h"
#include "JelA/Memory/SingleLinkAllocators.h"

namespace jela
{
    Component* ComponentHandler::AnyComponent::GetBasePointer() const
    {
        return m_pComponent;
    }
    ComponentHandler::AnyComponent::~AnyComponent()
    {
        DestroyObject();
    }
    ComponentHandler::AnyComponent::AnyComponent(AnyComponent&& other) noexcept:
        m_pComponent{std::exchange(other.m_pComponent, nullptr)},
        m_Alloc{other.m_Alloc}
    {}
    ComponentHandler::AnyComponent& ComponentHandler::AnyComponent::operator=(AnyComponent&& other) noexcept
    {
        AnyComponent{std::move(other)}.swap(*this);
        return *this;
    }
    void ComponentHandler::AnyComponent::swap(AnyComponent& other) noexcept
    {
        std::swap(m_pComponent, other.m_pComponent);
        std::swap(m_Alloc, other.m_Alloc);
    }
    void ComponentHandler::AnyComponent::DestroyObject()
    {
        if (m_pComponent)
        {
            std::destroy_at(m_pComponent);
            operator delete(m_pComponent, m_Alloc);
            m_pComponent = nullptr;
        }
    }
    ComponentHandler::ComponentHandler(SingleLinkAllocator& alloc):
        m_rAlloc{alloc}
    {}
    void ComponentHandler::RemoveComponent(const Component* pCompToRemove)
    {
        auto index = pCompToRemove->GetBufferIndex();
        utils::SwapEraseOnVector(m_Components, index);

        if (m_Components.empty()) return;
        if (index == m_Components.size()) --index;
        m_Components.at(index).GetBasePointer()->SetBufferIndex(BufferOwnerKey{}, index);
    }
    void ComponentHandler::InitComponents() const
    {
        std::ranges::for_each(m_Components,
            [](const AnyComponent& pComp)
            {
                pComp.GetBasePointer()->Init();
            });
    }
    void ComponentHandler::StartComponents() const
    {
        std::ranges::for_each(m_Components,
             [](const AnyComponent& pComp)
             {
                 pComp.GetBasePointer()->Start();
             });
    }
    void ComponentHandler::Clear()
    {
        // First destroy the components, then the allocators.
        m_Components.clear();
        m_Allocs.clear();
    }
} // jela