// Uji CustomHashMap tanpa GUI.
// Kompilasi (dari root repo, Linux/macOS/MSYS2):
//   g++ -std=c++17 -Wall -Wextra -Iinclude -Ilibs -Ilibs/imgui $(pkg-config --cflags sdl2) tests/test_hashmap.cpp -o test_hashmap
//   ./test_hashmap
#include <iostream>
#include <string>
#include "HashMap.hpp"

static int failed = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "  [GAGAL] " #cond " (baris " << __LINE__ << ")\n"; ++failed; } } while (0)

// EasterEgg palsu untuk menghitung berapa kali objek dihapus
static int aliveCount = 0;
class DummyEgg : public EasterEgg {
public:
    DummyEgg()  { ++aliveCount; }
    ~DummyEgg() override { --aliveCount; }
    void renderUI(SDL_Renderer*) override {}
};

static bool isPrime(int n) {
    if (n < 2) return false;
    for (int i = 2; i * i <= n; ++i) if (n % i == 0) return false;
    return true;
}

int main() {
    std::string tr; EasterEgg* eg = nullptr;

    std::cout << "1. insert & search dasar\n";
    {
        CustomHashMap m;
        CHECK(m.insert("rizz", "daya tarik", nullptr));
        CHECK(m.insert("sigma", "mandiri", nullptr));
        CHECK(m.getSize() == 2);
        CHECK(m.search("rizz", tr, eg) && tr == "daya tarik");
        CHECK(m.search("sigma", tr, eg) && tr == "mandiri");
    }

    std::cout << "2. case-insensitive & spasi pinggir\n";
    {
        CustomHashMap m;
        m.insert("Fanum Tax", "palak makanan teman", nullptr);
        CHECK(m.search("fanum tax", tr, eg));
        CHECK(m.search("  FANUM TAX ", tr, eg));
        CHECK(m.getSize() == 1);
    }

    std::cout << "3. kata tidak ada / input kosong tidak crash\n";
    {
        CustomHashMap m;
        m.insert("rizz", "daya tarik", nullptr);
        tr = "tidak berubah";
        CHECK(!m.search("tidakada", tr, eg));
        CHECK(!m.search("", tr, eg));
        CHECK(!m.search("   ", tr, eg));
        CHECK(tr == "tidak berubah");
        CHECK(!m.insert("", "x", nullptr));
        CHECK(m.getSize() == 1);
    }

    std::cout << "4. duplikat key memperbarui, bukan menambah\n";
    {
        CustomHashMap m;
        CHECK(m.insert("edge", "lama", nullptr));
        CHECK(!m.insert("EDGE", "baru", nullptr));
        CHECK(m.getSize() == 1);
        CHECK(m.search("edge", tr, eg) && tr == "baru");
    }

    std::cout << "5. rehash: 200 kata, semua tetap ketemu\n";
    {
        CustomHashMap m;
        int cap0 = m.getCapacity();
        for (int i = 0; i < 200; ++i)
            m.insert("kata" + std::to_string(i), "arti" + std::to_string(i), nullptr);
        CHECK(m.getSize() == 200);
        CHECK(m.getCapacity() > cap0);
        CHECK(isPrime(m.getCapacity()));
        CHECK(m.loadFactor() <= 0.75);
        bool semuaAda = true;
        for (int i = 0; i < 200; ++i) {
            if (!m.search("kata" + std::to_string(i), tr, eg) || tr != "arti" + std::to_string(i))
                semuaAda = false;
        }
        CHECK(semuaAda);
        int total = 0;
        for (int i = 0; i < m.getCapacity(); ++i) total += m.bucketLength(i);
        CHECK(total == 200);
        std::cout << "   kapasitas akhir = " << m.getCapacity()
                  << ", load factor = " << m.loadFactor() << "\n";
    }

    std::cout << "6. pemilik gimmick: destruktor men-delete semuanya\n";
    {
        CustomHashMap m(true);
        for (int i = 0; i < 30; ++i) m.insert("k" + std::to_string(i), "v", new DummyEgg());
        CHECK(aliveCount == 30);
    }
    CHECK(aliveCount == 0);

    std::cout << "7. dua map berbagi gimmick, tidak double free\n";
    {
        CustomHashMap pemilik(true), bukanPemilik(false);
        DummyEgg* e = new DummyEgg();
        pemilik.insert("rizz", "daya tarik", e);
        bukanPemilik.insert("daya tarik", "rizz", e);
        CHECK(aliveCount == 1);
    }
    CHECK(aliveCount == 0);

    std::cout << "8. update key lama men-delete gimmick lama (pemilik)\n";
    {
        CustomHashMap m(true);
        m.insert("sigma", "a", new DummyEgg());
        m.insert("sigma", "b", new DummyEgg());
        CHECK(aliveCount == 1);
    }
    CHECK(aliveCount == 0);

    if (failed == 0) std::cout << "\nSEMUA TES LULUS\n";
    else             std::cout << "\n" << failed << " CHECK GAGAL\n";
    return failed == 0 ? 0 : 1;
}
