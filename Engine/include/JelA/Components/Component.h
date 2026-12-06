#ifndef COMPONENT_H
#define COMPONENT_H
#include <cassert>
#include <optional>
#include "JelA/Misc/Defines.h"
#include "JelA/Memory/FixedSizeAllocators.h"

namespace jela
{
    class Component;
    class Scene;
    class GameObject;

    template <typename DerivedType>
    concept cDerivedComponent =
        std::is_base_of_v<Component, DerivedType> &&
            (!std::is_same_v<DerivedType,Component>);


    class BufferOwnerKey final
    {
        friend class Scene;
        BufferOwnerKey() = default;
    };
    class ComponentOwnerKey final
    {
        friend class GameObject;
        ComponentOwnerKey() = default;
    };

    class Component
    {
    public:
        static constexpr std::size_t DEFAULT_MAX_AMOUNT { 20 };

        template <cDerivedComponent T>
        static constexpr std::size_t GetMaxAmount()
        {
            if  constexpr (ComponentHasMaxAmount<T>::value)
            {
                auto& max = T::MAX_AMOUNT;
                using MaxType = decltype(T::MAX_AMOUNT);
                constexpr bool IsConstant = std::is_same_v<MaxType, const std::size_t>;
                constexpr bool IsOptional = std::is_same_v<MaxType, std::optional<std::size_t>>;

                static_assert(IsConstant || IsOptional);

                if constexpr (IsConstant)
                    return max;                     // Component specific Compile-time constant

                else if constexpr (IsOptional)
                {
                    if (max.has_value())
                    {
                        if (max.value() > 0)
                            return max.value();     // Component specific custom value

                        OutputDebugString(std::format(_T("Optional MAX_AMOUNT had a value of 0. Resetting std::optional MAX_AMOUNT and continuing with {}...\n"),
                            (BASE_MAX_AMOUNT.has_value() ? _T("BASE_MAX_AMOUNT") : _T("DEFAULT_MAX_AMOUNT"))).c_str());
                        max.reset();
                    }
                }
            }
            else if consteval
            {
                return DEFAULT_MAX_AMOUNT;          // Base Component default Compile-time constant
            }

            if (BASE_MAX_AMOUNT.has_value())
                return BASE_MAX_AMOUNT.value(); // Base Component custom default value

            return DEFAULT_MAX_AMOUNT;
        }

        /* Pass '0' te reset to Default value.*/
        static void SetMaxAmount(std::size_t newMaxAmount = 0)
        {
            if (newMaxAmount == 0) BASE_MAX_AMOUNT.reset();
            BASE_MAX_AMOUNT = newMaxAmount;
        }

        virtual void BeforeDraw() {};
        virtual void DrawGizmos() {}
        virtual void DrawWorldGizmos() {}

        virtual void Init() {}
        virtual void Start() {}
        virtual void FixedUpdate() {}
        virtual void Update() {}

        void SetOwner(ComponentOwnerKey, GameObject* pObject)
        {
            if (!pObject) throw std::invalid_argument{"pObject is nullptr!"};
            m_pOwner = pObject;
        }
        void SetBufferIndex(BufferOwnerKey, std::size_t index) { m_BufferIndex = index; }
        std::size_t GetBufferIndex() const { return m_BufferIndex; }

        virtual ~Component() = default;
        Component(const Component& other) = default;
        Component(Component&& other) noexcept = default;
        Component& operator=(const Component& other) = default;
        Component& operator=(Component&& other) noexcept = default;

    protected:
        Component() = default;

        GameObject* GetOwner() const
        {
            if (m_pOwner) return m_pOwner;
            throw std::runtime_error{"Owner GameObject is nullptr!"};
        }

    private:
        template<typename T> class ComponentHasMaxAmount
        {
            // ReSharper disable once CppFunctionIsNotImplemented
            template<typename> static std::false_type test(...);
            // ReSharper disable once CppFunctionIsNotImplemented
            template<typename U> static decltype(U::MAX_AMOUNT, std::true_type()) test(int);

        public:
            static constexpr bool value = std::is_same_v<decltype(test<T>(0)), std::true_type>;
        };
        static inline std::optional<std::size_t> BASE_MAX_AMOUNT {};

        GameObject* m_pOwner{};
        std::size_t m_BufferIndex{};

    };

    class ComponentAllocator final: public FixedSizeAllocator
    {
    public:
        template <cDerivedComponent T>
        explicit ComponentAllocator(std::type_identity<T> t, MemoryAllocator& alloc):
            FixedSizeAllocator{t, Component::GetMaxAmount<T>(), OverflowMessage(), alloc}
        {}

        template <cDerivedComponent T>
        explicit ComponentAllocator(std::type_identity<T> t):
            FixedSizeAllocator{t, Component::GetMaxAmount<T>(), OverflowMessage()}
        {}
    private:

        static constexpr tstring OverflowMessage()
        {
            return _T("TIP: Define a 'static constexpr std::size_t MAX_AMOUNT' field in your component class"
                                  " to customize the max amount of that component.\n");
        }
    };

}
#endif //COMPONENT_H
