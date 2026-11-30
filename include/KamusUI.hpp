
#pragma once

#include "../libs/imgui/imgui.h"

class KamusUI {
public:
    // Tema TikTok: hitam, cyan, merah-pink
    static void pasangTema() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 10.0f;
        style.FrameRounding = 6.0f;
        style.FrameBorderSize = 1.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]      = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
        colors[ImGuiCol_Text]          = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
        colors[ImGuiCol_Border]        = ImVec4(0.15f, 0.96f, 0.93f, 0.90f);
        colors[ImGuiCol_FrameBg]       = ImVec4(0.12f, 0.10f, 0.18f, 1.00f);
        colors[ImGuiCol_Button]        = ImVec4(0.99f, 0.17f, 0.33f, 1.00f);
        colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 0.35f, 0.50f, 1.00f);
        colors[ImGuiCol_ButtonActive]  = ImVec4(0.15f, 0.96f, 0.93f, 1.00f);
    }
};
