
#include <iostream>
#include <string>
#include <cstring>
#include <SDL.h>
#include <SDL_image.h>

#include "HashMap.hpp"
#include "EasterEggs.hpp"

#include "../libs/imgui/imgui.h"
#include "../libs/imgui/imgui_impl_sdl2.h"
#include "../libs/imgui/imgui_impl_sdlrenderer2.h"
#include "../include/KamusUI.hpp"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    // Inisialisasi SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        std::cerr << "Error SDL_Init: " << SDL_GetError() << std::endl;
        return -1;
    }

    // Inisialisasi SDL_image untuk gambar JPG
    if ((IMG_Init(IMG_INIT_JPG) & IMG_INIT_JPG) == 0) {
        std::cerr << "Error IMG_Init: " << IMG_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }

    // Membuat window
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
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Membuat renderer
    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED
    );

    if (!renderer) {
        std::cerr << "Error SDL_CreateRenderer: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        return -1;
    }

    // Inisialisasi ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    KamusUI::pasangTema();

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    // Scope untuk memastikan objek Easter Egg dihancurkan
    // sebelum renderer dimatikan.
    {
        CustomHashMap slangToBaku(true);
        CustomHashMap bakuToSlang(false);

        // Slang -> Baku
        slangToBaku.insert(
            "skibidi",
            "Istilah meme absurd dari Skibidi Toilet.",
            new SkibidiEasterEgg(renderer)
        );

        slangToBaku.insert(
            "rizz",
            "Karisma atau daya tarik.",
            new RizzEasterEgg(renderer)
        );

        slangToBaku.insert(
            "sigma",
            "Mandiri.",
            new SigmaEasterEgg(renderer)
        );

        // Kata slang biasa
        slangToBaku.insert("gabut", "Tidak memiliki kegiatan");
        slangToBaku.insert("mager", "Malas bergerak");
        slangToBaku.insert("baper", "Terbawa perasaan");
        slangToBaku.insert("kepo", "Ingin mengetahui urusan orang lain");
        slangToBaku.insert("curhat", "Mencurahkan isi hati");
        slangToBaku.insert("nongkrong", "Berkumpul dan bersantai");
        slangToBaku.insert("gercep", "Bergerak dengan cepat");
        slangToBaku.insert("santuy", "Santai");
        slangToBaku.insert("mantul", "Mantap betul");

        // Baku -> Slang
        bakuToSlang.insert("meme absurd", "skibidi");
        bakuToSlang.insert("karisma", "rizz");
        bakuToSlang.insert("mandiri", "sigma");
        // Kata slang biasa
        bakuToSlang.insert("tidak memiliki kegiatan", "gabut");
        bakuToSlang.insert("malas bergerak", "mager");
        bakuToSlang.insert("terbawa perasaan", "baper");
        bakuToSlang.insert("ingin mengetahui urusan orang lain", "kepo");
        bakuToSlang.insert("mencurahkan isi hati", "curhat");
        bakuToSlang.insert("berkumpul dan bersantai", "nongkrong");
        bakuToSlang.insert("bergerak dengan cepat", "gercep");
        bakuToSlang.insert("santai", "santuy");
        bakuToSlang.insert("mantap betul", "mantul");

        char inputKata[128] = "";
        std::string hasilTerjemahan;
        EasterEgg* eggAktif = nullptr;

        bool kataDitemukan = false;
        bool sudahMencari = false;
        bool slangKeBaku = true;
        bool done = false;

        // Perulangan utama aplikasi
        while (!done) {
            SDL_Event event;

            // Membaca event SDL
            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL2_ProcessEvent(&event);

                if (event.type == SDL_QUIT) {
                    done = true;
                }

                if (event.type == SDL_WINDOWEVENT &&
                    event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window)) {
                    done = true;
                }
            }

            // Memulai frame baru ImGui
            ImGui_ImplSDLRenderer2_NewFrame();
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin(
                "Kamus Gimmick - Tubes Strukdat",
                nullptr,
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
            );

            ImGui::Text("Selamat Datang di Kamus Gimmick!");
            ImGui::Separator();

            ImGui::Text("Pilih Mode Terjemahan:");

            if (ImGui::RadioButton("Slang -> Baku", slangKeBaku)) {
                slangKeBaku = true;
                sudahMencari = false;
                eggAktif = nullptr;
            }

            ImGui::SameLine();

            if (ImGui::RadioButton("Baku -> Slang", !slangKeBaku)) {
                slangKeBaku = false;
                sudahMencari = false;
                eggAktif = nullptr;
            }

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

                CustomHashMap& kamusAktif = slangKeBaku
                    ? slangToBaku
                    : bakuToSlang;

                if (kamusAktif.search(inputKata, terjemahan, gimmick)) {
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

                    // Menampilkan Easter Egg jika kata memilikinya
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

            // Menampilkan hasil rendering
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

    // Cleanup ImGui
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    // Cleanup SDL
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    IMG_Quit();
    SDL_Quit();

    return 0;
}
