# Parawisata_Strukdat

Aplikasi desktop Qt Widgets C++17 untuk eksplorasi 30 destinasi wisata, pengurutan (Selection Sort), pencarian real-time (Linear Search) yang terhubung ke visualisasi graph, pencarian rute terpendek (Graph + Dijkstra + Priority Queue + Stack), serta toggle tema Dark Mode / Light Mode.

## Fitur Utama

- **30 Data Destinasi Wisata & Graf Terhubung** (`muatDataAwal()`) yang tersinkronisasi penuh ke tabel, combo box asal/tujuan, dan `QGraphicsView`.
- **Active Searching Real-Time**: mengetik di kolom pencarian langsung memfilter `tableWisata` (case-insensitive) sekaligus menyorot simpul dan jalur terhubung di graph; menekan `Cari` / `Enter` memusatkan tampilan peta ke hasil pertama.
- **Selection Sort (Ascending & Descending)**: berdasarkan Rating, Jarak, atau Abjad.
- **Pencarian Rute Terpendek (Dijkstra)**: menggunakan adjacency list (`PetaWisata`), min-heap `std::priority_queue`, proteksi overflow `LLONG_MAX`, dan rekonstruksi jalur aman dengan `std::stack`.
- **Dark Mode & Light Mode**: toggle tema instan melalui tombol `Dark Mode` / `Light Mode` di header.

## Struktur Project

- `wisata_model.h` / `wisata_model.cpp` — Struktur data dan algoritma (`TempatWisata`, `HasilRute`, `PetaWisata`, Selection Sort, Linear Search).
- `mainwindow.h` / `mainwindow.cpp` / `mainwindow.ui` — Antarmuka pengguna Qt Widgets, QSS Dark/Light theme, dan visualisasi graph (`QGraphicsView` + `QGraphicsScene`).
- `main.cpp` — Titik masuk aplikasi (`QApplication`).
- `CMakeLists.txt` — Konfigurasi build CMake untuk Qt 6 (`Qt6::Core`, `Qt6::Widgets`).

## Cara Build & Run

### 1. Menggunakan CMake (Command Line)

Pastikan CMake dan Qt 6 (beserta compiler seperti MinGW / MSVC) sudah terpasang.

```powershell
# Masuk ke folder project
cd D:\CodeTOO\QT

# Konfigurasi CMake (sesuaikan CMAKE_PREFIX_PATH dengan lokasi Qt 6 Anda)
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64"

# Build project
cmake --build build

# Jalankan aplikasi
.\build\Parawisata_Strukdat.exe
```

> Catatan: Jika menjalankan `.exe` langsung di luar Qt Creator pada Windows, jalankan `windeployqt` dari folder `bin` Qt terlebih dahulu atau tambahkan folder `bin` Qt dan MinGW ke `PATH`.

### 2. Menggunakan Qt Creator

1. Buka Qt Creator, pilih **File > Open File or Project...**.
2. Pilih `D:\CodeTOO\QT\CMakeLists.txt`.
3. Pilih Kit **Qt 6** yang tersedia, lalu klik **Configure Project**.
4. Tekan **Build** (`Ctrl+B`) dan **Run** (`Ctrl+R`).
