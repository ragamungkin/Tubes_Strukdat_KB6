// Suite Pengujian CustomHashMap + Cek Memory Leak (Anggota 2)
// Kompilasi tanpa SDL2 (Windows MinGW / Linux / macOS):
//   g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Ilibs -Ilibs/imgui -Itests/stubs tests/test_hashmap.cpp -o bin/test_hashmap
// Kompilasi dengan SDL2 terpasang:
//   g++ -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Ilibs -Ilibs/imgui $(pkg-config --cflags sdl2) tests/test_hashmap.cpp -o bin/test_hashmap
// Cek dengan AddressSanitizer (Linux / macOS / WSL):
//   g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude -Ilibs -Ilibs/imgui -Itests/stubs tests/test_hashmap.cpp -o bin/test_hashmap_asan
// Cek dengan Valgrind (Linux / WSL):
//   valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./bin/test_hashmap

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <new>
#include <string>
#include "HashMap.hpp"

// Deteksi otomatis bila dikompilasi dengan AddressSanitizer agar tidak bentrok
// dengan interceptor operator new/delete bawaan ASan.
#if defined(__SANITIZE_ADDRESS__)
#define HASHMAP_TEST_USING_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HASHMAP_TEST_USING_ASAN 1
#endif
#endif

// ============================================================================
// Pelacak Alokasi Heap Global (Cek Memory Leak, Double-Free, & Mismatch Delete)
// ============================================================================
struct LeakReport {
    std::size_t activeAllocs = 0;
    std::size_t activeBytes = 0;
    std::size_t totalAllocs = 0;
    std::size_t totalFrees = 0;
    std::size_t mismatchedDelete = 0;
    std::size_t invalidOrDoubleFree = 0;
};

#ifndef HASHMAP_TEST_USING_ASAN
namespace LeakTracker {
    struct Entry {
        void*       ptr;
        std::size_t size;
        bool        isArray;
    };

    static Entry*      entries = nullptr;
    static std::size_t entryCount = 0;
    static std::size_t entryCap = 0;
    static bool        enabled = false;
    static LeakReport  current;

    static void start() {
        entryCount = 0;
        current = LeakReport{};
        enabled = true;
    }

    static LeakReport stop() {
        enabled = false;
        return current;
    }

    static bool pause() {
        bool prev = enabled;
        enabled = false;
        return prev;
    }

    static void resume(bool prev) {
        enabled = prev;
    }

    static void releaseInternalBuffer() {
        enabled = false;
        std::free(entries);
        entries = nullptr;
        entryCount = 0;
        entryCap = 0;
    }

    static void recordAlloc(void* ptr, std::size_t size, bool isArray) {
        if (!enabled) return;

        if (entryCount == entryCap) {
            std::size_t newCap = (entryCap == 0) ? 256 : entryCap * 2;
            Entry* resized = static_cast<Entry*>(std::realloc(entries, newCap * sizeof(Entry)));
            if (!resized) return;
            entries = resized;
            entryCap = newCap;
        }

        entries[entryCount++] = Entry{ptr, size, isArray};
        ++current.activeAllocs;
        ++current.totalAllocs;
        current.activeBytes += size;
    }

    static void recordFree(void* ptr, bool isArray) {
        if (!enabled || ptr == nullptr) return;

        for (std::size_t i = 0; i < entryCount; ++i) {
            if (entries[i].ptr == ptr) {
                if (entries[i].isArray != isArray) {
                    ++current.mismatchedDelete;
                }
                --current.activeAllocs;
                ++current.totalFrees;
                current.activeBytes -= entries[i].size;
                entries[i] = entries[entryCount - 1];
                --entryCount;
                return;
            }
        }
        ++current.invalidOrDoubleFree;
    }
}

void* operator new(std::size_t size) {
    std::size_t allocSize = (size == 0) ? 1 : size;
    void* ptr = std::malloc(allocSize);
    if (!ptr) throw std::bad_alloc();
    LeakTracker::recordAlloc(ptr, size, false);
    return ptr;
}

