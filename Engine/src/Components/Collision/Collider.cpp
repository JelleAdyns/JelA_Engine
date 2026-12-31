#include "JelA/Components/Collision/Collider.h"

#include "JelA/Engine.h"
#include "JelA/Utils.h"
#include "JelA/Components/Collision/CircleCollider.h"
#include "JelA/Components/Collision/AxisAlignedBoxCollider.h"
#include "JelA/Components/Collision/BoxCollider.h"

namespace jela
{
    Collider::Collider(ColliderVariant&& pCollider):
        Collider{{}, std::forward<ColliderVariant&&>(pCollider)}
    {}
    Collider::Collider(const Vector2f& offset, ColliderVariant&& pCollider):
        m_Offset{offset},
        m_pCollider{std::forward<ColliderVariant&&>(pCollider)}
    {}
    bool Collider::CheckCollision(const AxisAlignedBoxCollider* pBox1, const AxisAlignedBoxCollider* pBox2)
    {
        return utils::IsOverlapping(pBox1->GetWorldRect(), pBox2->GetWorldRect());
    }
    bool Collider::CheckCollision(const BoxCollider* /*pBox1*/, const BoxCollider* /*pBox2*/)
    {
        return false;
    }
    bool Collider::CheckCollision(const CircleCollider* pCircle1, const CircleCollider* pCircle2)
    {
        return utils::IsOverlapping(pCircle1->GetWorldCircle(), pCircle2->GetWorldCircle());
    }
    bool Collider::CheckCollision(const BoxCollider* /*pBox*/, const AxisAlignedBoxCollider* /*pAABox*/)
    {
        return false;
    }
    bool Collider::CheckCollision(const AxisAlignedBoxCollider* pBox, const CircleCollider* pCircle)
    {
        return utils::IsOverlapping(pBox->GetWorldRect(), pCircle->GetWorldCircle());
    }
    bool Collider::CheckCollision(const BoxCollider* pBox, const CircleCollider* pCircle)
    {
        const auto [bottomLeft, topLeft, bottomRight, topRight] = pBox->GetWorldBox();
        const auto circle = pCircle->GetWorldCircle();

        const auto isInSameDirection = [circle] (const Point2f& p1, const Point2f& p2)
        {
            return Vector2f::Dot(p2 - p1, circle.center - p1) > 0;
        };

        // if circle centre is inside the box
        if (isInSameDirection( bottomLeft, topLeft) &&
            isInSameDirection( bottomLeft, bottomRight) &&
            isInSameDirection( topLeft, topRight) &&
            isInSameDirection( topRight, bottomRight))
            return true;

        const auto isOverlapping = [circle] (const Point2f& p1, const Point2f& p2)
        {
            return (circle.center - utils::ClosestPointOnLine(circle.center, p1, p2)).SquaredLength() <= circle.rad * circle.rad;
        };

        if (isOverlapping( bottomLeft, topLeft)) return true;
        if (isOverlapping( bottomLeft, bottomRight)) return true;
        if (isOverlapping( topLeft, topRight)) return true;
        if (isOverlapping( topRight, bottomRight)) return true;

        return false;
    }
    void Collider::ResolveCollision(const AxisAlignedBoxCollider* pBox1, const AxisAlignedBoxCollider* pBox2)
    {
        const auto rect1 = pBox1->GetWorldRect();
        const auto rect2 = pBox2->GetWorldRect();

        Vector2f direction{1,0};
        float dist{std::numeric_limits<float>::max()};
        const auto RL = std::abs(rect1.Left() - rect2.Right());
        const auto LR = std::abs(rect1.Right() - rect2.Left());
        const auto BT = std::abs(rect1.Top() - rect2.Bottom());
        const auto TB = std::abs(rect1.Bottom() - rect2.Top());

        if (RL < dist)
        {
            dist = RL;
            direction = Vector2f{1,0};
        }
        if (LR < dist)
        {
            dist = LR;
            direction = Vector2f{-1,0};
        }
        if (TB < dist)
        {
            dist = TB;
            direction = USE_MATHEMATICAL_COORDINATESYSTEM ? Vector2f{0,1} : Vector2f{0,-1};
        }
        if (BT < dist)
        {
            dist = BT;
            direction = USE_MATHEMATICAL_COORDINATESYSTEM ? Vector2f{0,-1} : Vector2f{0,1};
        }

        const auto separation = dist / 2;
        Separate(pBox1,pBox2,separation,direction);
    }
    void Collider::ResolveCollision(const BoxCollider* /*pBox1*/, const BoxCollider* /*pBox2*/)
    {
    }
    void Collider::ResolveCollision(const CircleCollider* pCircle1, const CircleCollider* pCircle2)
    {
        const auto circle1 = pCircle1->GetWorldCircle();
        const auto circle2 = pCircle2->GetWorldCircle();

        Vector2f direction {};
        float dist{};
        DetermineDirectionAndDistance(circle1.center, circle2.center, direction, dist);

        const auto radiusDist = circle1.rad + circle2.rad;
        const auto penetration = radiusDist - dist;
        const auto separation = penetration / 2;

        Separate(pCircle1, pCircle2, separation, direction);
    }
    void Collider::ResolveCollision(const BoxCollider* /*pBox*/, const AxisAlignedBoxCollider* /*pAABox*/)
    {
    }
    void Collider::ResolveCollision(const AxisAlignedBoxCollider* pBox, const CircleCollider* pCircle)
    {
        const auto rect = pBox->GetWorldRect();
        const auto circle = pCircle->GetWorldCircle();

        Point2f closestPoint{};
        float sqMinDist{std::numeric_limits<float>::max()};

        const auto calculateClosestPoint = [&] (const Point2f& p1, const Point2f& p2)
        {
            const auto p = utils::ClosestPointOnLine(circle.center, p1, p2);
            const auto d = (circle.center - p).SquaredLength();

            if (d >= sqMinDist) return;

            sqMinDist = d;
            closestPoint = p;
        };

        const auto bottomLeft = rect.BottomLeft();
        const auto topLeft = rect.TopLeft();
        const auto bottomRight = rect.BottomRight();
        const auto topRight = rect.TopRight();

        calculateClosestPoint( bottomLeft, topLeft );
        calculateClosestPoint( bottomLeft, bottomRight );
        calculateClosestPoint( topLeft, topRight );
        calculateClosestPoint( topRight, bottomRight );

        Vector2f direction{};
        float length{};
        DetermineDirectionAndDistance(closestPoint, circle.center, direction, length);

        const bool isCenterInRect = utils::IsPointInRect(circle.center, rect);
        if (isCenterInRect) direction = -direction;
        const auto penetration = isCenterInRect ? length + circle.rad : circle.rad - length;
        const auto separation = penetration / 2;

        Separate(pBox, pCircle, separation, direction);
    }
    void Collider::ResolveCollision(const BoxCollider* pBox, const CircleCollider* pCircle)
    {
        const auto [bottomLeft, topLeft, bottomRight, topRight] = pBox->GetWorldBox();
        const auto circle = pCircle->GetWorldCircle();

        Point2f closestPoint{};
        float sqMinDist{std::numeric_limits<float>::max()};

        const auto calculateClosestPoint = [&] (const Point2f& p1, const Point2f& p2)
        {
            const auto p = utils::ClosestPointOnLine(circle.center, p1, p2);
            const auto d = (circle.center - p).SquaredLength();

            if (d >= sqMinDist) return;

            sqMinDist = d;
            closestPoint = p;
        };

        calculateClosestPoint( bottomLeft, topLeft );
        calculateClosestPoint( bottomLeft, bottomRight );
        calculateClosestPoint( topLeft, topRight );
        calculateClosestPoint( topRight, bottomRight );

        Vector2f direction{};
        float length{};
        DetermineDirectionAndDistance(closestPoint, circle.center, direction, length);

        const auto isInSameDirection = [circle] (const Point2f& p1, const Point2f& p2)
        {
            return Vector2f::Dot(p2 - p1, circle.center - p1) > 0;
        };
        const bool isCenterInRect = isInSameDirection( bottomLeft, topLeft) &&
            isInSameDirection( bottomLeft, bottomRight) &&
            isInSameDirection( topLeft, topRight) &&
            isInSameDirection( topRight, bottomRight);

        if (isCenterInRect) direction = -direction;
        const auto penetration = isCenterInRect ? length + circle.rad : circle.rad - length;
        const auto separation = penetration / 2;

        Separate(pBox, pCircle, separation, direction);
    }
    void Collider::Separate(const Collider* pCollider1, const Collider* pCollider2, float separation, const Vector2f& direction)
    {
        // adding half a pixel so colliders don't endlessly try to resolve collision with extremely small values
        if (separation < 0.5f) separation += 0.5f;

        const auto thisTransform = pCollider1->GetOwner()->Transform();
        thisTransform->SetWorldPos(thisTransform->WorldPosition() + direction * separation);

        const auto otherTransform = pCollider2->GetOwner()->Transform();
        otherTransform->SetWorldPos(otherTransform->WorldPosition() + (-direction) * separation);
    }
    void Collider::DetermineDirectionAndDistance(const Point2f& p1, const Point2f& p2, Vector2f& direction, float& distance)
    {
        const bool samePosition = p1 == p2;

        auto dir {Vector2f{1,0}};
        auto dist{0.f};

        if (!samePosition)
        {
            dir = p1 - p2;
            dist = dir.Length();
            const auto scale = 1/dist;
            dir.Scale(scale, scale); // workaround for 'Normalize', so we don't call expensive 'Length' twice.
        }

        direction = dir;
        distance = dist;
    }
    Collider::~Collider()
    {
        Scene::ColliderDoor::UnregisterCollider(GetOwner()->OwnerScene(),this);
    }
    void Collider::Init()
    {
        Scene::ColliderDoor::RegisterCollider(GetOwner()->OwnerScene(),this);
    }
    void Collider::DrawWorldGizmos()
    {
        const auto r = ENGINE.RenderMngr();
        const Color c = r->GetColor();
        const auto pos = GetOwner()->Transform()->WorldPosition();
        r->SetColor(Color::MAGENTA);
        r->DrawLine(pos, pos + GetOffset());
        r->SetColor(c);
    }
    void Collider::OnCollisionStart(Collider* pCollider)
    {
        //OutputDebugString(_T("Start!\n"));
        m_Fill =true;
    std::cout << std::format("Collider::OnCollisionStart: this{}, other{}", GetOwner()->Transform()->WorldPosition().ToString(), pCollider->GetOwner()->Transform()->WorldPosition().ToString()) <<std::endl;
    }
    void Collider::OnCollision(Collider* /*pCollider*/)
    {
        m_Fill =true;
    }
    void Collider::OnCollisionEnd(Collider* pCollider)
    {
        m_Fill =false;
    std::cout << std::format("Collider::OnCollisionEnd: this{}, other{}", GetOwner()->Transform()->WorldPosition().ToString(), pCollider->GetOwner()->Transform()->WorldPosition().ToString()) <<std::endl;
    }
    void Collider::SetOffset(const Vector2f& centerOffset)
    {
        m_Offset = centerOffset;
    }
    void Collider::SetOffset(float xOffset, float yOffset)
    {
        SetOffset(Vector2f{xOffset, yOffset});
    }
    Vector2f Collider::GetOffset() const
    {
        return m_Offset;
    }
    bool Collider::CheckCollision(const SpecificColliderPtr& pCollider)
    {
        bool collided = false;
        auto l = [this, &collided]<cDerivedComponentPointer T>(const T pCol){ collided = this->CheckCollision(pCol);};
        InvokeColliderFunction(l, pCollider, ColliderPtrTypes{});
        return collided;
    }
    void Collider::ResolveCollision(const SpecificColliderPtr& pCollider)
    {
        auto l = [this]<cDerivedComponentPointer T>(const T pCol){ this->ResolveCollision(pCol);};
        InvokeColliderFunction(l, pCollider, ColliderPtrTypes{});
    }
    void Collider::HandleCollisionResult(Collider* pOtherCollider, bool collided, bool wasAlreadyColliding) const
    {
        if (collided)
        {
            if (m_IsTrigger)
            {
                if (wasAlreadyColliding) GetOwner()->OnTrigger(pOtherCollider);
                else                     GetOwner()->OnTriggerStart(pOtherCollider);
            }
            else
            {
                if (wasAlreadyColliding) GetOwner()->OnCollision(pOtherCollider);
                else                     GetOwner()->OnCollisionStart(pOtherCollider);
            }
        }
        else
        {
            if (wasAlreadyColliding)
            {
                if (m_IsTrigger) GetOwner()->OnTriggerEnd(pOtherCollider);
                else             GetOwner()->OnCollisionEnd(pOtherCollider);
            }
        }
    }
    void Collider::SetIsTrigger(bool isTrigger)
    {
        m_IsTrigger = isTrigger;
    }
    void Collider::ToggleIsTrigger()
    {
        m_IsTrigger = !m_IsTrigger;
    }
    bool Collider::IsTrigger() const
    {
        return m_IsTrigger;
    }
    const Collider::SpecificColliderPtr& Collider::GetSpecificCollider() const
    {
        return m_pCollider;
    }
}
