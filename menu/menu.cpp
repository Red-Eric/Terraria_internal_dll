#include "menu.hpp"

#include <Windows.h>
#include <GL/gl.h>

#include <atomic>
#include <cfloat>
#include <iostream>

#define GLFW_EXPOSE_NATIVE_WIN32

#include "../dependencies/glfw/include/glfw3.h"
#include "../dependencies/glfw/include/glfw3native.h"

#include "../dependencies/imgui/imgui.h"
#include "../dependencies/imgui/backends/imgui_impl_glfw.h"
#include "../dependencies/imgui/backends/imgui_impl_opengl3.h"

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")

#pragma comment(lib, "dependencies/glfw/lib/glfw3.lib")

namespace
{
    GLFWwindow* g_window = nullptr;
    HWND g_hwnd = nullptr;

    // Fenetre (Terraria) qui avait le focus avant l'ouverture du menu
    HWND g_prevForeground = nullptr;

    std::atomic<bool> g_running = false;
    std::atomic<bool> g_stopRequested = false;

    bool g_menuVisible = false;

    // Etat actuel du click-through (-1 = inconnu, force la 1ere application)
    int g_clickThrough = -1;

    // Rectangle du menu ImGui (coordonnees client, mis a jour a chaque frame)
    bool  g_menuRectValid = false;
    ImVec2 g_menuPos = ImVec2(0.0f, 0.0f);
    ImVec2 g_menuSize = ImVec2(0.0f, 0.0f);

    // Marge autour du menu (pour attraper les bords de redimensionnement)
    constexpr float kMenuHoverPadding = 8.0f;

    // Mettre true pour tester : le menu est visible des le lancement
    constexpr bool kStartVisible = true;

    // =====================================================
    // CLICK THROUGH
    // =====================================================

    void SetClickThrough(bool enabled)
    {
        if (!g_hwnd)
            return;

        if (g_clickThrough == (enabled ? 1 : 0))
            return;

        g_clickThrough = enabled ? 1 : 0;

        LONG_PTR exStyle = GetWindowLongPtr(g_hwnd, GWL_EXSTYLE);

        exStyle |= WS_EX_LAYERED;

        if (enabled)
            exStyle |= WS_EX_TRANSPARENT;
        else
            exStyle &= ~WS_EX_TRANSPARENT;

        SetWindowLongPtr(g_hwnd, GWL_EXSTYLE, exStyle);

        // OBLIGATOIRE avec WS_EX_LAYERED
        SetLayeredWindowAttributes(g_hwnd, 0, 255, LWA_ALPHA);

        SetWindowPos(
            g_hwnd,
            HWND_TOPMOST,
            0, 0, 0, 0,
            SWP_NOMOVE |
            SWP_NOSIZE |
            SWP_NOACTIVATE |
            SWP_FRAMECHANGED
        );
    }

    // Decide a chaque frame si les clics traversent vers le jeu :
    //  - menu cache                      -> traverse
    //  - souris sur le menu / drag actif -> capte
    //  - souris ailleurs                 -> traverse (le jeu recoit le clic et le focus)
    void UpdateClickThrough()
    {
        if (!g_hwnd)
            return;

        if (!g_menuVisible)
        {
            SetClickThrough(true);
            return;
        }

        POINT pt{};
        GetCursorPos(&pt);
        ScreenToClient(g_hwnd, &pt);

        bool overMenu = false;

        if (g_menuRectValid)
        {
            overMenu =
                pt.x >= g_menuPos.x - kMenuHoverPadding &&
                pt.x <= g_menuPos.x + g_menuSize.x + kMenuHoverPadding &&
                pt.y >= g_menuPos.y - kMenuHoverPadding &&
                pt.y <= g_menuPos.y + g_menuSize.y + kMenuHoverPadding;
        }

        // Pendant un drag / resize, on reste capture meme si la souris
        // sort momentanement du rectangle
        const ImGuiIO& io = ImGui::GetIO();

        const bool dragging =
            io.WantCaptureMouse &&
            (io.MouseDown[0] || io.MouseDown[1]);

        SetClickThrough(!(overMenu || dragging));
    }

    // =====================================================
    // MENU VISIBILITY
    // =====================================================

