#ifndef COLLIDER_H
#define COLLIDER_H
#include <variant>

#include "JelA/GameObject.h"
#include "JelA/Components/Transform.h"

namespace jela
{
    class CircleCollider;
    class RectangleCollider;
    class PolygonCollider;
    class Collider;

    template <typename... Types>
        concept cDerivedComponentPointer = std::conjunction_v<
            std::is_pointer<Types>...
            ,std::is_base_of<Collider, std::remove_pointer_t<Types>>...
            >;

    template <typename Func, typename... Types>
    concept cColliderFunction = std::disjunction_v<std::is_invocable<Func,Types>...>;

    class Collider : public Component
    {
        template <typename... Types> using PointerPack = Pack<std::remove_pointer_t<Types>*...>;

        using ColliderPtrTypes = PointerPack< RectangleCollider, PolygonCollider,CircleCollider>;
        using ColliderVariant = RebindPack_t<std::variant, ColliderPtrTypes>;

    public:

        struct SpecificColliderPtr
        {
            explicit SpecificColliderPtr(ColliderVariant&& pColliderVariant): pCollider{pColliderVariant} {};

        private:
            friend class Collider;
            const ColliderVariant pCollider;
        };

        ~Collider() override;
        void Init() override;
        void OnTriggerStart() override;
        void OnTrigger() override;
        void OnTriggerEnd() override;
        void OnCollisionStart() override;
        void OnCollision() override;
        void OnCollisionEnd() override;

        virtual bool CheckCollision(const SpecificColliderPtr& pCollider);
        virtual void ResolveCollision(const SpecificColliderPtr& pCollider);
        void HandleCollisionResult(bool collided);
        void SetIsTrigger(bool isTrigger);
        void ToggleIsTrigger();
        bool IsTrigger() const;

        const SpecificColliderPtr& GetSpecificCollider() const;

    protected:
        explicit Collider(ColliderVariant&& pCollider);
        virtual bool CheckCollision(RectangleCollider* pCollider) = 0;
        virtual bool CheckCollision(CircleCollider* pCollider) = 0;
        virtual bool CheckCollision(PolygonCollider* /*pCollider*/) {return false;}

        virtual void ResolveCollision(RectangleCollider* pCollider) = 0;
        virtual void ResolveCollision(CircleCollider* pCollider) = 0;
        virtual bool ResolveCollision(PolygonCollider* /*pCollider*/) {return false;}

    private:
        static constexpr bool p = std::is_pointer_v<const int* const>;

        template <typename Func, cDerivedComponentPointer... Types>
            requires cColliderFunction<Func, Types...>
        void InvokeColliderFunction(Func& func, const SpecificColliderPtr& pCollider, Pack<Types...>)
        {
            InvokeColliderFunction<Func, Types...>(func, pCollider);
        }
        template <typename Func, cDerivedComponentPointer T, cDerivedComponentPointer... Types>
            requires cColliderFunction<Func, T, Types...>
        void InvokeColliderFunction(Func& func, const SpecificColliderPtr& pCollider)
        {
            if(const auto pCol = std::get_if<T>(&pCollider.pCollider); pCol)
            {
                func(*pCol);
                return;
            }
            if constexpr (sizeof...(Types) > 0) InvokeColliderFunction<Func, Types...>(func, pCollider);
            else assert(false && "Variant was not correctly initialized!");
        }

        bool m_IsTrigger{};
        bool m_IsColliding{};
        const SpecificColliderPtr m_pCollider;
    };

    class PolygonCollider : public Collider
    {
    protected:
        bool CheckCollision(RectangleCollider* ) override{return false;}
        bool CheckCollision(CircleCollider* ) override{return false;}
        void ResolveCollision(RectangleCollider* ) override{}
        void ResolveCollision(CircleCollider* ) override{}
    };

}

#endif //COLLIDER_H
