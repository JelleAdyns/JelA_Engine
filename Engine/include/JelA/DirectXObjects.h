#ifndef DIRECTXOBJECTS_H
#define DIRECTXOBJECTS_H
#include "Misc/Defines.h"
#include "Misc/HResultHandler.h"
#include <functional>

#include "Structs.h"

namespace jela
{
    struct Matrix3X3;
    struct Rectf;
}

namespace jela::DX
{
    class DeviceGI;
    class Device2D;
    class Device3D;
    class SwapChain;

    class TransformStack final
    {
    public:
        void Push();
        void Pop();
        void Translate(float xTranslation, float yTranslation);
        void Rotate(float angle, float xPivotPoint, float yPivotPoint);
        void Scale(float xScale, float yScale, float xPointToScaleFrom, float yPointToScaleFrom);
        void ApplyMatrix(const Matrix3X3& matrix);

        bool IsDirty() const { return m_TransformChanged; }
        D2D1::Matrix3x2F UseMatrix() const;

    private:
        std::vector<D2D1::Matrix3x2F> m_VecTransformMatrices{};
        mutable bool m_TransformChanged {false};
    };


    template <typename T>
        requires std::is_base_of_v<IUnknown, T>
    class DXObject
    {
    public:
        virtual ~DXObject() { SafeRelease(&m_pDObject); };

        DXObject(const DXObject& other) = delete;
        DXObject(DXObject&& other) noexcept = delete;
        DXObject& operator=(const DXObject& other) = delete;
        DXObject& operator=(DXObject&& other) noexcept = delete;

        virtual bool IsInValidState() const { return m_pDObject; }
        virtual bool IsInFaultyState() const { return !m_pDObject; }

        T*  get() const { return m_pDObject; }

    protected:
        DXObject() = default;
        void Init(T* pointerToOwn) { m_pDObject = pointerToOwn;}

    private:
        T* m_pDObject;
    };
    template <typename T>
        requires std::is_base_of_v<IUnknown, T>
    class DXPipelineObject : public DXObject<T>
    {
    public:
        ~DXPipelineObject() override = default;

        bool IsInValidState() const override { return m_HrState.Succeeded() && DXObject<T>::IsInValidState(); }
        bool IsInFaultyState() const override { return m_HrState.Failed() || DXObject<T>::IsInFaultyState();; }

    protected:
        DXPipelineObject() = default;
        HResultHandler& StartHResult(const tstring& message) const { return m_HrState = HResultHandler{S_OK, message}; }

    private:
        mutable HResultHandler m_HrState{E_FAIL}; // Faulty state by default. If StartHResult was never called, we know something went wrong
    };

    class Debug final: public DXPipelineObject<IDXGIDebug1>
    {
#ifdef _DEBUG
    public:
        Debug();
        ~Debug() override;
#endif
    };

    class Factory2D final: public DXPipelineObject<ID2D1Factory1>
    {
    public:
        Factory2D();
    };

    class DeviceGI final: public DXPipelineObject<IDXGIDevice1>
    {
    public:
        explicit DeviceGI(const Device3D& device3D);
    };

    class Device3D final: public DXPipelineObject<ID3D11Device5>
    {
    public:
        Device3D();
        ~Device3D() override;

        void SetViewport() const;
        bool HasFlag(D3D11_CREATE_DEVICE_FLAG flagToCheck) const;

        HResultHandler QueryGIDevice(IDXGIDevice1*& pGIDevice) const;
        HResultHandler CreateSwapChain(IDXGIFactory2* pGIFactory, const DXGI_SWAP_CHAIN_DESC1& swapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC& fullscreenDesc, IDXGISwapChain1*& pSwapChain) const;

    private:
        ID3D11DeviceContext* m_pD3DDeviceContext{nullptr};
        uint32_t m_CreateDeviceFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    };

    class Device2D final: public DXPipelineObject<ID2D1Device>
    {
    public:
        explicit Device2D(const Factory2D&, const DeviceGI&);
    };

    class DeviceContext2D final: public DXPipelineObject<ID2D1DeviceContext>
    {
    public:
        explicit DeviceContext2D(const Device2D& device2D);
        ~DeviceContext2D() override;

        void ReleaseBuffers();
        void SetBackgroundColor(Color newColor);
        void SetDrawColor(Color newColor) const;
        HResultHandler Draw(const std::function<void()>& drawer) const;

        void PushTransform();
        void PopTransform();
        void Translate(float xTranslation, float yTranslation);
        void Rotate(float angle, float xPivotPoint, float yPivotPoint);
        void Scale(float xScale, float yScale, float xPointToScaleFrom, float yPointToScaleFrom);
        void ApplyMatrix(const Matrix3X3& matrix);

