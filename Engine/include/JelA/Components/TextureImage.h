#ifndef TEXTURECOMPONENT_H
#define TEXTURECOMPONENT_H
#include "Component.h"
#include "JelA/Managers/ResourceManager.h"
#include "JelA/Structs.h"

namespace jela
{
    class RectTransform;

    class TextureImage : public Component
    {
    public:

        static inline std::optional<size_t> MAX_AMOUNT{};

        TextureImage() = default;
        explicit TextureImage(const tstring& textureName);

        void Init() override;
        const ResourcePtr<Texture>& GetManagedTexture() const;
        const Texture* GetTexture() const;

        Rectf GetDestRect() const;
        Rectf GetSourceRect() const;
        void SetTexture(const tstring& textureName);
        void SetSourceRectPos(float x, float y);
        void SetSourceRectPos(Vector2f newPos);
        void SetSourceRectSize(float width, float height);
        void SetSourceRectSize(Vector2f size);
        void SetSourceRect(Rectf);
        void UseSourceRectSize();
        void UseTextureSize();

    private:
        ResourcePtr<Texture> m_pTexture{};
        RectTransform* m_pRectTransform{};
        Rectf m_SourceRect{};
        Vector2f m_DestSize{};
        bool m_UseSourceRectSize{false};
    };

} // jela

#endif //TEXTURECOMPONENT_H