    void SetMenuVisible(bool visible)
    {
        if (visible && !g_menuVisible)
        {
            // Memorise la fenetre active (Terraria) pour lui rendre le focus apres
            HWND fg = GetForegroundWindow();
            g_prevForeground = (fg != g_hwnd) ? fg : nullptr;
        }

        g_menuVisible = visible;

        if (!g_window)
            return;

        glfwSetInputMode(g_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

        if (visible)
        {
            // Sans focus, ImGui ne recoit pas le clavier au debut
            glfwFocusWindow(g_window);
        }
        else
        {
            g_menuRectValid = false;

            SetClickThrough(true);

            if (g_prevForeground && IsWindow(g_prevForeground))
            {
                SetForegroundWindow(g_prevForeground);
                g_prevForeground = nullptr;
            }
        }
    }

    // =====================================================
    // INSERT KEY
    // =====================================================

    void HandleInsertKey()
    {
        static bool previousState = false;

        bool currentState =
            (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;

        if (currentState && !previousState)
        {
            SetMenuVisible(!g_menuVisible);
        }

        previousState = currentState;
    }

    // =====================================================
    // IMGUI MENU
    // =====================================================

    void RenderMenu()
    {
        if (!g_menuVisible)
            return;

        // Position / taille initiales seulement : ensuite l'utilisateur
        // peut deplacer (drag sur la barre de titre) et redimensionner
        // (coin bas-droit ou bords) la fenetre
        ImGui::SetNextWindowPos(
            ImVec2(30.0f, 30.0f),
            ImGuiCond_FirstUseEver
        );

        ImGui::SetNextWindowSize(
            ImVec2(380.0f, 260.0f),
            ImGuiCond_FirstUseEver
        );

        // Taille minimale
        ImGui::SetNextWindowSizeConstraints(
            ImVec2(250.0f, 150.0f),
            ImVec2(FLT_MAX, FLT_MAX)
        );

        ImGui::Begin(
            "Terraria Overlay",
            nullptr,
            ImGuiWindowFlags_NoCollapse
        );

        // Memorise le rectangle du menu pour le click-through
        g_menuPos = ImGui::GetWindowPos();
        g_menuSize = ImGui::GetWindowSize();
        g_menuRectValid = true;

        ImGui::Text("Terraria External Overlay");

        ImGui::Separator();

        ImGui::Text("Overlay status: Active");

        ImGui::Spacing();

        ImGui::BulletText("INSERT: Show / Hide menu");

        ImGui::Spacing();

        static bool testCheckbox = false;
        static float testSlider = 50.0f;

        ImGui::Checkbox("Test checkbox", &testCheckbox);

        ImGui::SliderFloat(
            "Test slider",
            &testSlider,
            0.0f,
            100.0f
        );

        ImGui::Spacing();

        if (ImGui::Button("Hide menu"))
        {
            SetMenuVisible(false);
        }

        ImGui::End();
    }

    // =====================================================
    // GLFW ERROR CALLBACK
    // =====================================================

    void GLFWErrorCallback(int error, const char* description)
    {
        std::cerr
            << "[GLFW] Error "
            << error
            << ": "
            << description
            << std::endl;
    }

    // =====================================================
    // INITIALIZE
    // =====================================================

    bool Initialize()
    {
        glfwSetErrorCallback(GLFWErrorCallback);

        if (!glfwInit())
        {
            std::cerr << "[MENU] GLFW initialization failed." << std::endl;
            return false;
        }

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();

        if (!monitor)
        {
            std::cerr << "[MENU] Monitor not found." << std::endl;
            glfwTerminate();
            return false;
        }

        const GLFWvidmode* mode = glfwGetVideoMode(monitor);

        if (!mode)
        {
            std::cerr << "[MENU] Video mode not found." << std::endl;
            glfwTerminate();
            return false;
        }

        // IMPORTANT : 1 pixel de moins en hauteur, sinon DWM le traite comme
        // du plein ecran et desactive la transparence (=> ecran noir)
        const int winWidth = mode->width;
        const int winHeight = mode->height - 1;

        // OpenGL 3.0
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);

        // Transparent framebuffer
        glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

        // Window configuration
        glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
        glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);

        glfwWindowHint(GLFW_RED_BITS, 8);
        glfwWindowHint(GLFW_GREEN_BITS, 8);
        glfwWindowHint(GLFW_BLUE_BITS, 8);
        glfwWindowHint(GLFW_ALPHA_BITS, 8);

        // Create overlay window
        g_window = glfwCreateWindow(
            winWidth,
            winHeight,
            "Terraria Overlay",
            nullptr,
            nullptr
        );

        if (!g_window)
        {
            std::cerr << "[MENU] Window creation failed." << std::endl;
            glfwTerminate();
            return false;
        }

        glfwSetWindowPos(g_window, 0, 0);

        glfwMakeContextCurrent(g_window);

        glfwSwapInterval(1);

        // Native Windows HWND
        g_hwnd = glfwGetWin32Window(g_window);

        if (!g_hwnd)
        {
            std::cerr << "[MENU] HWND not found." << std::endl;

            glfwDestroyWindow(g_window);
            g_window = nullptr;

            glfwTerminate();
            return false;
        }

        // Always on top
        SetWindowPos(
            g_hwnd,
            HWND_TOPMOST,
            0,
            0,
            winWidth,
            winHeight,
            SWP_NOACTIVATE
        );

        // Check framebuffer alpha
        int alphaBits = 0;

        glGetIntegerv(GL_ALPHA_BITS, &alphaBits);

        std::cout
            << "[MENU] Framebuffer alpha bits: "
            << alphaBits
            << std::endl;

        // ImGui initialization
        IMGUI_CHECKVERSION();

        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        // Pas de fichier imgui.ini cree dans le dossier du jeu
        io.IniFilename = nullptr;

        ImGui::StyleColorsDark();

        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowRounding = 6.0f;
        style.FrameRounding = 4.0f;
        style.GrabRounding = 4.0f;

        // GLFW backend
        if (!ImGui_ImplGlfw_InitForOpenGL(g_window, true))
        {
            std::cerr << "[MENU] ImGui GLFW initialization failed." << std::endl;

            ImGui::DestroyContext();
            glfwDestroyWindow(g_window);

            g_window = nullptr;
            g_hwnd = nullptr;

            glfwTerminate();
            return false;
        }

        // OpenGL backend
        if (!ImGui_ImplOpenGL3_Init("#version 130"))
        {
            std::cerr << "[MENU] ImGui OpenGL initialization failed." << std::endl;

            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();

            glfwDestroyWindow(g_window);

            g_window = nullptr;
            g_hwnd = nullptr;

            glfwTerminate();
            return false;
        }

        // Etat initial : click-through actif, puis visibilite choisie
        SetClickThrough(true);
        SetMenuVisible(kStartVisible);

        std::cout << "[MENU] Initialized successfully." << std::endl;

        return true;
    }

