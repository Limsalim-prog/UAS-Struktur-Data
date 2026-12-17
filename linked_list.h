#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "wisata_model.h"

#include <iostream>
#include <vector>

class LinkedListWisata {
private:
    struct Node {
        TempatWisata data;
        Node* next;

        explicit Node(const TempatWisata& wisata)
            : data(wisata), next(nullptr) {}
    };

    Node* head;
    int jumlah;
    static constexpr int MAKS_NODE = 200;

public:
    LinkedListWisata() : head(nullptr), jumlah(0) {}

    LinkedListWisata(const LinkedListWisata&) = delete;
    LinkedListWisata& operator=(const LinkedListWisata&) = delete;

    ~LinkedListWisata() {
        bersihkan();
    }

    bool tambah(const TempatWisata& wisata) {
        if (jumlah >= MAKS_NODE) {
            return false;
        }

        Node* baru = new Node(wisata);
        if (head == nullptr) {
            head = baru;
        } else {
            Node* bantu = head;
            while (bantu->next != nullptr) {
                bantu = bantu->next;
            }
            bantu->next = baru;
        }

        ++jumlah;
        return true;
    }

    bool hapus(int id) {
        Node* bantu = head;
        Node* sebelumnya = nullptr;

        while (bantu != nullptr) {
            if (bantu->data.id == id) {
                if (sebelumnya == nullptr) {
                    head = bantu->next;
                } else {
                    sebelumnya->next = bantu->next;
                }

                delete bantu;
                --jumlah;
                return true;
            }

            sebelumnya = bantu;
            bantu = bantu->next;
        }

        return false;
    }

    void tampilkan() const {
        Node* bantu = head;
        while (bantu != nullptr) {
            std::cout << bantu->data.id << ". "
                      << bantu->data.nama << '\n';
            bantu = bantu->next;
        }
    }

    std::vector<TempatWisata> keVector() const {
        std::vector<TempatWisata> hasil;
        hasil.reserve(static_cast<size_t>(jumlah));
        Node* bantu = head;
        while (bantu != nullptr) {
            hasil.push_back(bantu->data);
            bantu = bantu->next;
        }
        return hasil;
    }

    void bersihkan() {
        while (head != nullptr) {
            Node* hapusNode = head;
            head = head->next;
            delete hapusNode;
        }
        jumlah = 0;
    }

    int ukuran() const {
        return jumlah;
    }
};

#endif // LINKED_LIST_H