void* operator new[](std::size_t size) {
    std::size_t allocSize = (size == 0) ? 1 : size;
    void* ptr = std::malloc(allocSize);
    if (!ptr) throw std::bad_alloc();
    LeakTracker::recordAlloc(ptr, size, true);
    return ptr;
}

void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    LeakTracker::recordFree(ptr, false);
    std::free(ptr);
}

void operator delete[](void* ptr) noexcept {
    if (!ptr) return;
    LeakTracker::recordFree(ptr, true);
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t) noexcept {
    if (!ptr) return;
    LeakTracker::recordFree(ptr, false);
    std::free(ptr);
}

void operator delete[](void* ptr, std::size_t) noexcept {
    if (!ptr) return;
    LeakTracker::recordFree(ptr, true);
    std::free(ptr);
}
#else
namespace LeakTracker {
    static void start() {}
    static LeakReport stop() { return LeakReport{}; }
    static bool pause() { return false; }
    static void resume(bool) {}
    static void releaseInternalBuffer() {}
}
#endif

// ============================================================================
// Utilitas Pengujian & Dummy EasterEgg
// ============================================================================
static int totalChecks = 0;
static int failedChecks = 0;

#define CHECK(cond)                                                               \
    do {                                                                          \
        ++totalChecks;                                                            \
        if (!(cond)) {                                                            \
            bool _prevTrack = LeakTracker::pause();                               \
            std::cout << "  [GAGAL] " #cond " (baris " << __LINE__ << ")\n";      \
            LeakTracker::resume(_prevTrack);                                      \
            ++failedChecks;                                                       \
        }                                                                         \
    } while (0)

static int aliveEggs = 0;

class DummyEgg : public EasterEgg {
public:
    int id;

    explicit DummyEgg(int eggId = 0) : id(eggId) { ++aliveEggs; }
    ~DummyEgg() override { --aliveEggs; }
    void renderUI(SDL_Renderer*) override {}
};

// ============================================================================
// 12 Skenario Pengujian
// ============================================================================
static void testBasicInsertAndSearch() {
    std::string tr;
    EasterEgg* eg = nullptr;

    CustomHashMap m;
    CHECK(m.insert("rizz", "daya tarik / karisma", nullptr));
    CHECK(m.insert("sigma", "mandiri dan percaya diri", nullptr));
    CHECK(m.insert("skibidi", "aneh atau kacau", nullptr));
    CHECK(m.getSize() == 3);
    CHECK(m.search("rizz", tr, eg) && tr == "daya tarik / karisma" && eg == nullptr);
    CHECK(m.search("sigma", tr, eg) && tr == "mandiri dan percaya diri");
    CHECK(m.search("skibidi", tr, eg) && tr == "aneh atau kacau");
}

static void testCaseInsensitiveAndTrim() {
    std::string tr;
    EasterEgg* eg = nullptr;

    CustomHashMap m;
    CHECK(m.insert("  Fanum Tax\t", "mengambil sebagian makanan teman", nullptr));
    CHECK(m.search("fanum tax", tr, eg) && tr == "mengambil sebagian makanan teman");
    CHECK(m.search("FANUM TAX", tr, eg));
    CHECK(m.search("\n  FaNuM TaX  \r", tr, eg));
    CHECK(m.getSize() == 1);
}

static void testMissingAndEmptyInputs() {
    std::string tr = "nilai awal";
    EasterEgg* eg = nullptr;

    CustomHashMap m;
    m.insert("mewing", "teknik posisi lidah di langit-langit mulut", nullptr);

    CHECK(!m.search("tidak_terdaftar", tr, eg));
    CHECK(!m.search("", tr, eg));
    CHECK(!m.search("   \t\n ", tr, eg));
    CHECK(tr == "nilai awal");
    CHECK(!m.insert("", "kosong", nullptr));
    CHECK(!m.insert("   ", "spasi saja", nullptr));
    CHECK(m.getSize() == 1);
}

