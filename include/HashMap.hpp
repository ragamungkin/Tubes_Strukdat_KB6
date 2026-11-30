#pragma once

#include <string>
#include "EasterEgg.hpp"

/**
 * ============================================================================
 * CUSTOM HASH MAP - Kelompok 6 (Gen-Z Brainrot)
 * ============================================================================
 * - Fungsi hash        : djb2
 * - Collision handling : Separate Chaining (linked list buatan sendiri)
 * - Rehashing          : saat load factor > 0.75, kapasitas -> bilangan prima
 *                        berikutnya setelah (kapasitas * 2)
 * - Key                : disimpan huruf kecil & tanpa spasi di pinggir
 *                        (case-insensitive)
 *
 * KEPEMILIKAN EasterEgg*:
 *   Dua map (slang->baku dan baku->slang) biasanya memakai objek gimmick yang
 *   SAMA. Kalau keduanya sama-sama delete, program crash (double free).
 *   Solusinya: hanya SATU map yang jadi pemilik.
 *       CustomHashMap slangToBaku(true);   // pemilik, delete gimmick di destruktor
 *       CustomHashMap bakuToSlang(false);  // bukan pemilik
 */
class CustomHashMap {
private:
    // Node untuk linked list di tiap bucket
    struct HashNode {
        std::string key;
        std::string translation;
        EasterEgg*  gimmick;
        HashNode*   next;

        HashNode(const std::string& k, const std::string& t, EasterEgg* g)
            : key(k), translation(t), gimmick(g), next(nullptr) {}
    };

    HashNode** table;      // array bucket; tiap slot = kepala linked list
    int        capacity;   // jumlah bucket
    int        count;      // jumlah elemen tersimpan
    bool       ownsGimmicks;
    int        rehashCount;

    static constexpr double MAX_LOAD_FACTOR = 0.75;

    // ---- Fungsi hash djb2: hash = hash * 33 + c, mulai dari 5381 ----
    static unsigned long djb2(const std::string& s) {
        unsigned long h = 5381;
        for (std::size_t i = 0; i < s.size(); ++i) {
            h = ((h << 5) + h) + static_cast<unsigned char>(s[i]);
        }
        return h;
    }

    int indexFor(const std::string& key, int cap) const {
        return static_cast<int>(djb2(key) % static_cast<unsigned long>(cap));
    }

    HashNode** makeTable(int cap) {
        return new HashNode*[cap]();   // tanda () = semua slot diisi nullptr
    }

    bool shouldRehash(int nextCount) const {
        return static_cast<double>(nextCount) / static_cast<double>(capacity) > MAX_LOAD_FACTOR;
    }

    // Perbesar tabel ke bilangan prima berikutnya setelah (capacity * 2),
    // lalu pindahkan node lama lewat relink pointer tanpa alokasi node baru.
    void rehash() {
        int newCap = nextPrime(capacity * 2);
        HashNode** newTable = makeTable(newCap);

        for (int i = 0; i < capacity; ++i) {
            HashNode* cur = table[i];
            while (cur != nullptr) {
                HashNode* nxt = cur->next;          // simpan dulu sebelum diputus
                int idx = indexFor(cur->key, newCap);
                cur->next = newTable[idx];          // sisip di kepala bucket baru
                newTable[idx] = cur;
                cur = nxt;
            }
        }

        delete[] table;     // hanya array lama; seluruh node sudah pindah ke newTable
        table = newTable;
        capacity = newCap;
        ++rehashCount;
    }

    void clear() {
        for (int i = 0; i < capacity; ++i) {
            HashNode* cur = table[i];
            while (cur != nullptr) {
                HashNode* nxt = cur->next;
                if (ownsGimmicks) delete cur->gimmick;
                delete cur;
                cur = nxt;
            }
            table[i] = nullptr;
        }
        count = 0;
    }

    // Hash map memegang pointer mentah, jadi salin dilarang (cegah double free)
    CustomHashMap(const CustomHashMap&) = delete;
    CustomHashMap& operator=(const CustomHashMap&) = delete;

public:
    static bool isPrime(int n) {
        if (n < 2) return false;
        if (n == 2 || n == 3) return true;
        if (n % 2 == 0) return false;
        for (int i = 3; i <= n / i; i += 2) {
            if (n % i == 0) return false;
        }
        return true;
    }

