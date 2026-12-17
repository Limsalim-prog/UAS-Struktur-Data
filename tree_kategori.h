#ifndef TREE_KATEGORI_H
#define TREE_KATEGORI_H

#include "wisata_model.h"

#include <iostream>
#include <string>
#include <vector>

class TreeKategori {
private:
    struct Node {
        std::string nama;
        std::vector<Node*> anak;

        explicit Node(const std::string& namaNode)
            : nama(namaNode) {}
    };

    Node* root;
    int jumlahKategori;
    static constexpr int MAKS_KATEGORI = 20;

    void tampilkan(Node* node, int level) const {
        if (node == nullptr) {
            return;
        }
        for (int i = 0; i < level; ++i) {
            std::cout << "  ";
        }
        std::cout << "- " << node->nama << '\n';

        for (Node* anak : node->anak) {
            tampilkan(anak, level + 1);
        }
    }

    const Node* cariNode(const Node* node, const std::string& nama) const {
        if (node == nullptr) {
            return nullptr;
        }
        if (hurufKecil(node->nama) == hurufKecil(nama)) {
            return node;
        }
        for (const Node* anak : node->anak) {
            if (const Node* ditemukan = cariNode(anak, nama)) {
                return ditemukan;
            }
        }
        return nullptr;
    }

    Node* cariKategoriNode(const std::string& nama) const {
        if (root == nullptr) {
            return nullptr;
        }
        const std::string target = hurufKecil(nama);
        for (Node* kat : root->anak) {
            if (hurufKecil(kat->nama) == target) {
                return kat;
            }
        }
        return nullptr;
    }

    void hapusSemua(Node* node) {
        if (node == nullptr) {
            return;
        }
        for (Node* anak : node->anak) {
            hapusSemua(anak);
        }
        delete node;
    }

public:
    TreeKategori() : root(new Node("Wisata")), jumlahKategori(0) {}

    TreeKategori(const TreeKategori&) = delete;
    TreeKategori& operator=(const TreeKategori&) = delete;

    ~TreeKategori() {
        hapusSemua(root);
    }

    bool tambahKategori(const std::string& nama) {
        if (nama.empty() || jumlahKategori >= MAKS_KATEGORI) {
            return false;
        }
        if (cariNode(root, nama) != nullptr) {
            return false;
        }
        root->anak.push_back(new Node(nama));
        ++jumlahKategori;
        return true;
    }

    bool tambahWisataKeKategori(const std::string& namaKategori, const std::string& namaWisata) {
        if (namaKategori.empty() || namaWisata.empty()) {
            return false;
        }
        Node* katNode = cariKategoriNode(namaKategori);
        if (katNode == nullptr) {
            if (!tambahKategori(namaKategori)) {
                return false;
            }
            katNode = cariKategoriNode(namaKategori);
        }
        if (katNode == nullptr) {
            return false;
        }
        const std::string target = hurufKecil(namaWisata);
        for (const Node* anak : katNode->anak) {
            if (hurufKecil(anak->nama) == target) {
                return false;
            }
        }
        katNode->anak.push_back(new Node(namaWisata));
        return true;
    }

    bool cariKategori(const std::string& nama) const {
        return cariNode(root, nama) != nullptr;
    }

    std::vector<std::string> daftarKategori() const {
        std::vector<std::string> hasil;
        if (root == nullptr) {
            return hasil;
        }
        hasil.reserve(root->anak.size());
        for (const Node* kat : root->anak) {
            hasil.push_back(kat->nama);
        }
        return hasil;
    }

    std::vector<std::string> daftarWisataDiKategori(const std::string& namaKategori) const {
        std::vector<std::string> hasil;
        const Node* katNode = cariKategoriNode(namaKategori);
        if (katNode == nullptr) {
            return hasil;
        }
        hasil.reserve(katNode->anak.size());
        for (const Node* item : katNode->anak) {
            hasil.push_back(item->nama);
        }
        return hasil;
    }

    void bersihkan() {
        hapusSemua(root);
        root = new Node("Wisata");
        jumlahKategori = 0;
    }

    void tampilkanKategori() const {
        tampilkan(root, 0);
    }
};

#endif // TREE_KATEGORI_H