    // =====================================================
    // RENDER
    // =====================================================

    void Render()
    {
        glfwPollEvents();

        HandleInsertKey();

        if (glfwWindowShouldClose(g_window))
        {
            g_stopRequested = true;
            return;
        }

        // Click-through dynamique (souris sur le menu ou non)
        UpdateClickThrough();

        // Quand la fenetre est click-through elle ne recoit plus la position
        // de la souris : on la donne a ImGui nous-memes (survol, drag...)
        if (g_menuVisible)
        {
            POINT pt{};
            GetCursorPos(&pt);
            ScreenToClient(g_hwnd, &pt);

            ImGui::GetIO().AddMousePosEvent(
                static_cast<float>(pt.x),
                static_cast<float>(pt.y)
            );
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();

        ImGui::NewFrame();

        RenderMenu();

        ImGui::Render();

        int width = 0;
        int height = 0;

        glfwGetFramebufferSize(g_window, &width, &height);

        glViewport(0, 0, width, height);

        // Clear with transparent alpha
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(g_window);
    }

    // =====================================================
    // SHUTDOWN
    // =====================================================

    void Shutdown()
    {
        if (g_window)
        {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();

            ImGui::DestroyContext();

            glfwDestroyWindow(g_window);

            g_window = nullptr;
            g_hwnd = nullptr;
        }

        glfwTerminate();

        g_clickThrough = -1;
        g_menuRectValid = false;

        std::cout << "[MENU] Shutdown." << std::endl;
    }
}

// =====================================================
// PUBLIC API
// =====================================================

namespace Menu
{
    void Run()
    {
        if (g_running.exchange(true))
            return;

        g_stopRequested = false;

        if (!Initialize())
        {
            g_running = false;
            return;
        }

        while (!g_stopRequested)
        {
            Render();
        }

        Shutdown();

        g_running = false;
    }

    void Stop()
    {
        g_stopRequested = true;
    }
}