static void testDuplicateKeyUpdate() {
    std::string tr;
    EasterEgg* eg = nullptr;

    CustomHashMap m;
    CHECK(m.insert("gyatt", "arti lama", nullptr));
    CHECK(!m.insert("GYATT", "ekspresi terkejut", nullptr));
    CHECK(m.getSize() == 1);
    CHECK(m.search("gyatt", tr, eg) && tr == "ekspresi terkejut");
}

static void testPrimeUtilities() {
    CHECK(!CustomHashMap::isPrime(-7));
    CHECK(!CustomHashMap::isPrime(0));
    CHECK(!CustomHashMap::isPrime(1));
    CHECK(CustomHashMap::isPrime(2));
    CHECK(CustomHashMap::isPrime(3));
    CHECK(!CustomHashMap::isPrime(4));
    CHECK(CustomHashMap::isPrime(11));
    CHECK(!CustomHashMap::isPrime(15));
    CHECK(CustomHashMap::isPrime(23));
    CHECK(CustomHashMap::isPrime(97));
    CHECK(!CustomHashMap::isPrime(100));

    CHECK(CustomHashMap::nextPrime(0) == 2);
    CHECK(CustomHashMap::nextPrime(2) == 2);
    CHECK(CustomHashMap::nextPrime(4) == 5);
    CHECK(CustomHashMap::nextPrime(11 * 2) == 23);
    CHECK(CustomHashMap::nextPrime(23 * 2) == 47);
    CHECK(CustomHashMap::nextPrime(47 * 2) == 97);
    CHECK(CustomHashMap::nextPrime(97 * 2) == 197);
    CHECK(CustomHashMap::nextPrime(197 * 2) == 397);
}

static void testRehashExactLoadFactorThreshold() {
    std::string tr;
    EasterEgg* eg = nullptr;

    // Kapasitas awal 11: 8/11 = 0.727 (belum rehash), 9/11 = 0.818 (rehash ke 23)
    CustomHashMap m(true, 11);
    CHECK(m.getCapacity() == 11);
    CHECK(m.getRehashCount() == 0);

    for (int i = 1; i <= 8; ++i) {
        CHECK(m.insert("batas_" + std::to_string(i), "arti_" + std::to_string(i), nullptr));
    }
    CHECK(m.getSize() == 8);
    CHECK(m.getCapacity() == 11);
    CHECK(m.getRehashCount() == 0);
    CHECK(m.loadFactor() <= CustomHashMap::getMaxLoadFactor());

    // Elemen ke-9 melewati load factor > 0.75 -> rehash pertama ke 23
    CHECK(m.insert("batas_9", "arti_9", nullptr));
    CHECK(m.getSize() == 9);
    CHECK(m.getCapacity() == 23);
    CHECK(m.getRehashCount() == 1);
    CHECK(CustomHashMap::isPrime(m.getCapacity()));
    CHECK(m.loadFactor() <= CustomHashMap::getMaxLoadFactor());

    // Elemen ke-10 s.d. ke-17: 17/23 = 0.739 (belum rehash lagi)
    for (int i = 10; i <= 17; ++i) {
        CHECK(m.insert("batas_" + std::to_string(i), "arti_" + std::to_string(i), nullptr));
    }
    CHECK(m.getSize() == 17);
    CHECK(m.getCapacity() == 23);
    CHECK(m.getRehashCount() == 1);

    // Elemen ke-18: 18/23 = 0.783 > 0.75 -> rehash kedua ke 47
    CHECK(m.insert("batas_18", "arti_18", nullptr));
    CHECK(m.getSize() == 18);
    CHECK(m.getCapacity() == 47);
    CHECK(m.getRehashCount() == 2);
    CHECK(CustomHashMap::isPrime(m.getCapacity()));
    CHECK(m.loadFactor() <= CustomHashMap::getMaxLoadFactor());

    // Pastikan seluruh 18 kata tetap ditemukan setelah 2x rehash
    for (int i = 1; i <= 18; ++i) {
        std::string k = "batas_" + std::to_string(i);
        std::string expected = "arti_" + std::to_string(i);
        CHECK(m.search(k, tr, eg) && tr == expected);
    }
}

