#include "menu.hpp"

#include <Windows.h>
#include <GL/gl.h>

#include <atomic>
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

    // Mettre true pour tester : le menu est visible des le lancement
    constexpr bool kStartVisible = true;

    // =====================================================
    // CLICK THROUGH
    // =====================================================

    void SetClickThrough(bool enabled)
    {
        if (!g_hwnd)
            return;

        LONG_PTR exStyle = GetWindowLongPtr(g_hwnd, GWL_EXSTYLE);

        // Toujours layered (sinon fenetre noire)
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

        SetClickThrough(!visible);

        if (!g_window)
            return;

        glfwSetInputMode(g_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

        if (visible)
        {
            // Sans focus, ImGui ne recoit pas la souris / le clavier
            glfwFocusWindow(g_window);
        }
        else if (g_prevForeground && IsWindow(g_prevForeground))
        {
            SetForegroundWindow(g_prevForeground);
            g_prevForeground = nullptr;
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

        ImGui::SetNextWindowPos(
            ImVec2(30.0f, 30.0f),
            ImGuiCond_Always
        );

        ImGui::SetNextWindowSize(
            ImVec2(380.0f, 260.0f),
            ImGuiCond_Always
        );

        ImGui::Begin(
            "Terraria Overlay",
            nullptr,
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize
        );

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

        // Etat initial (apres l'init d'ImGui, car SetMenuVisible touche a la fenetre)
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