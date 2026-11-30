
#pragma once

#include <string>
#include <cmath>
#include <SDL.h>
#include <SDL_image.h>
#include "EasterEgg.hpp"

// Class dasar untuk Easter Egg yang menggunakan gambar
class ImageEasterEgg : public EasterEgg {
protected:
    SDL_Texture* texture;
    Uint32 startMs;
    bool started;

public:
    ImageEasterEgg(SDL_Renderer* renderer, const std::string& path)
        : texture(nullptr), startMs(0), started(false) {

        texture = IMG_LoadTexture(renderer, path.c_str());

        if (texture == nullptr) {
            SDL_Log("Gagal memuat gambar %s: %s",
                    path.c_str(), IMG_GetError());
        }
    }

    virtual ~ImageEasterEgg() {
        if (texture != nullptr) {
            SDL_DestroyTexture(texture);
        }
    }

    void onTrigger() override {
        startMs = SDL_GetTicks();
        started = true;
    }

    void drawImage(float width, float height,
                   float offsetX = 0, float offsetY = 0) {

        if (texture == nullptr) {
            ImGui::Text("Gambar gagal dimuat.");
            return;
        }

        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImDrawList* draw = ImGui::GetWindowDrawList();

        ImVec2 imageSize(width, height);

        draw->AddImage(
            (ImTextureID)texture,
            ImVec2(pos.x + offsetX, pos.y + offsetY),
            ImVec2(pos.x + offsetX + width,
                   pos.y + offsetY + height)
        );

        ImGui::Dummy(imageSize);
    }

    float elapsedTime() {
        if (!started) onTrigger();

        return (SDL_GetTicks() - startMs) / 1000.0f;
    }
};

// 1. SKIBIDI: gambar bergoyang
class SkibidiEasterEgg : public ImageEasterEgg {
public:
    SkibidiEasterEgg(SDL_Renderer* renderer)
        : ImageEasterEgg(renderer, "assets/skibidi.jpg") {}

    void renderUI(SDL_Renderer* renderer) override {
        (void)renderer;

        float t = elapsedTime();

        float dx = std::sin(t * 8.0f) * 8.0f;
        float dy = std::cos(t * 10.0f) * 5.0f;

        ImGui::Text("SKIBIDI MODE!");
        drawImage(180, 180, dx, dy);
    }
};

// 2. RIZZ: gambar membesar dan mengecil
class RizzEasterEgg : public ImageEasterEgg {
public:
    RizzEasterEgg(SDL_Renderer* renderer)
        : ImageEasterEgg(renderer, "assets/Rizz.jpg") {}

    void renderUI(SDL_Renderer* renderer) override {
        (void)renderer;

        float t = elapsedTime();

        float scale = 1.0f + std::sin(t * 4.0f) * 0.08f;
        float size = 180.0f * scale;

        ImGui::Text("W RIZZ ACTIVATED!");
        drawImage(size, size);
    }
};

// 3. SIGMA: gambar bergerak naik-turun
class SigmaEasterEgg : public ImageEasterEgg {
public:
    SigmaEasterEgg(SDL_Renderer* renderer)
        : ImageEasterEgg(renderer, "assets/Sigma.jpg") {}

    void renderUI(SDL_Renderer* renderer) override {
        (void)renderer;

        float t = elapsedTime();

        float dy = std::sin(t * 3.0f) * 12.0f;

        ImGui::Text("SIGMA GRINDSET!");
        drawImage(180, 180, 0, dy);
    }
};