static void testExplicitCollisionHandling() {
    // Cari 3 key berbeda yang pasti jatuh di bucket yang sama untuk kapasitas 11
    int targetBucket = -1;
    std::string collidingKeys[3];
    int found = 0;

    {
        CustomHashMap probe(true, 11);
        probe.insert("col_0", "x", nullptr);
        for (int b = 0; b < probe.getCapacity(); ++b) {
            if (probe.bucketLength(b) == 1) {
                targetBucket = b;
                break;
            }
        }
    }
    CHECK(targetBucket >= 0);

    collidingKeys[found++] = "col_0";
    for (int candidate = 1; candidate < 500 && found < 3; ++candidate) {
        std::string key = "col_" + std::to_string(candidate);
        CustomHashMap probe(true, 11);
        probe.insert(key, "x", nullptr);
        if (probe.bucketLength(targetBucket) == 1) {
            collidingKeys[found++] = key;
        }
    }
    CHECK(found == 3);

    CustomHashMap m(true, 11);
    for (int i = 0; i < 3; ++i) {
        CHECK(m.insert(collidingKeys[i], "arti_awal_" + std::to_string(i), new DummyEgg(100 + i)));
    }

    // Semua 3 key berada dalam satu rantai bucket tanpa rehash
    CHECK(m.getCapacity() == 11);
    CHECK(m.getRehashCount() == 0);
    CHECK(m.bucketLength(targetBucket) == 3);
    CHECK(m.bucketKeyAt(targetBucket, 3).empty());

    // Update node tengah & ekor rantai tidak merusak node lain di bucket yang sama
    CHECK(!m.insert(collidingKeys[1], "arti_baru_1", new DummyEgg(201)));
    CHECK(!m.insert(collidingKeys[0], "arti_baru_0", new DummyEgg(200)));
    CHECK(m.bucketLength(targetBucket) == 3);
    CHECK(aliveEggs == 3);

    std::string tr;
    EasterEgg* eg = nullptr;
    CHECK(m.search(collidingKeys[0], tr, eg) && tr == "arti_baru_0" && static_cast<DummyEgg*>(eg)->id == 200);
    CHECK(m.search(collidingKeys[1], tr, eg) && tr == "arti_baru_1" && static_cast<DummyEgg*>(eg)->id == 201);
    CHECK(m.search(collidingKeys[2], tr, eg) && tr == "arti_awal_2" && static_cast<DummyEgg*>(eg)->id == 102);
}

static void testGimmickPreservationAcrossRehashes() {
    std::string tr;
    EasterEgg* eg = nullptr;

    CustomHashMap m(true, 11);
    const int N = 100;
    for (int i = 0; i < N; ++i) {
        CHECK(m.insert("gimmick_" + std::to_string(i), "terjemahan_" + std::to_string(i), new DummyEgg(i)));
    }
    CHECK(m.getSize() == N);
    CHECK(m.getRehashCount() >= 3);
    CHECK(aliveEggs == N);

    bool semuaCocok = true;
    for (int i = 0; i < N; ++i) {
        if (!m.search("gimmick_" + std::to_string(i), tr, eg) ||
            tr != "terjemahan_" + std::to_string(i) ||
            eg == nullptr ||
            static_cast<DummyEgg*>(eg)->id != i) {
            semuaCocok = false;
        }
    }
    CHECK(semuaCocok);
}

static void testGimmickOwnershipDestructor() {
    {
        CustomHashMap m(true);
        for (int i = 0; i < 30; ++i) {
            m.insert("owner_" + std::to_string(i), "v", new DummyEgg(i));
        }
        CHECK(aliveEggs == 30);
    }
    CHECK(aliveEggs == 0);
}

