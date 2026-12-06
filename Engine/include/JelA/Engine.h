#ifndef ENGINE_H
#define ENGINE_H

#include <strsafe.h>

#include "Managers/ResourceManager.h"
#include "Managers/InputManager.h"
#include "Managers/RenderManager.h"
#include "Managers/SceneManager.h"
#include "GameWindow.h"


namespace jela
{
    class Engine final
    {
    public:
        Engine();
        Engine(const Engine& other) = delete;
        Engine(Engine&& other) noexcept = delete;
        Engine& operator=(const Engine& other) = delete;
        Engine& operator=(Engine&& other) noexcept = delete;

        ~Engine() = default;

        bool Init(HINSTANCE hInstance, const tstring& resourcePath, int width, int height, Color bgColor = {}, const tstring& wndwName = _T("Game"));
        int Run();
        void Shutdown();
        void Quit();

        // Setters
        void ShowMouse(bool show) const;
        void UseSystemFramerate(bool enable);
        void SetFont(const Font* pFont) const;
        void SetTextFormat(TextFormat* pTextFormat) const;
        void SetInstance(HINSTANCE hInst);
        void SetTitle(const tstring& newTitle);
        void SetWindowDimensions(int width, int height, bool refreshWindowPos = true) const;
        void SetWindowScale(float scale) const;
        void SetFrameRate(int FPS);
        void SetFixedTimeStep(float timeStep);

        // Getters
        RenderManager* RenderMngr() const;
        InputManager* InputMngr() const;
        ResourceManager* ResourceMngr() const;
        SceneManager* SceneMngr() const;
        const GameWindow* Window() const;


        float GetFixedTimeStep() const;
        float GetDeltaTime() const;
        float GetTotalTime() const;
        bool IsQuitting() const;

        static void NotifyError(HWND hWnd, const tstring& pszErrorMessage, HRESULT hrErr);
        void NotifyException(const std::string& exceptionMessage, const std::string& title = "ERROR") const;

    private:

        void SetDeltaTime(float elapsedSec);
        GameWindow::MessageResult MessageHandler(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

        //Win32
        HINSTANCE                       m_hInstance;
        LARGE_INTEGER                   m_TriggerCount{};

        //General datamembers
        tstring                         m_Title{};

        float                           m_SecondsPerFrame{};
        float                           m_FixedTimeStep{0.02f};
        float                           m_DeltaTime{};
        float                           m_TotalTime{};

        bool                            m_IsVSyncEnabled{true};
        bool                            m_IsQuitting{false};

        std::unique_ptr<GameWindow> m_pWindow{};
        std::unique_ptr<RenderManager> m_pRenderManager{};
        std::unique_ptr<ResourceManager> m_pResourceManager{};
        std::unique_ptr<SceneManager> m_pSceneManager{};
        std::unique_ptr<InputManager> m_pInputManager{};
    };
}

// Extern declaration of the Engine global
extern jela::Engine ENGINE;

#endif // !ENGINE_H