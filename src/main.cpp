
#include <iostream>
#include <string>
#include <cstring>
#include <SDL.h>

#include "HashMap.hpp"
#include "EasterEggs.hpp"

#include "../libs/imgui/imgui.h"
#include "../libs/imgui/imgui_impl_sdl2.h"
#include "../libs/imgui/imgui_impl_sdlrenderer2.h"
#include "../include/KamusUI.hpp"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        std::cerr << "Error SDL_Init: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_WindowFlags window_flags = (SDL_WindowFlags)(
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );

    SDL_Window* window = SDL_CreateWindow(
        "Kamus Gimmick C++ - Pure Shell",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        900,
        650,
        window_flags
    );

    if (!window) {
        std::cerr << "Error SDL_CreateWindow: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED
    );

    if (!renderer) {
        std::cerr << "Error SDL_CreateRenderer: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    KamusUI::pasangTema();

    CustomHashMap slangToBaku(true);
    CustomHashMap bakuToSlang(false);
    slangToBaku.insert("rizz", "karisma / daya tarik");
    bakuToSlang.insert("karisma", "rizz");
    KamusUI ui(&slangToBaku, &bakuToSlang);

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    // =========================================================
    // INISIALISASI HASH MAP DAN DATA EASTER EGG
    // =========================================================

    {
        CustomHashMap kamus(true);

        // Data contoh Easter Egg.
        // Nantinya dapat diganti dengan kata dari database kamus kelompok.

        kamus.insert(
            "skibidi",
            "Istilah meme absurd dari Skibidi Toilet.",
            new TextShakeEasterEgg("SKIBIDI!!")
        );

        kamus.insert(
            "rizz",
            "Kemampuan menarik perhatian atau merayu.",
            new TextShakeEasterEgg("W RIZZ")
        );

        kamus.insert(
            "sigma",
            "Istilah untuk seseorang yang mandiri.",
            new TextShakeEasterEgg("SIGMA GRINDSET", 40.0f)
        );

        char inputKata[128] = "";
        std::string hasilTerjemahan;
        EasterEgg* eggAktif = nullptr;

        bool kataDitemukan = false;
        bool sudahMencari = false;

        bool done = false;

        while (!done) {
            SDL_Event event;

            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL2_ProcessEvent(&event);

                if (event.type == SDL_QUIT)
                    done = true;

                if (event.type == SDL_WINDOWEVENT &&
                    event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window)) {
                    done = true;
                }
            }

            ImGui_ImplSDLRenderer2_NewFrame();
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();
            
            ui.draw(renderer);

            ImGui::Begin("Kamus Gimmick - Tubes Strukdat");

            ImGui::Text("Selamat Datang di Kamus Gimmick!");
            ImGui::Separator();

            ImGui::Text("Masukkan kata yang ingin dicari:");

            ImGui::SetNextItemWidth(300);

            bool tekanEnter = ImGui::InputText(
                "##inputKata",
                inputKata,
                sizeof(inputKata),
                ImGuiInputTextFlags_EnterReturnsTrue
            );

            bool tekanCari = ImGui::Button("Cari");

            if (tekanEnter || tekanCari) {
                std::string terjemahan;
                EasterEgg* gimmick = nullptr;

                if (kamus.search(inputKata, terjemahan, gimmick)) {
                    hasilTerjemahan = terjemahan;
                    eggAktif = gimmick;
                    kataDitemukan = true;
                    sudahMencari = true;

                    if (eggAktif != nullptr) {
                        eggAktif->onTrigger();
                    }
                } else {
                    hasilTerjemahan.clear();
                    eggAktif = nullptr;
                    kataDitemukan = false;
                    sudahMencari = true;
                }
            }

            ImGui::Separator();

            if (sudahMencari) {
                if (kataDitemukan) {
                    ImGui::Text("Kata ditemukan!");
                    ImGui::TextWrapped(
                        "Arti: %s",
                        hasilTerjemahan.c_str()
                    );

                    // Menampilkan Easter Egg jika kata memilikinya.
                    if (eggAktif != nullptr) {
                        ImGui::Separator();
                        ImGui::Text("EASTER EGG AKTIF!");

                        eggAktif->renderUI(renderer);
                    }
                } else {
                    ImGui::Text("Kata tidak ditemukan!");
                }
            }

            ImGui::End();

            ImGui::Render();

            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
            SDL_RenderClear(renderer);

            ImGui_ImplSDLRenderer2_RenderDrawData(
                ImGui::GetDrawData(),
                renderer
            );

            SDL_RenderPresent(renderer);
        }
    }

    // =========================================================
    // CLEANUP
    // =========================================================

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