static void testSharedGimmicksTwoDirectionsNoDoubleFree() {
    // Urutan destruksi 1: bukanPemilik dihancurkan lebih dulu
    {
        CustomHashMap slangToBaku(true);
        CustomHashMap bakuToSlang(false);
        for (int i = 0; i < 20; ++i) {
            DummyEgg* e = new DummyEgg(i);
            slangToBaku.insert("slang_" + std::to_string(i), "baku_" + std::to_string(i), e);
            bakuToSlang.insert("baku_" + std::to_string(i), "slang_" + std::to_string(i), e);
        }
        CHECK(aliveEggs == 20);
    }
    CHECK(aliveEggs == 0);

    // Urutan destruksi 2: pemilik dihancurkan lebih dulu
    {
        CustomHashMap bakuToSlang(false);
        CustomHashMap slangToBaku(true);
        for (int i = 0; i < 20; ++i) {
            DummyEgg* e = new DummyEgg(i);
            slangToBaku.insert("slang2_" + std::to_string(i), "baku2_" + std::to_string(i), e);
            bakuToSlang.insert("baku2_" + std::to_string(i), "slang2_" + std::to_string(i), e);
        }
        CHECK(aliveEggs == 20);
    }
    CHECK(aliveEggs == 0);
}

static void testUpdateGimmickReplacesAndSelfAssignSafe() {
    {
        CustomHashMap m(true);
        DummyEgg* first = new DummyEgg(1);
        m.insert("aura", "wibawa", first);
        CHECK(aliveEggs == 1);

        // Pointer gimmick sama tidak boleh di-delete sendiri
        m.insert("aura", "karisma", first);
        CHECK(aliveEggs == 1);

        // Pointer gimmick baru harus men-delete yang lama
        DummyEgg* second = new DummyEgg(2);
        m.insert("aura", "pesona", second);
        CHECK(aliveEggs == 1);

        std::string tr;
        EasterEgg* eg = nullptr;
        CHECK(m.search("aura", tr, eg) && tr == "pesona" && static_cast<DummyEgg*>(eg)->id == 2);
    }
    CHECK(aliveEggs == 0);
}

static int    stressFinalCap = 0;
static int    stressRehashCount = 0;
static int    stressUsedBuckets = 0;
static int    stressMaxChain = 0;
static double stressLoadFactor = 0.0;

static void testStress1000WordsAndBucketDistribution() {
    std::string tr;
    EasterEgg* eg = nullptr;
    const int N = 1000;

    CustomHashMap m(true, 11);
    for (int i = 0; i < N; ++i) {
        CHECK(m.insert("kata_" + std::to_string(i), "arti_" + std::to_string(i), new DummyEgg(i)));
    }

    CHECK(m.getSize() == N);
    CHECK(CustomHashMap::isPrime(m.getCapacity()));
    CHECK(m.loadFactor() <= CustomHashMap::getMaxLoadFactor());
    CHECK(m.getRehashCount() >= 6);
    CHECK(aliveEggs == N);

    bool semuaKetemu = true;
    for (int i = 0; i < N; ++i) {
        if (!m.search("kata_" + std::to_string(i), tr, eg) ||
            tr != "arti_" + std::to_string(i) ||
            eg == nullptr ||
            static_cast<DummyEgg*>(eg)->id != i) {
            semuaKetemu = false;
        }
    }
    CHECK(semuaKetemu);

    int totalNodes = 0;
    int usedBuckets = 0;
    int maxChain = 0;
    for (int b = 0; b < m.getCapacity(); ++b) {
        int len = m.bucketLength(b);
        totalNodes += len;
        if (len > 0) ++usedBuckets;
        if (len > maxChain) maxChain = len;
    }
    CHECK(totalNodes == N);

    stressFinalCap = m.getCapacity();
    stressRehashCount = m.getRehashCount();
    stressUsedBuckets = usedBuckets;
    stressMaxChain = maxChain;
    stressLoadFactor = m.loadFactor();
}

// ============================================================================
// Runner Pengujian + Ringkasan Memory Leak
// ============================================================================
static std::size_t grandTotalAllocs = 0;
static std::size_t grandTotalFrees = 0;

