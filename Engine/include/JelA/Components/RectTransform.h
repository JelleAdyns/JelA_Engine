#ifndef ANCHOREDRECT_H
#define ANCHOREDRECT_H

#include "JelA/Structs.h"
#include "Transform.h"

namespace jela
{
    class RectTransform final : public Transform
    {
    public:

        static inline std::optional<size_t> MAX_AMOUNT{};

        enum class Anchor : uint8_t
        {
            Left,Right,Up,Down,
            LeftUp,RightUp,
            LeftDown,RightDown,
            Center,
            SIZE
        };
        RectTransform();
        explicit RectTransform(Vector2f size);
        RectTransform(float width, float height);

        void DrawGizmos() override;
        void Start() override;
        void SetWorldPos(float x, float y) override;
        void SetWorldPos(const Vector2f& newWorldPos) override;
        void SetLocalPos(float x, float y) override;
        void SetLocalPos(const Vector2f& newLocalPos) override;
        void SetAnchoredPos(float x, float y);
        void SetAnchoredPos(const Vector2f& newAnchoredPos);

        void SetAnchor(Anchor);
        void SetAnchor(float xMapping, float yMapping);
        void SetAnchor(const Vector2f& mapping);
        void SetPivot(Anchor);
        void SetPivot(float xMapping, float yMapping);
        void SetPivot(const Vector2f& mapping);
        void SetRectSize(float width, float height);
        void SetRectSize(const Vector2f&);

        Vector2f AnchoredPos() const;
        Vector2f GetSize() const;
        Vector2f GetRectPos();
        Rectf GetRect();

    private:
        Vector2f GetAnchorOffset(const Vector2f& anchor) const;
        void UpdateRectPos();
        constexpr static Vector2f GetAnchorMapping(Anchor);
        constexpr static bool IsLeft(Anchor);
        constexpr static bool IsRight(Anchor);
        constexpr static bool IsUp(Anchor);
        constexpr static bool IsDown(Anchor);

        constexpr static bool MATH_COORD = USE_MATHEMATICAL_COORDINATESYSTEM;
        static constexpr std::array<Vector2f, static_cast<std::size_t>(Anchor::SIZE)> m_AnchorMappings
        {
            Vector2f{0.0f, (MATH_COORD ? 0.5f : (1 - 0.5f)) },
            Vector2f{1.0f, (MATH_COORD ? 0.5f : (1 - 0.5f)) },
            Vector2f{0.5f, (MATH_COORD ? 1.0f : (1 - 1.0f)) },
            Vector2f{0.5f, (MATH_COORD ? 0.0f : (1 - 0.0f)) },
            Vector2f{0.0f, (MATH_COORD ? 1.0f : (1 - 1.0f)) },
            Vector2f{1.0f, (MATH_COORD ? 1.0f : (1 - 1.0f)) },
            Vector2f{0.0f, (MATH_COORD ? 0.0f : (1 - 0.0f)) },
            Vector2f{1.0f, (MATH_COORD ? 0.0f : (1 - 0.0f)) },
            Vector2f{0.5f, (MATH_COORD ? 0.5f : (1 - 0.5f)) },
        };
        Vector2f m_RectPos{};
        Vector2f m_Size{};

        Vector2f m_Pivot{};
        Vector2f m_Anchor{};
        Vector2f m_AnchoredPosition{};
    };

} // jela

#endif //ANCHOREDRECT_H
