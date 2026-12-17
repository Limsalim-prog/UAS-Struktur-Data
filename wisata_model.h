#ifndef WISATA_MODEL_H
#define WISATA_MODEL_H

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct TempatWisata {
    std::string nama;
    double rating = 0.0;
    double jarak = 0.0;
    int id = 0;
    std::string kategori = "Umum";
};

struct HasilRute {
    bool ditemukan = false;
    long long totalJarak = 0;
    std::vector<std::string> jalur;
};

struct JalanWisata {
    std::string asal;
    std::string tujuan;
    long long jarak;
};

// Normalisasi string menjadi huruf kecil secara aman (unsigned char cast).
std::string hurufKecil(std::string teks);

class PetaWisata {
public:
    void bersihkan();
    bool tambahLokasi(const std::string& nama);
    bool tambahJalan(const std::string& asal, const std::string& tujuan, long long jarak);
    bool cekLokasi(const std::string& nama) const;
    std::vector<std::string> daftarLokasi() const;
    std::vector<JalanWisata> daftarJalan() const;
    HasilRute cariRute(const std::string& asal, const std::string& tujuan) const;

private:
    struct Sisi {
        std::string tujuanKey;
        long long jarak;
    };

    static std::string rapikanSpasi(const std::string& teks);
    std::string daftarkanLokasi(const std::string& namaAsli);

    std::unordered_map<std::string, std::string> namaAsli_;
    std::vector<std::string> urutanLokasi_;
    std::unordered_map<std::string, std::vector<Sisi>> adjList_;
};

// Selection Sort (mendukung Ascending dan Descending)
void sortingRating(std::vector<TempatWisata>& data, bool ascending = true);
void sortingJarak(std::vector<TempatWisata>& data, bool ascending = true);
void sortingAbjad(std::vector<TempatWisata>& data, bool ascending = true);

// Linear Search (case-insensitive; mengembalikan kosong jika keyword kosong/hanya spasi)
std::vector<TempatWisata> cariWisata(const std::vector<TempatWisata>& data, const std::string& keyword);

// Pencarian nama lokasi untuk combo box asal/tujuan (case-insensitive, prioritas awalan/prefix terlebih dahulu)
std::vector<std::string> cariLokasiTerurut(const std::vector<std::string>& lokasi, const std::string& keyword);

#endif // WISATA_MODEL_H
