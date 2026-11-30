#pragma once

#include <string>
#include <cmath>
#include "../libs/imgui/imgui.h"
#include "HashMap.hpp"
#include "EasterEgg.hpp"

class KamusUI {
private:
    CustomHashMap* slangToBaku;
    CustomHashMap* bakuToSlang;
    char inputBuf[128];
    bool slangKeBaku;
    bool sudahCari;
    bool ketemu;
    std::string hasil;
    EasterEgg* gimmick;

    void cari() {
        CustomHashMap* peta = slangKeBaku ? slangToBaku : bakuToSlang;
        sudahCari = true;
        gimmick = nullptr;
        ketemu = peta->search(inputBuf, hasil, gimmick);
    }

public:
    KamusUI(CustomHashMap* a, CustomHashMap* b) {
        slangToBaku = a;
        bakuToSlang = b;
        inputBuf[0] = '\0';
        slangKeBaku = true;
        sudahCari = false;
        ketemu = false;
        gimmick = nullptr;
    }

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

    void draw(SDL_Renderer* renderer) {
        ImGui::Begin("Kamus Gen-Z Brainrot");

        // judul berkedip
        if (std::fmod(ImGui::GetTime(), 0.6) < 0.3)
            ImGui::TextColored(ImVec4(0.15f, 0.96f, 0.93f, 1), "KAMUS BRAINROT SKIBIDI");
        else
            ImGui::TextColored(ImVec4(0.99f, 0.17f, 0.33f, 1), "KAMUS BRAINROT SKIBIDI");

        ImGui::Text("Isi kamus: %d kata | kapasitas: %d",
                    slangToBaku->getSize(), slangToBaku->getCapacity());
        ImGui::Separator();

        // switch arah
        if (ImGui::Button(slangKeBaku ? "Slang -> Baku" : "Baku -> Slang")) {
            slangKeBaku = !slangKeBaku;
            sudahCari = false;
            gimmick = nullptr;
        }

        // input + tombol cari (Enter juga bisa)
        if (ImGui::InputText("Kata", inputBuf, sizeof(inputBuf),
                             ImGuiInputTextFlags_EnterReturnsTrue)) {
            cari();
        }
        if (ImGui::Button("Cari")) {
            cari();
        }

        // hasil
        if (sudahCari) {
            ImGui::Separator();
            if (ketemu) {
                ImGui::Text("Arti: %s", hasil.c_str());
            } else {
                ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "Kata tidak ada di kamus!");
            }
        }

        // area gimmick
        ImGui::Separator();
        ImGui::Text("Area Gimmick");
        if (ketemu && gimmick != nullptr) {
            gimmick->renderUI(renderer);
        }

        ImGui::End();
    }
};