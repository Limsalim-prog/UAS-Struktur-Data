#include "wisata_model.h"

#include <cctype>
#include <climits>
#include <queue>
#include <stack>
#include <utility>

using namespace std;

string hurufKecil(string teks) {
    for (char& ch : teks) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return teks;
}

void PetaWisata::bersihkan() {
    namaAsli_.clear();
    urutanLokasi_.clear();
    adjList_.clear();
}

string PetaWisata::rapikanSpasi(const string& teks) {
    size_t awal = 0;
    while (awal < teks.size() && isspace(static_cast<unsigned char>(teks[awal]))) {
        ++awal;
    }
    size_t akhir = teks.size();
    while (akhir > awal && isspace(static_cast<unsigned char>(teks[akhir - 1]))) {
        --akhir;
    }
    return teks.substr(awal, akhir - awal);
}

string PetaWisata::daftarkanLokasi(const string& namaAsli) {
    const string key = hurufKecil(namaAsli);
    if (namaAsli_.find(key) == namaAsli_.end()) {
        namaAsli_.emplace(key, namaAsli);
        urutanLokasi_.push_back(key);
        adjList_[key];
    }
    return key;
}

bool PetaWisata::tambahLokasi(const string& nama) {
    const string rapi = rapikanSpasi(nama);
    if (rapi.empty()) {
        return false;
    }
    daftarkanLokasi(rapi);
    return true;
}