        void DrawLine(float firstX, float firstY, float secondX, float secondY, float lineThickness = 1.f, ID2D1StrokeStyle1* pStrokeStyle = nullptr) const;

        void DrawRectangle(float left, float top, float right, float bottom, float lineThickness = 1.f, ID2D1StrokeStyle1* pStrokeStyle = nullptr) const;
        void FillRectangle(float left, float top, float right, float bottom) const;

        void DrawRoundedRect(float left, float top, float right, float bottom, float radiusX, float radiusY, float lineThickness = 1.f, ID2D1StrokeStyle1* pStrokeStyle = nullptr) const;
        void FillRoundedRect(float left, float top, float right, float bottom, float radiusX, float radiusY) const;

        void DrawEllipse(float centerX, float centerY, float radiusX, float radiusY, float lineThickness = 1.f, ID2D1StrokeStyle1* pStrokeStyle = nullptr) const;
        void FillEllipse(float centerX, float centerY, float radiusX, float radiusY) const;

        void DrawGeometry(ID2D1PathGeometry* pGeo, float lineThickness = 1.f, ID2D1StrokeStyle1* pStrokeStyle = nullptr) const;
        void FillGeometry(ID2D1PathGeometry* pGeo) const;

        void DrawString(const std::wstring& textToDisplay, float left, float top, float right, float bottom, IDWriteTextFormat* pTextFormat) const;
        void DrawTexture(ID2D1Bitmap* bitmap, const D2D1_RECT_F& destRect, const D2D1_RECT_F& srcRect = {}, float opacity = 1.f) const;

        Rectf GetSize() const;
        Color GetDrawColor() const;
        Color GetBackgroundColor() const;

        HResultHandler CreateBitmapFromWicBitmap(IWICFormatConverter* pConverter, ID2D1Bitmap1*& pBitmap) const;
        HResultHandler SetTargetBitmap(const SwapChain& swapChain);

    private:
        void SetTransform() const;

        ID2D1Bitmap1* m_pDTargetBitmap{nullptr};
        ID2D1Bitmap1* m_pDGameBitmap{nullptr};
        ID2D1SolidColorBrush* m_pDColorBrush{nullptr};
        D2D1_COLOR_F m_BGColor{D2D1::ColorF::Black };
        TransformStack m_TransformStack{};
    };

    class SwapChain final: public DXPipelineObject<IDXGISwapChain1>
    {
    public:
        SwapChain(const Device3D& device3D, const DeviceGI& deviceGI);

        HResultHandler Resize() const;
        DXGI_FORMAT GetFormat() const;
        IDXGISurface* GetBackBuffer() const;
        HResultHandler Present() const;

    private:
        UINT m_CurrentWidth{0};
        UINT m_CurrentHeight{0};
        DXGI_FORMAT m_Format{DXGI_FORMAT_B8G8R8A8_UNORM}; // this is the most common swapchain format
    };

    struct DXHandler
    {
        DXHandler()
        : dDeviceGI{dDevice3D}
        , dDevice2D{dFactory2D, dDeviceGI}
        , dDeviceContext2D{dDevice2D}
        , dSwapChain{dDevice3D, dDeviceGI}
        {
            HResultHandler hr {S_OK, _T("jela::DX::DXHandler ctor")};
            hr = ResizeWindow();
        }

        // Default constructed
#ifdef _DEBUG
        Debug                       dDebug{};
#endif
        Device3D                    dDevice3D{};
        Factory2D                   dFactory2D{};

        // constructed in default DXHandler constructor
        DeviceGI                    dDeviceGI;
        Device2D                    dDevice2D;
        DeviceContext2D             dDeviceContext2D;
        SwapChain                   dSwapChain;

        bool IsValid() const
        {
            return dDevice3D.IsInValidState() &&
                dFactory2D.IsInValidState() &&
                dDeviceGI.IsInValidState() &&
                dDevice2D.IsInValidState() &&
                dSwapChain.IsInValidState()
#ifdef _DEBUG
                && dDebug.IsInValidState()
#endif
                    ;
        }

        HResultHandler ResizeWindow()
        {
            HResultHandler hr{S_OK, _T("jela::DX::DXHandler ResizeWindow")};

            if (dSwapChain.IsInFaultyState()) return E_FAIL;

            dDeviceContext2D.ReleaseBuffers();
            hr = dSwapChain.Resize();
            if (hr.Failed()) return hr;

            hr = dDeviceContext2D.SetTargetBitmap(dSwapChain);

            if (hr.Failed()) return hr;

            dDevice3D.SetViewport();
            return hr;
        }
    };
}


#endif //DIRECTXOBJECTS_H
