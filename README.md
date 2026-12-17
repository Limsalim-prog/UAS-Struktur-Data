# Parawisata_Strukdat

Aplikasi desktop Qt Widgets C++17 untuk eksplorasi **57 destinasi wisata Indonesia** (hasil penggabungan dataset Nusantara & Sumatera Utara/Medan), pengurutan (Selection Sort), pencarian real-time (Linear Search) yang terhubung ke visualisasi graph, pencarian rute terpendek (Graph + Dijkstra + Priority Queue + Stack), pengelompokan kategori (Tree), daftar berantai (Linked List), antrean kunjungan (FIFO Queue), serta toggle Dark Mode / Light Mode.

## Keanggotaan

| No | Nama | NIM |
|:---|:---|:---:|
| 1 |Rafly Anthony Chaniago| 251401018 |
| 2 |Admaja Janias Nadhif Lahagu | 251401090 |
| 3 |Salim Ar-Rayyan Thirza | 251401117 |
| 4 |Muhammad Naufal| 251401108|
| 5 |Muhammad Sandi | 251401144 |


## Fitur Utama

- **57 Data Destinasi Wisata & 72 Jalur Graph Terhubung** (`muatDataAwal()`): tersinkronisasi penuh ke `tableWisata`, `LinkedListWisata`, `TreeKategori`, `QueueWisata`, `comboAsal`, `comboTujuan`, dan `QGraphicsView`.
- **Active Searching Real-Time & Filter Kategori**: mengetik di `lineCari` (`textChanged`) atau memilih kategori di `comboKategori` langsung memfilter `tableWisata` sekaligus menyorot simpul dan jalur terhubung di `QGraphicsScene`; menekan `Cari` / `Enter` memusatkan peta ke simpul pertama yang cocok.
- **Selection Sort (Ascending & Descending)**: berdasarkan Rating, Jarak, atau Abjad.
- **Pencarian Rute Terpendek (Dijkstra)**: menggunakan adjacency list (`PetaWisata`), min-heap `std::priority_queue`, proteksi overflow `LLONG_MAX`, dan rekonstruksi jalur aman dengan `std::stack`.
- **Tree Kategori, Linked List & Antrean (Queue)**: tab `Kategori (Tree) & Antrean` menampilkan hierarki `TreeKategori` yang interaktif serta antrean FIFO `QueueWisata` (`+ Antrean`, `Proses (Dequeue)`, `Kosongkan`).
- **Legenda Peta & Dark/Light Mode**: legenda peta di pojok kanan atas area graph serta toggle tema instan (`Dark Mode` / `Light Mode`).

## Struktur Project

- `wisata_model.h` / `wisata_model.cpp` — `TempatWisata`, `HasilRute`, `PetaWisata` (adjacency list + Dijkstra), Selection Sort, dan Linear Search.
- `linked_list.h` — `LinkedListWisata` (daftar berantai destinasi wisata).
- `queue_wisata.h` — `QueueWisata` (antrean kunjungan FIFO).
- `tree_kategori.h` — `TreeKategori` (pohon pengelompokan kategori wisata).
- `mainwindow.h` / `mainwindow.cpp` / `mainwindow.ui` — Antarmuka Qt Widgets, QSS Dark/Light theme, legenda, dan visualisasi graph (`QGraphicsView` + `QGraphicsScene`).
- `main.cpp` — Titik masuk aplikasi (`QApplication`).
- `CMakeLists.txt` — Konfigurasi build CMake untuk Qt 6 (`Qt6::Core`, `Qt6::Widgets`).

## LINKS untuk video dan barang

Video : <a href="null"> Youtube </a>

File : <a href="https://drive.google.com/drive/folders/1d8FOpffJhWuUHmqqvadK1xS4vRccJfxS?usp=sharing"> Google Drive </a>




