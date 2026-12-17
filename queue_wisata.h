#ifndef QUEUE_WISATA_H
#define QUEUE_WISATA_H

#include <iostream>
#include <queue>
#include <string>
#include <vector>

class QueueWisata {
private:
    std::queue<std::string> antrean;
    static constexpr int MAKS_ANTREAN = 60;

public:
    bool tambahAntrean(const std::string& nama) {
        if (nama.empty() || static_cast<int>(antrean.size()) >= MAKS_ANTREAN) {
            return false;
        }
        antrean.push(nama);
        return true;
    }

    bool prosesAntrean() {
        if (antrean.empty()) {
            return false;
        }
        std::cout << "Memproses wisata: " << antrean.front() << '\n';
        antrean.pop();
        return true;
    }

    std::string depan() const {
        return antrean.empty() ? std::string() : antrean.front();
    }

    void lihatAntrean() const {
        if (antrean.empty()) {
            std::cout << "Antrean kosong.\n";
            return;
        }
        std::queue<std::string> salinan = antrean;
        int nomor = 1;
        while (!salinan.empty()) {
            std::cout << nomor++ << ". " << salinan.front() << '\n';
            salinan.pop();
        }
    }

    std::vector<std::string> daftarAntrean() const {
        std::vector<std::string> hasil;
        std::queue<std::string> salinan = antrean;
        while (!salinan.empty()) {
            hasil.push_back(salinan.front());
            salinan.pop();
        }
        return hasil;
    }

    void bersihkan() {
        while (!antrean.empty()) {
            antrean.pop();
        }
    }

    bool kosong() const {
        return antrean.empty();
    }

    int ukuran() const {
        return static_cast<int>(antrean.size());
    }
};

#endif // QUEUE_WISATA_H