bool PetaWisata::tambahJalan(const string& asal, const string& tujuan, long long jarak) {
    if (jarak < 0) {
        return false;
    }

    const string asalRapi = rapikanSpasi(asal);
    const string tujuanRapi = rapikanSpasi(tujuan);
    if (asalRapi.empty() || tujuanRapi.empty()) {
        return false;
    }

    const string keyAsal = daftarkanLokasi(asalRapi);
    const string keyTujuan = daftarkanLokasi(tujuanRapi);

    if (keyAsal == keyTujuan) {
        return true;
    }

    auto tambahAtauPerbarui = [](vector<Sisi>& sisiList, const string& targetKey, long long bobot) {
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

bool PetaWisata::cekLokasi(const string& nama) const {
    const string rapi = rapikanSpasi(nama);
    if (rapi.empty()) {
        return false;
    }
    return namaAsli_.find(hurufKecil(rapi)) != namaAsli_.end();
}

vector<string> PetaWisata::daftarLokasi() const {
    vector<string> hasil;
    hasil.reserve(urutanLokasi_.size());
    for (const string& key : urutanLokasi_) {
        auto it = namaAsli_.find(key);
        if (it != namaAsli_.end()) {
            hasil.push_back(it->second);
        }
    }
    return hasil;
}

vector<JalanWisata> PetaWisata::daftarJalan() const {
    vector<JalanWisata> hasil;
    for (const string& keyAsal : urutanLokasi_) {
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

HasilRute PetaWisata::cariRute(const string& asal, const string& tujuan) const {
    HasilRute hasil;
    const string asalRapi = rapikanSpasi(asal);
    const string tujuanRapi = rapikanSpasi(tujuan);
    if (asalRapi.empty() || tujuanRapi.empty()) {
        return hasil;
    }

    const string keyAsal = hurufKecil(asalRapi);
    const string keyTujuan = hurufKecil(tujuanRapi);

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

    unordered_map<string, long long> jarakMin;
    unordered_map<string, string> induk;
    jarakMin.reserve(namaAsli_.size());

    for (const auto& entry : namaAsli_) {
        jarakMin.emplace(entry.first, LLONG_MAX);
    }
    jarakMin[keyAsal] = 0;

    using NodeAntrean = pair<long long, string>;
    auto komparator = [](const NodeAntrean& a, const NodeAntrean& b) {
        return a.first > b.first;
    };
    priority_queue<NodeAntrean, vector<NodeAntrean>, decltype(komparator)> antrean(komparator);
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
    stack<string> tumpukanJalur;
    string posisi = keyTujuan;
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
        hasil.jalur.push_back(move(tumpukanJalur.top()));
        tumpukanJalur.pop();
    }

    hasil.ditemukan = true;
    hasil.totalJarak = jarakMin[keyTujuan];
    return hasil;
}

namespace {

template <typename Comparator>
void selectionSortWisata(vector<TempatWisata>& data, Comparator lebihUnggul) {
    const size_t n = data.size();
    for (size_t i = 0; i + 1 < n; ++i) {
        size_t indeksTerpilih = i;
        for (size_t j = i + 1; j < n; ++j) {
            if (lebihUnggul(data[j], data[indeksTerpilih])) {
                indeksTerpilih = j;
            }
        }
        if (indeksTerpilih != i) {
            swap(data[i], data[indeksTerpilih]);
        }
    }
}

bool hanyaSpasi(const string& teks) {
    for (char ch : teks) {
        if (!isspace(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

} // namespace

void sortingRating(vector<TempatWisata>& data, bool ascending) {
    selectionSortWisata(data, [ascending](const TempatWisata& a, const TempatWisata& b) {
        return ascending ? (a.rating < b.rating) : (a.rating > b.rating);
    });
}

void sortingJarak(vector<TempatWisata>& data, bool ascending) {
    selectionSortWisata(data, [ascending](const TempatWisata& a, const TempatWisata& b) {
        return ascending ? (a.jarak < b.jarak) : (a.jarak > b.jarak);
    });
}

void sortingAbjad(vector<TempatWisata>& data, bool ascending) {
    selectionSortWisata(data, [ascending](const TempatWisata& a, const TempatWisata& b) {
        const string namaA = hurufKecil(a.nama);
        const string namaB = hurufKecil(b.nama);
        return ascending ? (namaA < namaB) : (namaA > namaB);
    });
}

vector<TempatWisata> cariWisata(const vector<TempatWisata>& data, const string& keyword) {
    if (keyword.empty() || hanyaSpasi(keyword)) {
        return {};
    }

    size_t awal = 0;
    while (awal < keyword.size() && isspace(static_cast<unsigned char>(keyword[awal]))) {
        ++awal;
    }
    size_t akhir = keyword.size();
    while (akhir > awal && isspace(static_cast<unsigned char>(keyword[akhir - 1]))) {
        --akhir;
    }
    const string kunci = hurufKecil(keyword.substr(awal, akhir - awal));

    vector<TempatWisata> hasil;
    for (const TempatWisata& wisata : data) {
        if (hurufKecil(wisata.nama).find(kunci) != string::npos) {
            hasil.push_back(wisata);
        }
    }
    return hasil;
}

vector<string> cariLokasiTerurut(const vector<string>& lokasi, const string& keyword) {
    if (keyword.empty() || hanyaSpasi(keyword)) {
        return lokasi;
    }

    size_t awal = 0;
    while (awal < keyword.size() && isspace(static_cast<unsigned char>(keyword[awal]))) {
        ++awal;
    }
    size_t akhir = keyword.size();
    while (akhir > awal && isspace(static_cast<unsigned char>(keyword[akhir - 1]))) {
        --akhir;
    }
    const string kunci = hurufKecil(keyword.substr(awal, akhir - awal));

    vector<string> cocokAwalan;
    vector<string> cocokMengandung;
    for (const string& nama : lokasi) {
        const string namaKecil = hurufKecil(nama);
        if (namaKecil.rfind(kunci, 0) == 0) {
            cocokAwalan.push_back(nama);
        } else if (namaKecil.find(kunci) != string::npos) {
            cocokMengandung.push_back(nama);
        }
    }

    cocokAwalan.insert(cocokAwalan.end(), cocokMengandung.begin(), cocokMengandung.end());
    return cocokAwalan;
}
