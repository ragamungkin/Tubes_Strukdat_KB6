#pragma once

#include <SDL.h>
#include "../libs/imgui/imgui.h"

/**
 * ============================================================================
 * INTERFACE DASAR EASTER EGG (GIMMICK)
 * ============================================================================
 * Mahasiswa WAJIB membuat class turunan dari EasterEgg untuk setiap aksi visual.
 * Memanfaatkan Polimorfisme C++ agar kode rapi dan modular.
 */
class EasterEgg {
public:
    virtual ~EasterEgg() = default;

    // Fungsi yang akan dipanggil setiap frame untuk me-render tampilan visual pada UI
    virtual void renderUI(SDL_Renderer* renderer) = 0;

    // (OPSIONAL) Dipanggil SEKALI setiap kali kata pemicu dicari.
    // Dipakai untuk memulai ulang efek (reset timer, animasi, bunyikan suara).
    // Default: tidak melakukan apa-apa, jadi subclass lain tidak wajib mengisinya.
    virtual void onTrigger() {}
};