static void runTest(int number, const char* label, void (*testFn)()) {
    std::cout << number << ". " << label << "\n";
    aliveEggs = 0;

    int failedBefore = failedChecks;
    LeakTracker::start();
    testFn();
    LeakReport report = LeakTracker::stop();

    CHECK(aliveEggs == 0);
    CHECK(report.activeAllocs == 0);
    CHECK(report.activeBytes == 0);
    CHECK(report.mismatchedDelete == 0);
    CHECK(report.invalidOrDoubleFree == 0);

    grandTotalAllocs += report.totalAllocs;
    grandTotalFrees += report.totalFrees;

    bool passed = (failedChecks == failedBefore);
#ifndef HASHMAP_TEST_USING_ASAN
    std::cout << "   [" << (passed ? "OK" : "GAGAL") << "] heap: alloc=" << report.totalAllocs
              << ", free=" << report.totalFrees
              << ", leak=" << report.activeBytes << " B"
              << ", mismatch=" << report.mismatchedDelete
              << ", double_free=" << report.invalidOrDoubleFree << "\n";
#else
    std::cout << "   [" << (passed ? "OK" : "GAGAL") << "] (dicek oleh AddressSanitizer)\n";
#endif
}

int main() {
    std::cout << "==============================================================\n";
    std::cout << "  TEST SUITE CUSTOM HASH MAP + CEK MEMORY LEAK (ANGGOTA 2)\n";
    std::cout << "==============================================================\n";

    runTest(1,  "Insert & search dasar", testBasicInsertAndSearch);
    runTest(2,  "Case-insensitive & trim spasi/tab/newline", testCaseInsensitiveAndTrim);
    runTest(3,  "Kata tidak ada & input kosong tidak crash", testMissingAndEmptyInputs);
    runTest(4,  "Duplikat key memperbarui nilai, bukan menambah size", testDuplicateKeyUpdate);
    runTest(5,  "Utilitas bilangan prima (isPrime & nextPrime)", testPrimeUtilities);
    runTest(6,  "Batas tepat rehash load factor > 0.75 (11 -> 23 -> 47)", testRehashExactLoadFactorThreshold);
    runTest(7,  "Collision handling eksplisit (rantai 3 node di 1 bucket)", testExplicitCollisionHandling);
    runTest(8,  "Preservasi pointer EasterEgg* setelah multiple rehash", testGimmickPreservationAcrossRehashes);
    runTest(9,  "Kepemilikan gimmick (destruktor menghapus semua objek)", testGimmickOwnershipDestructor);
    runTest(10, "Dua map berbagi gimmick tanpa double-free (2 urutan destruksi)", testSharedGimmicksTwoDirectionsNoDoubleFree);
    runTest(11, "Update gimmick lama & aman terhadap pointer sama", testUpdateGimmickReplacesAndSelfAssignSafe);
    runTest(12, "Stress test 1.000 kata + multiple rehash + distribusi bucket", testStress1000WordsAndBucketDistribution);

    std::cout << "\nStatistik Stress Test (1.000 kata):\n";
    std::cout << "  Kapasitas akhir : " << stressFinalCap
              << " (prima=" << (CustomHashMap::isPrime(stressFinalCap) ? "ya" : "tidak") << ")\n";
    std::cout << "  Jumlah rehash   : " << stressRehashCount << "x\n";
    std::cout << "  Load factor     : " << std::fixed << std::setprecision(4) << stressLoadFactor << "\n";
    std::cout << "  Bucket terisi   : " << stressUsedBuckets << " / " << stressFinalCap << "\n";
    std::cout << "  Rantai terpanjang: " << stressMaxChain << " node\n";

    std::cout << "\n==============================================================\n";
    std::cout << "  Total check : " << totalChecks << " (" << (totalChecks - failedChecks)
              << " lulus, " << failedChecks << " gagal)\n";
#ifndef HASHMAP_TEST_USING_ASAN
    std::cout << "  Total heap  : " << grandTotalAllocs << " alloc, "
              << grandTotalFrees << " free (0 byte leak)\n";
#endif
    std::cout << "==============================================================\n";

    LeakTracker::releaseInternalBuffer();
    return failedChecks == 0 ? 0 : 1;
}
