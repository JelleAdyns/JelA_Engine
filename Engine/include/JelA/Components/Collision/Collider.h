#ifndef COLLIDER_H
#define COLLIDER_H
#include <variant>

#include "JelA/GameObject.h"
#include "JelA/Components/Transform.h"

namespace jela
{
    class CircleCollider;
    class AxisAlignedBoxCollider;
    class BoxCollider;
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

        using ColliderPtrTypes = PointerPack<BoxCollider, AxisAlignedBoxCollider, CircleCollider>;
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
        void DrawWorldGizmos() override;
        void OnCollisionStart(Collider* pCollider) override;
        void OnCollision(Collider* pCollider) override;
        void OnCollisionEnd(Collider* pCollider) override;

        void SetOffset(const Vector2f& centerOffset);
        void SetOffset(float xOffset, float yOffset);
        Vector2f GetOffset() const;

        virtual bool CheckCollision(const SpecificColliderPtr& pCollider);
        virtual void ResolveCollision(const SpecificColliderPtr& pCollider);
        void HandleCollisionResult(Collider* pOtherCollider, bool collided, bool wasAlreadyColliding) const;
        void SetIsTrigger(bool isTrigger);
        void ToggleIsTrigger();
        bool IsTrigger() const;

        const SpecificColliderPtr& GetSpecificCollider() const;

    protected:
        explicit Collider(ColliderVariant&& pCollider);
        explicit Collider(const Vector2f& offset, ColliderVariant&& pCollider);

        static bool CheckCollision(const AxisAlignedBoxCollider* pBox1, const AxisAlignedBoxCollider* pBox2);
        static bool CheckCollision(const BoxCollider* pBox1, const BoxCollider* pBox2);
        static bool CheckCollision(const CircleCollider* pCircle1, const CircleCollider* pCircle2);
        static bool CheckCollision(const BoxCollider* pBox, const AxisAlignedBoxCollider* pAABox);
        static bool CheckCollision(const AxisAlignedBoxCollider* pBox, const CircleCollider* pCircle);
        static bool CheckCollision(const BoxCollider* pBox, const CircleCollider* pCircle);

        static void ResolveCollision(const AxisAlignedBoxCollider* pBox1, const AxisAlignedBoxCollider* pBox2);
        static void ResolveCollision(const BoxCollider* pBox1, const BoxCollider* pBox2);
        static void ResolveCollision(const CircleCollider* pCircle1, const CircleCollider* pCircle2);
        static void ResolveCollision(const BoxCollider* pBox, const AxisAlignedBoxCollider* pAABox);
        static void ResolveCollision(const AxisAlignedBoxCollider* pBox, const CircleCollider* pCircle);
        static void ResolveCollision(const BoxCollider* pBox, const CircleCollider* pCircle);

        virtual bool CheckCollision(const AxisAlignedBoxCollider* pCollider) = 0;
        virtual bool CheckCollision(const BoxCollider* pCollider) = 0;
        virtual bool CheckCollision(const CircleCollider* pCollider) = 0;

        virtual void ResolveCollision(const AxisAlignedBoxCollider* pCollider) = 0;
        virtual void ResolveCollision(const BoxCollider* pCollider) = 0;
        virtual void ResolveCollision(const CircleCollider* pCollider) = 0;

        static void Separate(const Collider* pCollider1, const Collider* pCollider2, float separation, const Vector2f& direction);
        bool m_Fill{};
    private:
        static void DetermineDirectionAndDistance(const Point2f& p1, const Point2f& p2, Vector2f& direction, float& distance);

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
        Vector2f m_Offset{};
        const SpecificColliderPtr m_pCollider;
    };

}

#endif //COLLIDER_H
