#define GL_SILENCE_DEPRECATION
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <ctime>

#include "config.h"
#include "types.h"
#include "utils.h"
#include "game.h"
#include "render.h"

int main()
{
    if (!glfwInit()) return -1;
    const char* glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "CYBER_INFILTRATOR // C++ PORT", nullptr, nullptr);
    if (!window) return -1;

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Dark Style
    ImGui::StyleColorsDark();
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = ImVec4(0,0,0,0); // Transparent windows by default

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // Initialize Game
    GameContext game;
    srand(time(NULL));
    GenerateLevel(game);

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        
        float dt = io.DeltaTime;

        UpdateGame(game, dt);

        HandleInput(game);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImVec2 displaySize = io.DisplaySize;
        float centerX = displaySize.x * 0.5f;
        float centerY = displaySize.y * 0.5f;
        ImDrawList* bgDraw = ImGui::GetBackgroundDrawList();

        // Render Game
        RenderGame(game, bgDraw, displaySize, centerX, centerY);

        // Render Hacking UI
        RenderHackingUI(game, centerX, centerY);

        // Render HUD
        RenderHUD(game, displaySize);

        // Render End Screen
        RenderEndScreen(game, displaySize, centerX, centerY, bgDraw);

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
