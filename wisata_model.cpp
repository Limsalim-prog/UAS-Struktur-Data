#include "wisata_model.h"

#include <cctype>
#include <climits>
#include <queue>
#include <stack>
#include <utility>

std::string hurufKecil(std::string teks) {
    for (char& ch : teks) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return teks;
}

void PetaWisata::bersihkan() {
    namaAsli_.clear();
    urutanLokasi_.clear();
    adjList_.clear();
}

std::string PetaWisata::rapikanSpasi(const std::string& teks) {
    size_t awal = 0;
    while (awal < teks.size() && std::isspace(static_cast<unsigned char>(teks[awal]))) {
        ++awal;
    }
    size_t akhir = teks.size();
    while (akhir > awal && std::isspace(static_cast<unsigned char>(teks[akhir - 1]))) {
        --akhir;
    }
    return teks.substr(awal, akhir - awal);
}

std::string PetaWisata::daftarkanLokasi(const std::string& namaAsli) {
    const std::string key = hurufKecil(namaAsli);
    if (namaAsli_.find(key) == namaAsli_.end()) {
        namaAsli_.emplace(key, namaAsli);
        urutanLokasi_.push_back(key);
        adjList_[key];
    }
    return key;
}

bool PetaWisata::tambahLokasi(const std::string& nama) {
    const std::string rapi = rapikanSpasi(nama);
    if (rapi.empty()) {
        return false;
    }
    daftarkanLokasi(rapi);
    return true;
}

bool PetaWisata::tambahJalan(const std::string& asal, const std::string& tujuan, long long jarak) {
    if (jarak < 0) {
        return false;
    }

    const std::string asalRapi = rapikanSpasi(asal);
    const std::string tujuanRapi = rapikanSpasi(tujuan);
    if (asalRapi.empty() || tujuanRapi.empty()) {
        return false;
    }

    const std::string keyAsal = daftarkanLokasi(asalRapi);
    const std::string keyTujuan = daftarkanLokasi(tujuanRapi);

    if (keyAsal == keyTujuan) {
        return true;
    }

    auto tambahAtauPerbarui = [](std::vector<Sisi>& sisiList, const std::string& targetKey, long long bobot) {
        for (Sisi& sisi : sisiList) {
            if (sisi.tujuanKey == targetKey) {
                if (bobot < sisi.jarak) {
                    sisi.jarak = bobot;
                }
                return;
            }
        }
        sisiList.push_back({targetKey, bobot});
    };

    tambahAtauPerbarui(adjList_[keyAsal], keyTujuan, jarak);
    tambahAtauPerbarui(adjList_[keyTujuan], keyAsal, jarak);
    return true;
}

bool PetaWisata::cekLokasi(const std::string& nama) const {
    const std::string rapi = rapikanSpasi(nama);
    if (rapi.empty()) {
        return false;
    }
    return namaAsli_.find(hurufKecil(rapi)) != namaAsli_.end();
}

std::vector<std::string> PetaWisata::daftarLokasi() const {
    std::vector<std::string> hasil;
    hasil.reserve(urutanLokasi_.size());
    for (const std::string& key : urutanLokasi_) {
        auto it = namaAsli_.find(key);
        if (it != namaAsli_.end()) {
            hasil.push_back(it->second);
        }
    }
    return hasil;
}

std::vector<JalanWisata> PetaWisata::daftarJalan() const {
    std::vector<JalanWisata> hasil;
    for (const std::string& keyAsal : urutanLokasi_) {
        auto adjIt = adjList_.find(keyAsal);
        if (adjIt == adjList_.end()) {
            continue;
        }
        for (const Sisi& sisi : adjIt->second) {
            if (keyAsal < sisi.tujuanKey) {
                hasil.push_back({
                    namaAsli_.at(keyAsal),
                    namaAsli_.at(sisi.tujuanKey),
                    sisi.jarak
                });
            }
        }
    }
    return hasil;
}

