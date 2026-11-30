/*
 * Demo Easter Egg: menguji subclass EasterEgg + CustomHashMap TANPA menyentuh
 * src/main.cpp (supaya tidak bentrok dengan pekerjaan Anggota 3 / GUI).
 *
 * Kompilasi (dari root repo, Linux/macOS/MSYS2):
 *   mkdir -p bin
 *   g++ -std=c++17 -Wall -Wextra -O2 -Iinclude -Ilibs -Ilibs/imgui $(pkg-config --cflags sdl2) \
 *       tests/egg_demo.cpp libs/imgui/imgui.cpp libs/imgui/imgui_draw.cpp libs/imgui/imgui_tables.cpp \
 *       libs/imgui/imgui_widgets.cpp libs/imgui/imgui_impl_sdl2.cpp libs/imgui/imgui_impl_sdlrenderer2.cpp \
 *       $(pkg-config --libs sdl2) -ldl -o bin/egg_demo
 *   ./bin/egg_demo
 *
 * Opsional (pengujian otomatis): ./bin/egg_demo --selftest 120
 *   -> otomatis mencari "skibidi" lalu keluar sendiri setelah 120 frame.
 */
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <SDL.h>
#include "../libs/imgui/imgui.h"
#include "../libs/imgui/imgui_impl_sdl2.h"
#include "../libs/imgui/imgui_impl_sdlrenderer2.h"
#include "HashMap.hpp"
#include "EasterEggs.hpp"

int main(int argc, char* argv[]) {
    int selfTestFrames = 0;
    if (argc >= 3 && std::strcmp(argv[1], "--selftest") == 0)
        selfTestFrames = std::atoi(argv[2]);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "Error SDL_Init: " << SDL_GetError() << std::endl;
        return -1;
    }
    SDL_Window* window = SDL_CreateWindow("Easter Egg Demo",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 560, SDL_WINDOW_RESIZABLE);
    if (!window) { std::cerr << "Error window: " << SDL_GetError() << std::endl; return -1; }

    // Coba renderer GPU dulu; kalau gagal pakai renderer software
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) { std::cerr << "Error renderer: " << SDL_GetError() << std::endl; return -1; }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    {   // blok ini membatasi umur kamus; destruktornya men-delete semua egg
        CustomHashMap kamus(true);   // true = map ini PEMILIK egg
        kamus.insert("skibidi", "tidak jelas / absurd (dari meme Skibidi Toilet)",
                     new TextShakeEasterEgg("SKIBIDI!!"));
        kamus.insert("rizz", "daya tarik / kemampuan merayu",
                     new TextShakeEasterEgg("W RIZZ"));
        kamus.insert("sigma", "mandiri, tidak ikut-ikutan arus",
                     new TextShakeEasterEgg("SIGMA GRINDSET", 40.0f));

        char        input[64] = "";
        std::string hasil;
        bool        belumAda = false;
        EasterEgg*  egg = nullptr;   // dimiliki kamus, jangan di-delete di sini

        auto cari = [&](const std::string& kata) {
            std::string tr; EasterEgg* g = nullptr;
            if (kamus.search(kata, tr, g)) {
                hasil = tr; egg = g; belumAda = false;
                if (egg) egg->onTrigger();      // mulai ulang efek
            } else {
                hasil.clear(); egg = nullptr; belumAda = true;
            }
        };

        bool done = false;
        int  frame = 0;
        while (!done) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL2_ProcessEvent(&event);
                if (event.type == SDL_QUIT) done = true;
            }

            ImGui_ImplSDLRenderer2_NewFrame();
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();

            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Demo", nullptr,
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

            ImGui::Text("Coba kata: skibidi, rizz, sigma");
            bool enter = ImGui::InputText("##kata", input, sizeof(input),
                                          ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::SameLine();
            if (ImGui::Button("Cari") || enter) cari(input);

            if (selfTestFrames > 0 && frame == 1) cari("skibidi");   // hanya mode selftest

            if (belumAda) ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Kata tidak terdaftar.");
            if (!hasil.empty()) ImGui::TextWrapped("Arti: %s", hasil.c_str());

            ImGui::Separator();
            ImGui::Text("Area Gimmick:");
            if (egg) egg->renderUI(renderer);   // POLIMORFISME: tipe asli tidak perlu diketahui

            ImGui::End();

            ImGui::Render();
            SDL_SetRenderDrawColor(renderer, 20, 20, 30, 255);
            SDL_RenderClear(renderer);
            ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
            SDL_RenderPresent(renderer);

            ++frame;
            if (selfTestFrames > 0 && frame >= selfTestFrames) done = true;
        }
    }   // <- kamus keluar scope di sini: semua egg di-delete oleh hash map

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    std::cout << "Selesai tanpa crash." << std::endl;
    return 0;
}