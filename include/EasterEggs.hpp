#pragma once

#include <cfloat>
#include <cmath>
#include <string>
#include <SDL.h>
#include "EasterEgg.hpp"

/**
 * ============================================================================
 * KUMPULAN SUBCLASS EASTER EGG - Kelompok 6 (Gen-Z Brainrot)
 * ============================================================================
 * Semua class di sini turunan dari EasterEgg (polimorfisme).
 * Objek WAJIB dibuat dengan `new` dan diserahkan ke CustomHashMap pemilik.
 * JANGAN di-delete manual, hash map yang menghapusnya di destruktor.
 * JANGAN satu objek dipakai untuk dua kata di map pemilik (double free).
 *
 * renderUI() dipanggil tiap frame DI DALAM sebuah window ImGui yang sudah
 * dibuka oleh GUI. Jadi class di sini tidak memanggil ImGui::Begin() sendiri.
 */

// ----------------------------------------------------------------------------
// 1. TextShakeEasterEgg: teks besar yang bergoyang dan berkedip warna.
//    Tidak butuh file aset, cocok untuk kata seperti "skibidi" atau "rizz".
// ----------------------------------------------------------------------------
class TextShakeEasterEgg : public EasterEgg {
private:
    std::string text;
    float       fontSize;
    Uint32      startMs;   // waktu (ms) efek mulai, dipakai untuk animasi
    bool        started;

public:
    explicit TextShakeEasterEgg(const std::string& t, float size = 48.0f)
        : text(t), fontSize(size), startMs(0), started(false) {}

    // Mulai ulang animasi dari detik ke-0
    void onTrigger() override {
        startMs = SDL_GetTicks();
        started = true;
    }

    void renderUI(SDL_Renderer* /*renderer*/) override {
        if (!started) onTrigger();   // jaga-jaga kalau onTrigger belum dipanggil

        float t = (SDL_GetTicks() - startMs) / 1000.0f;   // detik sejak dipicu

        // Goyang: geser posisi teks dengan sin/cos berfrekuensi tinggi
        float dx = std::sin(t * 70.0f) * 6.0f;
        float dy = std::cos(t * 55.0f) * 6.0f;

        // Berkedip: ganti warna 8 kali per detik (kuning <-> pink)
        bool phase = (static_cast<int>(t * 8.0f) % 2) == 0;
        ImU32 color = phase ? IM_COL32(255, 230, 0, 255) : IM_COL32(255, 0, 200, 255);

        ImFont*     font = ImGui::GetFont();
        ImVec2      size = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str());
        ImVec2      pos  = ImGui::GetCursorScreenPos();
        ImDrawList* dl   = ImGui::GetWindowDrawList();

        // Bayangan hitam di belakang, lalu teks berwarna di depan
        dl->AddText(font, fontSize, ImVec2(pos.x + dx + 3, pos.y + dy + 3),
                    IM_COL32(0, 0, 0, 200), text.c_str());
        dl->AddText(font, fontSize, ImVec2(pos.x + dx, pos.y + dy),
                    color, text.c_str());

        // Sisakan ruang di layout ImGui supaya elemen di bawahnya tidak menimpa
        ImGui::Dummy(ImVec2(size.x + 12.0f, size.y + 12.0f));
    }
};