HasilRute PetaWisata::cariRute(const std::string& asal, const std::string& tujuan) const {
    HasilRute hasil;
    const std::string asalRapi = rapikanSpasi(asal);
    const std::string tujuanRapi = rapikanSpasi(tujuan);
    if (asalRapi.empty() || tujuanRapi.empty()) {
        return hasil;
    }

    const std::string keyAsal = hurufKecil(asalRapi);
    const std::string keyTujuan = hurufKecil(tujuanRapi);

    if (namaAsli_.find(keyAsal) == namaAsli_.end() ||
        namaAsli_.find(keyTujuan) == namaAsli_.end()) {
        return hasil;
    }

    if (keyAsal == keyTujuan) {
        hasil.ditemukan = true;
        hasil.totalJarak = 0;
        hasil.jalur.push_back(namaAsli_.at(keyAsal));
        return hasil;
    }

    std::unordered_map<std::string, long long> jarakMin;
    std::unordered_map<std::string, std::string> induk;
    jarakMin.reserve(namaAsli_.size());

    for (const auto& entry : namaAsli_) {
        jarakMin.emplace(entry.first, LLONG_MAX);
    }
    jarakMin[keyAsal] = 0;

    using NodeAntrean = std::pair<long long, std::string>;
    auto komparator = [](const NodeAntrean& a, const NodeAntrean& b) {
        return a.first > b.first;
    };
    std::priority_queue<NodeAntrean, std::vector<NodeAntrean>, decltype(komparator)> antrean(komparator);
    antrean.push({0, keyAsal});

    while (!antrean.empty()) {
        const auto [jarakSekarang, nodeSekarang] = antrean.top();
        antrean.pop();

        if (jarakSekarang > jarakMin[nodeSekarang]) {
            continue;
        }
        if (nodeSekarang == keyTujuan) {
            break;
        }

        auto adjIt = adjList_.find(nodeSekarang);
        if (adjIt == adjList_.end()) {
            continue;
        }

        for (const Sisi& sisi : adjIt->second) {
            if (sisi.jarak < 0) {
                continue;
            }
            if (jarakMin[nodeSekarang] == LLONG_MAX ||
                sisi.jarak > LLONG_MAX - jarakMin[nodeSekarang]) {
                continue;
            }

            const long long kandidatJarak = jarakMin[nodeSekarang] + sisi.jarak;
            if (kandidatJarak < jarakMin[sisi.tujuanKey]) {
                jarakMin[sisi.tujuanKey] = kandidatJarak;
                induk[sisi.tujuanKey] = nodeSekarang;
                antrean.push({kandidatJarak, sisi.tujuanKey});
            }
        }
    }

    if (jarakMin[keyTujuan] == LLONG_MAX) {
        return hasil;
    }

    // Rekonstruksi jalur aman menggunakan Stack (LIFO) dengan batas iterasi maksimum jumlah simpul
    std::stack<std::string> tumpukanJalur;
    std::string posisi = keyTujuan;
    const size_t batasLangkah = namaAsli_.size();

    for (size_t langkah = 0; langkah < batasLangkah; ++langkah) {
        auto namaIt = namaAsli_.find(posisi);
        if (namaIt == namaAsli_.end()) {
            return {};
        }
        tumpukanJalur.push(namaIt->second);

        if (posisi == keyAsal) {
            break;
        }
        auto indukIt = induk.find(posisi);
        if (indukIt == induk.end()) {
            return {};
        }
        posisi = indukIt->second;
    }

    if (tumpukanJalur.empty() || posisi != keyAsal) {
        return {};
    }

    hasil.jalur.reserve(tumpukanJalur.size());
    while (!tumpukanJalur.empty()) {
        hasil.jalur.push_back(std::move(tumpukanJalur.top()));
        tumpukanJalur.pop();
    }

    hasil.ditemukan = true;
    hasil.totalJarak = jarakMin[keyTujuan];
    return hasil;
}

namespace {

template <typename Comparator>
void selectionSortWisata(std::vector<TempatWisata>& data, Comparator lebihUnggul) {
    const size_t n = data.size();
    for (size_t i = 0; i + 1 < n; ++i) {
        size_t indeksTerpilih = i;
        for (size_t j = i + 1; j < n; ++j) {
            if (lebihUnggul(data[j], data[indeksTerpilih])) {
                indeksTerpilih = j;
            }
        }
        if (indeksTerpilih != i) {
            std::swap(data[i], data[indeksTerpilih]);
        }
    }
}

bool hanyaSpasi(const std::string& teks) {
    for (char ch : teks) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

} // namespace

void sortingRating(std::vector<TempatWisata>& data, bool ascending) {
    selectionSortWisata(data, [ascending](const TempatWisata& a, const TempatWisata& b) {
        return ascending ? (a.rating < b.rating) : (a.rating > b.rating);
    });
}

void sortingJarak(std::vector<TempatWisata>& data, bool ascending) {
    selectionSortWisata(data, [ascending](const TempatWisata& a, const TempatWisata& b) {
        return ascending ? (a.jarak < b.jarak) : (a.jarak > b.jarak);
    });
}

void sortingAbjad(std::vector<TempatWisata>& data, bool ascending) {
    selectionSortWisata(data, [ascending](const TempatWisata& a, const TempatWisata& b) {
        const std::string namaA = hurufKecil(a.nama);
        const std::string namaB = hurufKecil(b.nama);
        return ascending ? (namaA < namaB) : (namaA > namaB);
    });
}

std::vector<TempatWisata> cariWisata(const std::vector<TempatWisata>& data, const std::string& keyword) {
    if (keyword.empty() || hanyaSpasi(keyword)) {
        return {};
    }

    size_t awal = 0;
    while (awal < keyword.size() && std::isspace(static_cast<unsigned char>(keyword[awal]))) {
        ++awal;
    }
    size_t akhir = keyword.size();
    while (akhir > awal && std::isspace(static_cast<unsigned char>(keyword[akhir - 1]))) {
        --akhir;
    }
    const std::string kunci = hurufKecil(keyword.substr(awal, akhir - awal));

    std::vector<TempatWisata> hasil;
    for (const TempatWisata& wisata : data) {
        if (hurufKecil(wisata.nama).find(kunci) != std::string::npos) {
            hasil.push_back(wisata);
        }
    }
    return hasil;
}