    static int nextPrime(int n) {
        if (n <= 2) return 2;
        if (n % 2 == 0) ++n;
        while (!isPrime(n)) n += 2;
        return n;
    }

    explicit CustomHashMap(bool ownsGimmicks_ = true, int initialCapacity = 11)
        : table(nullptr),
          capacity(nextPrime(initialCapacity < 3 ? 3 : initialCapacity)),
          count(0),
          ownsGimmicks(ownsGimmicks_),
          rehashCount(0) {
        table = makeTable(capacity);
    }

    ~CustomHashMap() {
        clear();
        delete[] table;
    }

    // Ubah ke huruf kecil dan buang spasi di awal/akhir. Dipakai juga oleh UI
    // supaya input pengguna diperlakukan sama dengan key yang tersimpan.
    static std::string normalize(const std::string& s) {
        std::size_t b = 0, e = s.size();
        while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
        while (e > b && (s[e-1] == ' ' || s[e-1] == '\t' || s[e-1] == '\r' || s[e-1] == '\n')) --e;
        std::string out = s.substr(b, e - b);
        for (std::size_t i = 0; i < out.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(out[i]);
            if (c >= 'A' && c <= 'Z') out[i] = static_cast<char>(c + ('a' - 'A'));
        }
        return out;
    }

    // Sisipkan kata. Kalau key sudah ada, terjemahan & gimmick diperbarui
    // (gimmick lama di-delete jika map ini pemilik). Return true jika key baru.
    bool insert(const std::string& rawKey, const std::string& translation, EasterEgg* gimmick = nullptr) {
        std::string key = normalize(rawKey);
        if (key.empty()) return false;

        int idx = indexFor(key, capacity);
        for (HashNode* cur = table[idx]; cur != nullptr; cur = cur->next) {
            if (cur->key == key) {
                cur->translation = translation;
                if (cur->gimmick != gimmick) {
                    if (ownsGimmicks) delete cur->gimmick;
                    cur->gimmick = gimmick;
                }
                return false;
            }
        }

        // Key baru: cek dulu apakah load factor setelah insert melewati batas 0.75
        if (shouldRehash(count + 1)) {
            rehash();
            idx = indexFor(key, capacity);   // kapasitas berubah, hitung ulang
        }

        HashNode* node = new HashNode(key, translation, gimmick);
        node->next = table[idx];
        table[idx] = node;
        ++count;
        return true;
    }

    // Cari kata. true jika ketemu. Kalau tidak ketemu, out* tidak diubah.
    bool search(const std::string& rawKey, std::string& outTranslation, EasterEgg*& outGimmick) const {
        std::string key = normalize(rawKey);
        if (key.empty()) return false;

        int idx = indexFor(key, capacity);
        for (HashNode* cur = table[idx]; cur != nullptr; cur = cur->next) {
            if (cur->key == key) {
                outTranslation = cur->translation;
                outGimmick = cur->gimmick;
                return true;
            }
        }
        return false;
    }

    // ---- Info untuk UI / visualizer bucket (bonus) & pengujian ----
    int    getSize() const        { return count; }
    int    getCapacity() const    { return capacity; }
    int    getRehashCount() const { return rehashCount; }
    double loadFactor() const     { return static_cast<double>(count) / static_cast<double>(capacity); }
    static constexpr double getMaxLoadFactor() { return MAX_LOAD_FACTOR; }

    // Jumlah elemen di bucket ke-i (panjang rantai)
    int bucketLength(int i) const {
        if (i < 0 || i >= capacity) return 0;
        int n = 0;
        for (HashNode* cur = table[i]; cur != nullptr; cur = cur->next) ++n;
        return n;
    }

    // Key ke-j di bucket ke-i, atau "" kalau tidak ada
    std::string bucketKeyAt(int i, int j) const {
        if (i < 0 || i >= capacity || j < 0) return "";
        HashNode* cur = table[i];
        while (cur != nullptr && j > 0) { cur = cur->next; --j; }
        return cur ? cur->key : "";
    }
};
