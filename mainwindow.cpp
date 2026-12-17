#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QHeaderView>
#include <QPainter>
#include <QPen>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTableWidgetItem>
#include <QTransform>
#include <cmath>
#include <unordered_set>
#include <utility>

namespace {

constexpr double kSceneWidth = 2320.0;
constexpr double kSceneHeight = 1320.0;

std::pair<std::string, std::string> buatKunciSisi(const std::string& a, const std::string& b) {
    const std::string ka = hurufKecil(a);
    const std::string kb = hurufKecil(b);
    return (ka < kb) ? std::make_pair(ka, kb) : std::make_pair(kb, ka);
}

QString escapeHtml(const std::string& teks) {
    return QString::fromStdString(teks).toHtmlEscaped();
}

bool teksKosongAtauSpasi(const QString& teks) {
    return teks.trimmed().isEmpty();
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , scenePeta_(new QGraphicsScene(this)) {
    ui->setupUi(this);

    aturTampilan();
    muatDataAwal();
    terapkanTema();

    connect(ui->lineCari, &QLineEdit::textChanged, this, &MainWindow::onCariTextChanged);
    connect(ui->lineCari, &QLineEdit::returnPressed, this, &MainWindow::onCariClicked);
    connect(ui->btnCari, &QPushButton::clicked, this, &MainWindow::onCariClicked);
    connect(ui->btnReset, &QPushButton::clicked, this, &MainWindow::onResetClicked);
    connect(ui->comboKategori, &QComboBox::currentIndexChanged, this, &MainWindow::onKategoriChanged);
    connect(ui->btnUrutkan, &QPushButton::clicked, this, &MainWindow::onUrutkanClicked);
    connect(ui->btnCariRute, &QPushButton::clicked, this, &MainWindow::onCariRuteClicked);
    connect(ui->btnTheme, &QPushButton::clicked, this, &MainWindow::onThemeToggled);
    connect(ui->btnZoomIn, &QPushButton::clicked, this, &MainWindow::onZoomInClicked);
    connect(ui->btnZoomOut, &QPushButton::clicked, this, &MainWindow::onZoomOutClicked);
    connect(ui->btnZoomFit, &QPushButton::clicked, this, &MainWindow::onZoomFitClicked);
    connect(ui->tableWisata, &QTableWidget::cellDoubleClicked, this, &MainWindow::onTableRowDoubleClicked);
    connect(ui->btnTambahAntrean, &QPushButton::clicked, this, &MainWindow::onTambahAntreanClicked);
    connect(ui->btnProsesAntrean, &QPushButton::clicked, this, &MainWindow::onProsesAntreanClicked);
    connect(ui->btnBersihkanAntrean, &QPushButton::clicked, this, &MainWindow::onBersihkanAntreanClicked);
    connect(ui->treeKategoriWidget, &QTreeWidget::itemClicked, this, &MainWindow::onTreeItemClicked);

    // Pengaturan awal: Rating Descending & rute contoh Malioboro -> Candi Prambanan
    ui->comboKriteria->setCurrentIndex(0);
    ui->comboArah->setCurrentIndex(1);
    refreshSemuaWidget();

    const int idxAsal = ui->comboAsal->findText("Malioboro");
    const int idxTujuan = ui->comboTujuan->findText("Candi Prambanan");
    if (idxAsal >= 0) {
        ui->comboAsal->setCurrentIndex(idxAsal);
    }
    if (idxTujuan >= 0) {
        ui->comboTujuan->setCurrentIndex(idxTujuan);
    }

    onCariRuteClicked();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::muatDataAwal() {
    daftarWisata_.clear();
    linkedList_.bersihkan();
    antrean_.bersihkan();
    treeKategori_.bersihkan();
    peta_.bersihkan();
    koordinatNode_.clear();
    arahLabel_.clear();
    nodeSorotan_.clear();
    idBerikutnya_ = 1;

    struct DataEntri {
        std::string nama;
        std::string kategori;
        double rating;
        double jarak;
    };

    // Gabungan dataset:
    // 1) 10 destinasi laporan utama + 20 destinasi Nusantara (dari QT)
    // 2) 30 destinasi Sumatera Utara & Medan (dari D:/CodeTOO/File/main.cpp)
    // Deduplikasi otomatis berdasarkan nama (case-insensitive) -> 57 destinasi unik
    const std::vector<DataEntri> dataGabungan = {
        // 10 Destinasi Laporan Utama
        {"Pantai Kuta", "Alam", 4.5, 12.5},
        {"Candi Borobudur", "Sejarah", 4.9, 45.0},
        {"Malioboro", "Sejarah", 4.7, 5.0},
        {"Taman Safari", "Rekreasi", 4.6, 30.2},
        {"Kawah Putih", "Alam", 4.8, 25.4},
        {"ICE BSD", "Rekreasi", 4.6, 18.0},
        {"Puncak Bogor", "Alam", 4.7, 52.5},
        {"Dufan", "Rekreasi", 4.6, 22.0},
        {"Candi Prambanan", "Sejarah", 4.9, 58.0},
        {"Museum Benteng Vredeburg", "Sejarah", 4.7, 6.2},

        // 20 Destinasi Nusantara Tambahan
        {"Danau Toba", "Alam", 4.9, 142.0},
        {"Bukit Lawang", "Alam", 4.7, 88.5},
        {"Istana Maimun", "Sejarah", 4.5, 14.0},
        {"Jam Gadang", "Sejarah", 4.8, 215.0},
        {"Ngarai Sianok", "Alam", 4.8, 218.5},
        {"Lembah Harau", "Alam", 4.7, 245.0},
        {"Jembatan Ampera", "Sejarah", 4.6, 310.0},
        {"Monas", "Sejarah", 4.6, 19.5},
        {"Kota Tua Jakarta", "Sejarah", 4.5, 21.0},
        {"Taman Mini Indonesia", "Rekreasi", 4.6, 27.5},
        {"Tangkuban Perahu", "Alam", 4.7, 48.0},
        {"Gedung Sate", "Sejarah", 4.6, 34.0},
        {"Keraton Yogyakarta", "Sejarah", 4.8, 5.8},
        {"Pantai Parangtritis", "Alam", 4.5, 31.0},
        {"Gunung Bromo", "Alam", 4.9, 165.0},
        {"Kawah Ijen", "Alam", 4.9, 260.0},
        {"Jatim Park 2", "Rekreasi", 4.8, 132.0},
        {"Tanah Lot", "Alam", 4.8, 24.5},
        {"Ubud Monkey Forest", "Alam", 4.7, 36.0},
        {"Pantai Pandawa", "Alam", 4.7, 29.0},

        // 30 Destinasi dari D:/CodeTOO/File/main.cpp (3 overlap otomatis ter-deduplikasi, 27 unik masuk)
        {"Danau Toba", "Alam", 4.9, 100.0},
        {"Bukit Lawang", "Alam", 4.8, 85.0},
        {"Air Terjun Sipiso-piso", "Alam", 4.7, 110.0},
        {"Pulau Samosir", "Alam", 4.9, 120.0},
        {"Berastagi", "Alam", 4.6, 70.0},
        {"Pantai Parapat", "Alam", 4.5, 105.0},
        {"Taman Alam Lumbini", "Alam", 4.4, 65.0},
        {"Gunung Sibayak", "Alam", 4.7, 75.0},
        {"Air Terjun Efrata", "Alam", 4.6, 125.0},
        {"Pantai Pandan", "Alam", 4.5, 140.0},
        {"Istana Maimun", "Sejarah", 4.8, 5.0},
        {"Masjid Raya Medan", "Sejarah", 4.7, 6.0},
        {"Museum Negeri Sumatera Utara", "Sejarah", 4.5, 7.0},
        {"Tjong A Fie Mansion", "Sejarah", 4.7, 4.0},
        {"Kota Lama Kesawan", "Sejarah", 4.5, 3.0},
        {"Makam Pahlawan Medan", "Sejarah", 4.3, 8.0},
        {"Gedung London Sumatera", "Sejarah", 4.6, 3.0},
        {"Vihara Gunung Timur", "Sejarah", 4.5, 5.0},
        {"Rumah Tjong Yong Hian", "Sejarah", 4.3, 4.0},
        {"Gereja Immanuel", "Sejarah", 4.4, 6.0},
        {"Ucok Durian", "Kuliner", 4.6, 5.0},
        {"Merdeka Walk", "Kuliner", 4.4, 3.0},
        {"Soto Kesawan", "Kuliner", 4.5, 3.0},
        {"Tip Top Restaurant", "Kuliner", 4.6, 4.0},
        {"Kedai Kopi Apek", "Kuliner", 4.5, 3.0},
        {"Bolu Meranti", "Kuliner", 4.7, 5.0},
        {"Rumah Makan Tabona", "Kuliner", 4.6, 4.0},
        {"Lontong Kak Lin", "Kuliner", 4.5, 4.0},
        {"Mie Aceh Titi Bobrok", "Kuliner", 4.5, 6.0},
        {"Durian Ucok Iskandar Muda", "Kuliner", 4.5, 5.0}
    };

    std::unordered_set<std::string> namaTerdaftar;
    for (const DataEntri& entri : dataGabungan) {
        const std::string key = hurufKecil(entri.nama);
        if (!namaTerdaftar.insert(key).second) {
            continue;
        }

        TempatWisata wisata;
        wisata.id = idBerikutnya_++;
        wisata.nama = entri.nama;
        wisata.kategori = entri.kategori;
        wisata.rating = entri.rating;
        wisata.jarak = entri.jarak;

        daftarWisata_.push_back(wisata);
        linkedList_.tambah(wisata);
        peta_.tambahLokasi(wisata.nama);

        if (!treeKategori_.cariKategori(wisata.kategori)) {
            treeKategori_.tambahKategori(wisata.kategori);
        }
        treeKategori_.tambahWisataKeKategori(wisata.kategori, wisata.nama);
    }

    auto tambahJalanUnik = [&](const std::string& asal, const std::string& tujuan, long long jarak) {
        if (peta_.cekLokasi(asal) && peta_.cekLokasi(tujuan)) {
            peta_.tambahJalan(asal, tujuan, jarak);
        }
    };

    // 1) 12 jalur utama laporan (bobot dipertahankan persis)
    tambahJalanUnik("Malioboro", "Candi Borobudur", 40);
    tambahJalanUnik("Malioboro", "Taman Safari", 320);
    tambahJalanUnik("Candi Borobudur", "Taman Safari", 300);
    tambahJalanUnik("Taman Safari", "Kawah Putih", 60);
    tambahJalanUnik("Malioboro", "Pantai Kuta", 550);
    tambahJalanUnik("Malioboro", "Museum Benteng Vredeburg", 2);
    tambahJalanUnik("Museum Benteng Vredeburg", "Candi Prambanan", 17);
    tambahJalanUnik("Candi Prambanan", "Candi Borobudur", 55);
    tambahJalanUnik("ICE BSD", "Dufan", 38);
    tambahJalanUnik("Dufan", "Puncak Bogor", 68);
    tambahJalanUnik("Puncak Bogor", "Taman Safari", 15);
    tambahJalanUnik("ICE BSD", "Puncak Bogor", 75);

    // 2) 11 jalur dari D:/CodeTOO/File/main.cpp (bobot dipertahankan persis)
    tambahJalanUnik("Istana Maimun", "Masjid Raya Medan", 2);
    tambahJalanUnik("Masjid Raya Medan", "Museum Negeri Sumatera Utara", 3);
    tambahJalanUnik("Istana Maimun", "Tjong A Fie Mansion", 3);
    tambahJalanUnik("Tjong A Fie Mansion", "Kota Lama Kesawan", 2);
    tambahJalanUnik("Kota Lama Kesawan", "Gedung London Sumatera", 1);
    tambahJalanUnik("Gedung London Sumatera", "Merdeka Walk", 2);
    tambahJalanUnik("Merdeka Walk", "Soto Kesawan", 1);
    tambahJalanUnik("Danau Toba", "Pulau Samosir", 20);
    tambahJalanUnik("Danau Toba", "Pantai Parapat", 15);
    tambahJalanUnik("Berastagi", "Gunung Sibayak", 10);
    tambahJalanUnik("Berastagi", "Taman Alam Lumbini", 8);

    // 3) Jalur penghubung antardaerah Sumatera - Jawa - Bali
    tambahJalanUnik("Bukit Lawang", "Istana Maimun", 82);
    tambahJalanUnik("Bukit Lawang", "Danau Toba", 160);
    tambahJalanUnik("Istana Maimun", "Danau Toba", 145);
    tambahJalanUnik("Istana Maimun", "Lembah Harau", 430);
    tambahJalanUnik("Danau Toba", "Ngarai Sianok", 390);
    tambahJalanUnik("Ngarai Sianok", "Jam Gadang", 5);
    tambahJalanUnik("Lembah Harau", "Jam Gadang", 42);
    tambahJalanUnik("Jam Gadang", "Jembatan Ampera", 460);
    tambahJalanUnik("Jembatan Ampera", "Kota Tua Jakarta", 420);
    tambahJalanUnik("Jembatan Ampera", "ICE BSD", 435);
    tambahJalanUnik("Kota Tua Jakarta", "Dufan", 6);
    tambahJalanUnik("Kota Tua Jakarta", "Monas", 7);
    tambahJalanUnik("Dufan", "Monas", 9);
    tambahJalanUnik("Monas", "ICE BSD", 32);
    tambahJalanUnik("Monas", "Taman Mini Indonesia", 16);
    tambahJalanUnik("Taman Mini Indonesia", "Puncak Bogor", 48);
    tambahJalanUnik("Puncak Bogor", "Tangkuban Perahu", 95);
    tambahJalanUnik("Tangkuban Perahu", "Gedung Sate", 22);
    tambahJalanUnik("Gedung Sate", "Kawah Putih", 46);
    tambahJalanUnik("Malioboro", "Keraton Yogyakarta", 3);
    tambahJalanUnik("Museum Benteng Vredeburg", "Keraton Yogyakarta", 4);
    tambahJalanUnik("Keraton Yogyakarta", "Pantai Parangtritis", 27);
    tambahJalanUnik("Malioboro", "Jatim Park 2", 310);
    tambahJalanUnik("Jatim Park 2", "Gunung Bromo", 48);
    tambahJalanUnik("Gunung Bromo", "Kawah Ijen", 145);
    tambahJalanUnik("Kawah Ijen", "Tanah Lot", 125);
    tambahJalanUnik("Kawah Ijen", "Pantai Kuta", 140);
    tambahJalanUnik("Tanah Lot", "Ubud Monkey Forest", 28);
    tambahJalanUnik("Tanah Lot", "Pantai Kuta", 22);
    tambahJalanUnik("Pantai Kuta", "Pantai Pandawa", 18);
    tambahJalanUnik("Pantai Pandawa", "Ubud Monkey Forest", 36);

    // 4) Jalur penghubung node Sumatera Utara & Medan agar seluruh 57 simpul terhubung penuh
    tambahJalanUnik("Bukit Lawang", "Berastagi", 78);
    tambahJalanUnik("Berastagi", "Air Terjun Sipiso-piso", 35);
    tambahJalanUnik("Air Terjun Sipiso-piso", "Danau Toba", 24);
    tambahJalanUnik("Pulau Samosir", "Air Terjun Efrata", 18);
    tambahJalanUnik("Pantai Parapat", "Pantai Pandan", 140);
    tambahJalanUnik("Istana Maimun", "Vihara Gunung Timur", 2);
    tambahJalanUnik("Vihara Gunung Timur", "Makam Pahlawan Medan", 4);
    tambahJalanUnik("Masjid Raya Medan", "Gereja Immanuel", 2);
    tambahJalanUnik("Tjong A Fie Mansion", "Rumah Tjong Yong Hian", 2);
    tambahJalanUnik("Kota Lama Kesawan", "Rumah Makan Tabona", 1);
    tambahJalanUnik("Rumah Makan Tabona", "Lontong Kak Lin", 2);
    tambahJalanUnik("Merdeka Walk", "Tip Top Restaurant", 1);
    tambahJalanUnik("Tip Top Restaurant", "Kedai Kopi Apek", 1);
    tambahJalanUnik("Istana Maimun", "Bolu Meranti", 3);
    tambahJalanUnik("Bolu Meranti", "Ucok Durian", 3);
    tambahJalanUnik("Ucok Durian", "Durian Ucok Iskandar Muda", 2);
    tambahJalanUnik("Durian Ucok Iskandar Muda", "Mie Aceh Titi Bobrok", 3);
    tambahJalanUnik("Mie Aceh Titi Bobrok", "Berastagi", 62);

    // Antrean contoh awal untuk QueueWisata
    antrean_.tambahAntrean("Malioboro");
    antrean_.tambahAntrean("Candi Prambanan");
    antrean_.tambahAntrean("Danau Toba");

    // Tata letak 57 simpul pada kanvas 2320x1320 (menyisakan pojok kanan atas untuk Legenda)
    // Wilayah 1: Sumatera Utara & Medan (Kiri Atas & Tengah-Atas)
    koordinatNode_[hurufKecil("Bukit Lawang")] = QPointF(140, 105);
    koordinatNode_[hurufKecil("Gunung Sibayak")] = QPointF(330, 80);
    koordinatNode_[hurufKecil("Berastagi")] = QPointF(340, 200);
    koordinatNode_[hurufKecil("Taman Alam Lumbini")] = QPointF(505, 115);
    koordinatNode_[hurufKecil("Air Terjun Sipiso-piso")] = QPointF(175, 235);
    koordinatNode_[hurufKecil("Danau Toba")] = QPointF(215, 365);
    koordinatNode_[hurufKecil("Pulau Samosir")] = QPointF(110, 495);
    koordinatNode_[hurufKecil("Air Terjun Efrata")] = QPointF(115, 625);
    koordinatNode_[hurufKecil("Pantai Parapat")] = QPointF(345, 455);
    koordinatNode_[hurufKecil("Pantai Pandan")] = QPointF(255, 575);

    // Klaster Kota Medan
    koordinatNode_[hurufKecil("Mie Aceh Titi Bobrok")] = QPointF(535, 250);
    koordinatNode_[hurufKecil("Durian Ucok Iskandar Muda")] = QPointF(715, 125);
    koordinatNode_[hurufKecil("Ucok Durian")] = QPointF(905, 105);
    koordinatNode_[hurufKecil("Bolu Meranti")] = QPointF(725, 240);
    koordinatNode_[hurufKecil("Istana Maimun")] = QPointF(735, 375);
    koordinatNode_[hurufKecil("Vihara Gunung Timur")] = QPointF(565, 385);
    koordinatNode_[hurufKecil("Makam Pahlawan Medan")] = QPointF(515, 490);
    koordinatNode_[hurufKecil("Masjid Raya Medan")] = QPointF(910, 255);
    koordinatNode_[hurufKecil("Gereja Immanuel")] = QPointF(1080, 175);
    koordinatNode_[hurufKecil("Museum Negeri Sumatera Utara")] = QPointF(935, 390);
    koordinatNode_[hurufKecil("Tjong A Fie Mansion")] = QPointF(1110, 325);
    koordinatNode_[hurufKecil("Rumah Tjong Yong Hian")] = QPointF(1265, 255);
    koordinatNode_[hurufKecil("Kota Lama Kesawan")] = QPointF(1125, 455);
    koordinatNode_[hurufKecil("Rumah Makan Tabona")] = QPointF(1300, 385);
    koordinatNode_[hurufKecil("Lontong Kak Lin")] = QPointF(1465, 360);
    koordinatNode_[hurufKecil("Gedung London Sumatera")] = QPointF(1305, 505);
    koordinatNode_[hurufKecil("Merdeka Walk")] = QPointF(1475, 495);
    koordinatNode_[hurufKecil("Soto Kesawan")] = QPointF(1655, 465);
    koordinatNode_[hurufKecil("Tip Top Restaurant")] = QPointF(1510, 610);
    koordinatNode_[hurufKecil("Kedai Kopi Apek")] = QPointF(1690, 585);

    // Wilayah 2: Sumatera Barat & Selatan (Tengah-Kiri)
    koordinatNode_[hurufKecil("Ngarai Sianok")] = QPointF(425, 595);
    koordinatNode_[hurufKecil("Jam Gadang")] = QPointF(635, 595);
    koordinatNode_[hurufKecil("Lembah Harau")] = QPointF(785, 515);
    koordinatNode_[hurufKecil("Jembatan Ampera")] = QPointF(655, 730);

    // Wilayah 3: Jabodetabek & Jawa Barat (Tengah-Kanan)
    koordinatNode_[hurufKecil("Kota Tua Jakarta")] = QPointF(1085, 625);
    koordinatNode_[hurufKecil("Dufan")] = QPointF(1250, 615);
    koordinatNode_[hurufKecil("Monas")] = QPointF(1170, 735);
    koordinatNode_[hurufKecil("Taman Mini Indonesia")] = QPointF(1345, 735);
    koordinatNode_[hurufKecil("ICE BSD")] = QPointF(945, 770);
    koordinatNode_[hurufKecil("Puncak Bogor")] = QPointF(1215, 865);
    koordinatNode_[hurufKecil("Tangkuban Perahu")] = QPointF(1455, 830);
    koordinatNode_[hurufKecil("Gedung Sate")] = QPointF(1635, 865);
    koordinatNode_[hurufKecil("Taman Safari")] = QPointF(1055, 965);
    koordinatNode_[hurufKecil("Kawah Putih")] = QPointF(1360, 995);

    // Wilayah 4: DIY & Jawa Tengah (Kiri-Bawah)
    koordinatNode_[hurufKecil("Museum Benteng Vredeburg")] = QPointF(185, 825);
    koordinatNode_[hurufKecil("Candi Prambanan")] = QPointF(415, 795);
    koordinatNode_[hurufKecil("Candi Borobudur")] = QPointF(635, 885);
    koordinatNode_[hurufKecil("Keraton Yogyakarta")] = QPointF(185, 1020);
    koordinatNode_[hurufKecil("Malioboro")] = QPointF(415, 1030);
    koordinatNode_[hurufKecil("Pantai Parangtritis")] = QPointF(295, 1200);

    // Wilayah 5: Jawa Timur & Bali (Kanan-Bawah)
    koordinatNode_[hurufKecil("Jatim Park 2")] = QPointF(1025, 1140);
    koordinatNode_[hurufKecil("Gunung Bromo")] = QPointF(1290, 1135);
    koordinatNode_[hurufKecil("Kawah Ijen")] = QPointF(1560, 1135);
    koordinatNode_[hurufKecil("Tanah Lot")] = QPointF(1830, 1045);
    koordinatNode_[hurufKecil("Ubud Monkey Forest")] = QPointF(2085, 1085);
    koordinatNode_[hurufKecil("Pantai Kuta")] = QPointF(1795, 1220);
    koordinatNode_[hurufKecil("Pantai Pandawa")] = QPointF(2050, 1235);

    // Penempatan arah label agar bersih dan tidak menumpuk
    arahLabel_[hurufKecil("Bukit Lawang")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Gunung Sibayak")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Taman Alam Lumbini")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Air Terjun Sipiso-piso")] = ArahLabel::Kiri;
    arahLabel_[hurufKecil("Pulau Samosir")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Air Terjun Efrata")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Pantai Pandan")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Durian Ucok Iskandar Muda")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Ucok Durian")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Gereja Immanuel")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Rumah Tjong Yong Hian")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Lontong Kak Lin")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Soto Kesawan")] = ArahLabel::Kanan;
    arahLabel_[hurufKecil("Kedai Kopi Apek")] = ArahLabel::Kanan;
    arahLabel_[hurufKecil("Tip Top Restaurant")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Vihara Gunung Timur")] = ArahLabel::Kiri;
    arahLabel_[hurufKecil("Makam Pahlawan Medan")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Lembah Harau")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Ngarai Sianok")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Jam Gadang")] = ArahLabel::Kanan;
    arahLabel_[hurufKecil("Jembatan Ampera")] = ArahLabel::Kanan;
    arahLabel_[hurufKecil("Kota Tua Jakarta")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Dufan")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Taman Mini Indonesia")] = ArahLabel::Kanan;
    arahLabel_[hurufKecil("ICE BSD")] = ArahLabel::Kiri;
    arahLabel_[hurufKecil("Tangkuban Perahu")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Gedung Sate")] = ArahLabel::Kanan;
    arahLabel_[hurufKecil("Taman Safari")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Kawah Putih")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Museum Benteng Vredeburg")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Candi Prambanan")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Candi Borobudur")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Keraton Yogyakarta")] = ArahLabel::Kiri;
    arahLabel_[hurufKecil("Malioboro")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Pantai Parangtritis")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Jatim Park 2")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Gunung Bromo")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Kawah Ijen")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Tanah Lot")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Ubud Monkey Forest")] = ArahLabel::Atas;
    arahLabel_[hurufKecil("Pantai Kuta")] = ArahLabel::Bawah;
    arahLabel_[hurufKecil("Pantai Pandawa")] = ArahLabel::Bawah;

    daftarWisataTampil_ = daftarWisata_;
}

void MainWindow::aturTampilan() {
    ui->splitterUtama->setSizes({490, 740});
    ui->splitterUtama->setStretchFactor(0, 4);
    ui->splitterUtama->setStretchFactor(1, 6);

    ui->comboKriteria->addItem("Rating", "rating");
    ui->comboKriteria->addItem("Jarak", "jarak");
    ui->comboKriteria->addItem("Abjad", "abjad");

    ui->comboArah->addItem("Ascending (A-Z / Terkecil)", true);
    ui->comboArah->addItem("Descending (Z-A / Terbesar)", false);

    ui->tableWisata->setColumnCount(4);
    ui->tableWisata->setHorizontalHeaderLabels({"Nama Wisata", "Kategori", "Rating", "Jarak (km)"});
    QHeaderView* header = ui->tableWisata->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    header->setMinimumSectionSize(72);
    ui->tableWisata->verticalHeader()->setDefaultSectionSize(34);

    ui->graphicsViewPeta->setScene(scenePeta_);
    scenePeta_->setSceneRect(0, 0, kSceneWidth, kSceneHeight);
    ui->graphicsViewPeta->setFrameShape(QFrame::NoFrame);
    ui->graphicsViewPeta->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    ui->graphicsViewPeta->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    ui->graphicsViewPeta->setResizeAnchor(QGraphicsView::AnchorViewCenter);

    ui->btnZoomIn->setFixedSize(32, 28);
    ui->btnZoomOut->setFixedSize(32, 28);
    ui->btnZoomFit->setFixedSize(48, 28);
    ui->btnTheme->setMinimumWidth(116);

    ui->frameLegenda->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    ui->frameLegenda->raise();
    ui->dotLegRute->setFixedSize(10, 10);
    ui->dotLegTujuan->setFixedSize(10, 10);
    ui->dotLegCari->setFixedSize(10, 10);
    ui->dotLegNormal->setFixedSize(10, 10);
}

void MainWindow::terapkanTema() {
    if (isDarkMode_) {
        ui->btnTheme->setText("Light Mode");
        ui->graphicsViewPeta->setBackgroundBrush(QBrush(QColor("#0F172A")));

        setStyleSheet(R"(
            QMainWindow, QWidget#centralwidget, QStatusBar {
                background-color: #0F172A;
                color: #F1F5F9;
                font-family: "Segoe UI", Arial, sans-serif;
                font-size: 10pt;
            }
            QStatusBar {
                border-top: 1px solid #1E293B;
                color: #94A3B8;
                padding: 2px 8px;
            }
            QFrame#frameTopBar, QFrame#panelKiri, QFrame#panelKanan {
                background-color: #1E293B;
                border: 1px solid #334155;
                border-radius: 10px;
            }
            QFrame#frameHasilRute, QFrame#frameGraph {
                background-color: #0F172A;
                border: 1px solid #334155;
                border-radius: 8px;
            }
            QLabel {
                color: #F1F5F9;
            }
            QLabel#labelAppJudul {
                font-size: 13.5pt;
                font-weight: 700;
                color: #F8FAFC;
            }
            QLabel#labelAppSubjudul, QLabel#labelInfoLinkedList {
                font-size: 9pt;
                color: #94A3B8;
            }
            QLabel#labelJudulKiri, QLabel#labelJudulKanan {
                font-size: 12pt;
                font-weight: 700;
                color: #F8FAFC;
            }
            QLabel#labelJudulGraph, QLabel#labelJudulTree, QLabel#labelJudulQueue {
                font-size: 10pt;
                font-weight: 600;
                color: #E2E8F0;
            }
            QLabel#labelJumlahWisata {
                background-color: #0F172A;
                color: #38BDF8;
                border: 1px solid #1E40AF;
                border-radius: 10px;
                padding: 2px 10px;
                font-size: 9pt;
                font-weight: 600;
            }
            QLabel#labelUrutkan, QLabel#labelAsal, QLabel#labelTujuan {
                color: #CBD5E1;
                font-weight: 500;
            }
            QTabWidget::pane {
                border: 1px solid #334155;
                border-radius: 8px;
                background-color: #1E293B;
                top: -1px;
                padding: 4px;
            }
            QTabBar::tab {
                background-color: #0F172A;
                color: #94A3B8;
                border: 1px solid #334155;
                border-bottom: none;
                border-top-left-radius: 6px;
                border-top-right-radius: 6px;
                padding: 6px 12px;
                margin-right: 4px;
                font-weight: 600;
            }
            QTabBar::tab:selected {
                background-color: #1E293B;
                color: #38BDF8;
                border-color: #334155;
            }
            QTabBar::tab:hover:!selected {
                color: #F1F5F9;
                background-color: #172033;
            }
            QLineEdit, QComboBox {
                background-color: #0F172A;
                border: 1px solid #475569;
                border-radius: 6px;
                padding: 6px 10px;
                min-height: 20px;
                color: #F1F5F9;
                selection-background-color: #0284C7;
                selection-color: #FFFFFF;
            }
            QLineEdit:focus, QComboBox:focus {
                border: 1px solid #38BDF8;
            }
            QComboBox::drop-down {
                border: none;
                width: 22px;
            }
            QComboBox QAbstractItemView {
                background-color: #1E293B;
                color: #F1F5F9;
                border: 1px solid #475569;
                selection-background-color: #0284C7;
                selection-color: #FFFFFF;
                outline: 0;
            }
            QPushButton {
                background-color: #334155;
                border: 1px solid #475569;
                border-radius: 6px;
                padding: 6px 12px;
                min-height: 20px;
                color: #F1F5F9;
                font-weight: 600;
            }
            QPushButton:hover {
                background-color: #475569;
                border-color: #64748B;
            }
            QPushButton:pressed {
                background-color: #1E293B;
            }
            QPushButton#btnCariRute, QPushButton#btnCari, QPushButton#btnTambahAntrean {
                background-color: #0284C7;
                border: 1px solid #0EA5E9;
                color: #FFFFFF;
            }
            QPushButton#btnCariRute:hover, QPushButton#btnCari:hover, QPushButton#btnTambahAntrean:hover {
                background-color: #0EA5E9;
            }
            QPushButton#btnTheme {
                background-color: #0F172A;
                border: 1px solid #38BDF8;
                color: #38BDF8;
                border-radius: 16px;
                padding: 6px 14px;
            }
            QPushButton#btnTheme:hover {
                background-color: #172554;
            }
            QPushButton#btnZoomIn, QPushButton#btnZoomOut, QPushButton#btnZoomFit {
                background-color: #1E293B;
                border: 1px solid #475569;
                color: #F8FAFC;
                padding: 2px 4px;
                min-height: 24px;
                font-size: 10pt;
                font-weight: 700;
            }
            QPushButton#btnZoomIn:hover, QPushButton#btnZoomOut:hover, QPushButton#btnZoomFit:hover {
                background-color: #334155;
                border-color: #38BDF8;
            }
            QTableWidget, QTreeWidget, QListWidget {
                background-color: #0F172A;
                alternate-background-color: #162032;
                color: #F1F5F9;
                border: 1px solid #334155;
                border-radius: 6px;
                selection-background-color: #0369A1;
                selection-color: #FFFFFF;
                gridline-color: #334155;
                outline: 0;
            }
            QTableWidget::item, QTreeWidget::item, QListWidget::item {
                color: #F1F5F9;
                padding: 5px 8px;
                border-bottom: 1px solid #1E293B;
            }
            QTableWidget::item:selected, QTreeWidget::item:selected, QListWidget::item:selected {
                background-color: #0369A1;
                color: #FFFFFF;
            }
            QTableCornerButton::section {
                background-color: #0F172A;
                border: none;
            }
            QHeaderView::section {
                background-color: #0F172A;
                color: #E2E8F0;
                font-weight: 700;
                padding: 8px;
                border: none;
                border-bottom: 1px solid #334155;
                border-right: 1px solid #334155;
            }
            QHeaderView::section:last {
                border-right: none;
            }
            QSplitter::handle {
                background-color: #334155;
                border-radius: 3px;
                margin: 4px 1px;
            }
            QSplitter::handle:hover {
                background-color: #38BDF8;
            }
            QScrollBar:vertical {
                background: #0F172A;
                width: 10px;
                margin: 2px;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical {
                background: #475569;
                min-height: 24px;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical:hover {
                background: #64748B;
            }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
            QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
                background: none;
                height: 0px;
            }
            QScrollBar:horizontal {
                background: #0F172A;
                height: 10px;
                margin: 2px;
                border-radius: 5px;
            }
            QScrollBar::handle:horizontal {
                background: #475569;
                min-width: 24px;
                border-radius: 5px;
            }
            QScrollBar::handle:horizontal:hover {
                background: #64748B;
            }
            QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
            QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
                background: none;
                width: 0px;
            }
            QFrame#frameLegenda {
                background-color: rgba(15, 23, 42, 232);
                border: 1px solid #334155;
                border-radius: 8px;
                margin: 10px;
            }
            QLabel#labelJudulLegenda {
                font-size: 9pt;
                font-weight: 700;
                color: #F8FAFC;
                padding-bottom: 2px;
            }
            QLabel#textLegRute, QLabel#textLegTujuan, QLabel#textLegCari, QLabel#textLegNormal {
                font-size: 8.5pt;
                color: #CBD5E1;
            }
            QLabel#dotLegRute {
                background-color: #38BDF8;
                border: 1px solid #E0F2FE;
                border-radius: 5px;
            }
            QLabel#dotLegTujuan {
                background-color: #10B981;
                border: 1px solid #D1FAE5;
                border-radius: 5px;
            }
            QLabel#dotLegCari {
                background-color: #F59E0B;
                border: 1px solid #FEF3C7;
                border-radius: 5px;
            }
            QLabel#dotLegNormal {
                background-color: #64748B;
                border: 1px solid #94A3B8;
                border-radius: 5px;
            }
        )");
    } else {
        ui->btnTheme->setText("Dark Mode");
        ui->graphicsViewPeta->setBackgroundBrush(QBrush(QColor("#FFFFFF")));

        setStyleSheet(R"(
            QMainWindow, QWidget#centralwidget, QStatusBar {
                background-color: #F8FAFC;
                color: #0F172A;
                font-family: "Segoe UI", Arial, sans-serif;
                font-size: 10pt;
            }
            QStatusBar {
                border-top: 1px solid #E2E8F0;
                color: #475569;
                padding: 2px 8px;
            }
            QFrame#frameTopBar, QFrame#panelKiri, QFrame#panelKanan {
                background-color: #FFFFFF;
                border: 1px solid #DCE3EB;
                border-radius: 10px;
            }
            QFrame#frameHasilRute, QFrame#frameGraph {
                background-color: #F8FAFC;
                border: 1px solid #E2E8F0;
                border-radius: 8px;
            }
            QLabel {
                color: #0F172A;
            }
            QLabel#labelAppJudul {
                font-size: 13.5pt;
                font-weight: 700;
                color: #0F172A;
            }
            QLabel#labelAppSubjudul, QLabel#labelInfoLinkedList {
                font-size: 9pt;
                color: #64748B;
            }
            QLabel#labelJudulKiri, QLabel#labelJudulKanan {
                font-size: 12pt;
                font-weight: 700;
                color: #0F172A;
            }
            QLabel#labelJudulGraph, QLabel#labelJudulTree, QLabel#labelJudulQueue {
                font-size: 10pt;
                font-weight: 600;
                color: #1E293B;
            }
            QLabel#labelJumlahWisata {
                background-color: #E0F2FE;
                color: #0369A1;
                border: 1px solid #BAE6FD;
                border-radius: 10px;
                padding: 2px 10px;
                font-size: 9pt;
                font-weight: 600;
            }
            QLabel#labelUrutkan, QLabel#labelAsal, QLabel#labelTujuan {
                color: #334155;
                font-weight: 500;
            }
            QTabWidget::pane {
                border: 1px solid #E2E8F0;
                border-radius: 8px;
                background-color: #FFFFFF;
                top: -1px;
                padding: 4px;
            }
            QTabBar::tab {
                background-color: #F1F5F9;
                color: #475569;
                border: 1px solid #E2E8F0;
                border-bottom: none;
                border-top-left-radius: 6px;
                border-top-right-radius: 6px;
                padding: 6px 12px;
                margin-right: 4px;
                font-weight: 600;
            }
            QTabBar::tab:selected {
                background-color: #FFFFFF;
                color: #0284C7;
                border-color: #CBD5E1;
            }
            QTabBar::tab:hover:!selected {
                color: #0F172A;
                background-color: #E2E8F0;
            }
            QLineEdit, QComboBox {
                background-color: #FFFFFF;
                border: 1px solid #CBD5E1;
                border-radius: 6px;
                padding: 6px 10px;
                min-height: 20px;
                color: #0F172A;
                selection-background-color: #0284C7;
                selection-color: #FFFFFF;
            }
            QLineEdit:focus, QComboBox:focus {
                border: 1px solid #0284C7;
            }
            QComboBox::drop-down {
                border: none;
                width: 22px;
            }
            QComboBox QAbstractItemView {
                background-color: #FFFFFF;
                color: #0F172A;
                border: 1px solid #CBD5E1;
                selection-background-color: #E0F2FE;
                selection-color: #0F172A;
                outline: 0;
            }
            QPushButton {
                background-color: #FFFFFF;
                border: 1px solid #CBD5E1;
                border-radius: 6px;
                padding: 6px 12px;
                min-height: 20px;
                color: #0F172A;
                font-weight: 600;
            }
            QPushButton:hover {
                background-color: #F1F5F9;
                border-color: #94A3B8;
            }
            QPushButton:pressed {
                background-color: #E2E8F0;
            }
            QPushButton#btnCariRute, QPushButton#btnCari, QPushButton#btnTambahAntrean {
                background-color: #0284C7;
                border: 1px solid #0284C7;
                color: #FFFFFF;
            }
            QPushButton#btnCariRute:hover, QPushButton#btnCari:hover, QPushButton#btnTambahAntrean:hover {
                background-color: #0369A1;
            }
            QPushButton#btnTheme {
                background-color: #F1F5F9;
                border: 1px solid #CBD5E1;
                color: #0F172A;
                border-radius: 16px;
                padding: 6px 14px;
            }
            QPushButton#btnTheme:hover {
                background-color: #E2E8F0;
                border-color: #94A3B8;
            }
            QPushButton#btnZoomIn, QPushButton#btnZoomOut, QPushButton#btnZoomFit {
                background-color: #FFFFFF;
                border: 1px solid #CBD5E1;
                color: #0F172A;
                padding: 2px 4px;
                min-height: 24px;
                font-size: 10pt;
                font-weight: 700;
            }
            QPushButton#btnZoomIn:hover, QPushButton#btnZoomOut:hover, QPushButton#btnZoomFit:hover {
                background-color: #F1F5F9;
                border-color: #0284C7;
            }
            QTableWidget, QTreeWidget, QListWidget {
                background-color: #FFFFFF;
                alternate-background-color: #F8FAFC;
                color: #0F172A;
                border: 1px solid #CBD5E1;
                border-radius: 6px;
                selection-background-color: #DBEAFE;
                selection-color: #0F172A;
                gridline-color: #E2E8F0;
                outline: 0;
            }
            QTableWidget::item, QTreeWidget::item, QListWidget::item {
                color: #0F172A;
                padding: 5px 8px;
                border-bottom: 1px solid #E2E8F0;
            }
            QTableWidget::item:selected, QTreeWidget::item:selected, QListWidget::item:selected {
                background-color: #DBEAFE;
                color: #0F172A;
            }
            QTableCornerButton::section {
                background-color: #F1F5F9;
                border: none;
            }
            QHeaderView::section {
                background-color: #F1F5F9;
                color: #0F172A;
                font-weight: 700;
                padding: 8px;
                border: none;
                border-bottom: 1px solid #CBD5E1;
                border-right: 1px solid #E2E8F0;
            }
            QHeaderView::section:last {
                border-right: none;
            }
            QSplitter::handle {
                background-color: #E2E8F0;
                border-radius: 3px;
                margin: 4px 1px;
            }
            QSplitter::handle:hover {
                background-color: #94A3B8;
            }
            QScrollBar:vertical {
                background: #F1F5F9;
                width: 10px;
                margin: 2px;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical {
                background: #CBD5E1;
                min-height: 24px;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical:hover {
                background: #94A3B8;
            }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
            QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
                background: none;
                height: 0px;
            }
            QScrollBar:horizontal {
                background: #F1F5F9;
                height: 10px;
                margin: 2px;
                border-radius: 5px;
            }
            QScrollBar::handle:horizontal {
                background: #CBD5E1;
                min-width: 24px;
                border-radius: 5px;
            }
            QScrollBar::handle:horizontal:hover {
                background: #94A3B8;
            }
            QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
            QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
                background: none;
                width: 0px;
            }
            QFrame#frameLegenda {
                background-color: rgba(255, 255, 255, 238);
                border: 1px solid #CBD5E1;
                border-radius: 8px;
                margin: 10px;
            }
            QLabel#labelJudulLegenda {
                font-size: 9pt;
                font-weight: 700;
                color: #0F172A;
                padding-bottom: 2px;
            }
            QLabel#textLegRute, QLabel#textLegTujuan, QLabel#textLegCari, QLabel#textLegNormal {
                font-size: 8.5pt;
                color: #334155;
            }
            QLabel#dotLegRute {
                background-color: #0284C7;
                border: 1px solid #FFFFFF;
                border-radius: 5px;
            }
            QLabel#dotLegTujuan {
                background-color: #10B981;
                border: 1px solid #FFFFFF;
                border-radius: 5px;
            }
            QLabel#dotLegCari {
                background-color: #F59E0B;
                border: 1px solid #FFFFFF;
                border-radius: 5px;
            }
            QLabel#dotLegNormal {
                background-color: #94A3B8;
                border: 1px solid #64748B;
                border-radius: 5px;
            }
        )");
    }

    perbaruiTabel(daftarWisataTampil_);
    perbaruiLabelHasilRute();
    renderGraph();
}

void MainWindow::refreshSemuaWidget() {
    perbaruiComboKategori();
    perbaruiComboLokasi();
    perbaruiTreeKategoriUI();
    perbaruiAntreanUI();
    terapkanFilterDanUrutan();
    renderGraph();
}

void MainWindow::terapkanFilterDanUrutan() {
    const QString keyword = ui->lineCari->text();
    const QString kategoriDipilih = ui->comboKategori->currentData().toString();
    nodeSorotan_.clear();

    std::vector<TempatWisata> dasar;
    if (teksKosongAtauSpasi(keyword)) {
        dasar = daftarWisata_;
    } else {
        dasar = cariWisata(daftarWisata_, keyword.toStdString());
    }

    daftarWisataTampil_.clear();
    for (const TempatWisata& w : dasar) {
        if (kategoriDipilih.isEmpty() ||
            hurufKecil(w.kategori) == hurufKecil(kategoriDipilih.toStdString())) {
            daftarWisataTampil_.push_back(w);
        }
    }

    if (!teksKosongAtauSpasi(keyword) || !kategoriDipilih.isEmpty()) {
        for (const TempatWisata& w : daftarWisataTampil_) {
            nodeSorotan_.insert(hurufKecil(w.nama));
        }
    }

    const QString kriteria = ui->comboKriteria->currentData().toString();
    const bool ascending = ui->comboArah->currentData().toBool();

    if (kriteria == "rating") {
        sortingRating(daftarWisataTampil_, ascending);
    } else if (kriteria == "jarak") {
        sortingJarak(daftarWisataTampil_, ascending);
    } else {
        sortingAbjad(daftarWisataTampil_, ascending);
    }

    perbaruiTabel(daftarWisataTampil_);
}

void MainWindow::perbaruiTabel(const std::vector<TempatWisata>& data) {
    ui->tableWisata->setRowCount(static_cast<int>(data.size()));

    const QColor warnaTeks = isDarkMode_ ? QColor("#F1F5F9") : QColor("#0F172A");
    const QColor warnaKategori = isDarkMode_ ? QColor("#7DD3FC") : QColor("#0369A1");
    const QColor warnaAksenRating = isDarkMode_ ? QColor("#FBBF24") : QColor("#B45309");

    for (int baris = 0; baris < static_cast<int>(data.size()); ++baris) {
        const TempatWisata& item = data[static_cast<size_t>(baris)];

        auto* itemNama = new QTableWidgetItem(QString::fromStdString(item.nama));
        auto* itemKategori = new QTableWidgetItem(QString::fromStdString(item.kategori));
        auto* itemRating = new QTableWidgetItem(QString::number(item.rating, 'f', 1));
        auto* itemJarak = new QTableWidgetItem(QString("%1 km").arg(item.jarak, 0, 'f', 1));

        itemNama->setForeground(QBrush(warnaTeks));
        itemKategori->setForeground(QBrush(warnaKategori));
        itemRating->setForeground(QBrush(warnaAksenRating));
        itemJarak->setForeground(QBrush(warnaTeks));

        QFont fontNama = itemNama->font();
        fontNama.setWeight(QFont::Medium);
        itemNama->setFont(fontNama);

        QFont fontRating = itemRating->font();
        fontRating.setWeight(QFont::Bold);
        itemRating->setFont(fontRating);

        itemKategori->setTextAlignment(Qt::AlignCenter);
        itemRating->setTextAlignment(Qt::AlignCenter);
        itemJarak->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        ui->tableWisata->setItem(baris, 0, itemNama);
        ui->tableWisata->setItem(baris, 1, itemKategori);
        ui->tableWisata->setItem(baris, 2, itemRating);
        ui->tableWisata->setItem(baris, 3, itemJarak);
    }

    if (data.size() == daftarWisata_.size()) {
        ui->labelJumlahWisata->setText(QString("%1 Destinasi").arg(data.size()));
    } else {
        ui->labelJumlahWisata->setText(QString("%1 / %2 Cocok").arg(data.size()).arg(daftarWisata_.size()));
    }
}

void MainWindow::perbaruiComboKategori() {
    const QString sebelumnya = ui->comboKategori->currentData().toString();
    ui->comboKategori->blockSignals(true);
    ui->comboKategori->clear();
    ui->comboKategori->addItem("Semua Kategori", "");

    for (const std::string& kat : treeKategori_.daftarKategori()) {
        const QString teks = QString::fromStdString(kat);
        ui->comboKategori->addItem(teks, teks);
    }

    const int idx = ui->comboKategori->findData(sebelumnya);
    ui->comboKategori->setCurrentIndex(idx >= 0 ? idx : 0);
    ui->comboKategori->blockSignals(false);
}

void MainWindow::perbaruiComboLokasi() {
    const QString asalSebelumnya = ui->comboAsal->currentText();
    const QString tujuanSebelumnya = ui->comboTujuan->currentText();

    ui->comboAsal->clear();
    ui->comboTujuan->clear();

    const std::vector<std::string> lokasi = peta_.daftarLokasi();
    for (const std::string& nama : lokasi) {
        const QString teks = QString::fromStdString(nama);
        ui->comboAsal->addItem(teks);
        ui->comboTujuan->addItem(teks);
    }

    if (!asalSebelumnya.isEmpty()) {
        const int idx = ui->comboAsal->findText(asalSebelumnya);
        if (idx >= 0) {
            ui->comboAsal->setCurrentIndex(idx);
        }
    }
    if (!tujuanSebelumnya.isEmpty()) {
        const int idx = ui->comboTujuan->findText(tujuanSebelumnya);
        if (idx >= 0) {
            ui->comboTujuan->setCurrentIndex(idx);
        }
    }
}

void MainWindow::perbaruiTreeKategoriUI() {
    ui->treeKategoriWidget->clear();

    auto* rootItem = new QTreeWidgetItem(ui->treeKategoriWidget);
    rootItem->setText(0, QString("Wisata (%1)").arg(daftarWisata_.size()));
    QFont fontRoot = rootItem->font(0);
    fontRoot.setBold(true);
    rootItem->setFont(0, fontRoot);

    for (const std::string& kat : treeKategori_.daftarKategori()) {
        const std::vector<std::string> anggota = treeKategori_.daftarWisataDiKategori(kat);
        auto* katItem = new QTreeWidgetItem(rootItem);
        katItem->setText(0, QString("%1 (%2)").arg(QString::fromStdString(kat)).arg(anggota.size()));
        katItem->setData(0, Qt::UserRole, QString::fromStdString(kat));
        katItem->setData(0, Qt::UserRole + 1, "kategori");

        QFont fontKat = katItem->font(0);
        fontKat.setBold(true);
        katItem->setFont(0, fontKat);

        for (const std::string& namaWisata : anggota) {
            auto* childItem = new QTreeWidgetItem(katItem);
            childItem->setText(0, QString::fromStdString(namaWisata));
            childItem->setData(0, Qt::UserRole, QString::fromStdString(namaWisata));
            childItem->setData(0, Qt::UserRole + 1, "wisata");
        }
    }

    rootItem->setExpanded(true);
}

void MainWindow::perbaruiAntreanUI() {
    ui->listAntrean->clear();
    const std::vector<std::string> isi = antrean_.daftarAntrean();
    for (size_t i = 0; i < isi.size(); ++i) {
        ui->listAntrean->addItem(QString("%1. %2").arg(i + 1).arg(QString::fromStdString(isi[i])));
    }

    ui->labelInfoLinkedList->setText(
        QString("Linked List: %1 node | Graph: %2 jalur | Antrean: %3")
            .arg(linkedList_.ukuran())
            .arg(peta_.daftarJalan().size())
            .arg(antrean_.ukuran())
    );
}

void MainWindow::perbaruiLabelHasilRute() {
    if (!ruteSudahDicari_) {
        const QString warnaHint = isDarkMode_ ? "#94A3B8" : "#475569";
        ui->labelHasilRute->setText(
            QString("<span style='color:%1;'>Pilih lokasi asal dan tujuan, lalu klik Cari Rute.</span>")
                .arg(warnaHint)
        );
        return;
    }

    if (!ruteTerakhir_.ditemukan) {
        const QString warnaError = isDarkMode_ ? "#F87171" : "#DC2626";
        const QString warnaTeks = isDarkMode_ ? "#E2E8F0" : "#334155";
        ui->labelHasilRute->setText(
            QString("<span style='color:%1; font-weight:700;'>Rute Tidak Ditemukan:</span><br>"
                    "<span style='color:%2;'>Tidak ada jalur yang menghubungkan lokasi asal dan tujuan tersebut.</span>")
                .arg(warnaError, warnaTeks)
        );
        return;
    }

    QStringList bagianJalur;
    for (const std::string& simpul : ruteTerakhir_.jalur) {
        bagianJalur << escapeHtml(simpul);
    }

    const QString warnaJudul = isDarkMode_ ? "#34D399" : "#15803D";
    const QString warnaJalur = isDarkMode_ ? "#F1F5F9" : "#0F172A";
    const QString warnaBadgeBg = isDarkMode_ ? "#1E293B" : "#E2E8F0";
    const QString warnaBadgeTeks = isDarkMode_ ? "#38BDF8" : "#0369A1";

    const QString jalurHtml = bagianJalur.join(" &rarr; ");
    const QString pesan = QString(
        "<div style='line-height: 1.45;'>"
        "<div style='color:%1; font-weight:700; font-size:10.5pt; margin-bottom:4px;'>"
        "Rute Terpendek Ditemukan:"
        "</div>"
        "<div style='color:%2; margin-bottom:8px;'>%3</div>"
        "<div style='background-color:%4; display:inline-block; padding:4px 10px; "
        "border-radius:4px; font-weight:700; color:%5;'>"
        "Total Jarak: %6 km"
        "</div>"
        "</div>"
    ).arg(warnaJudul, warnaJalur, jalurHtml, warnaBadgeBg, warnaBadgeTeks).arg(ruteTerakhir_.totalJarak);

    ui->labelHasilRute->setText(pesan);
}

QPointF MainWindow::posisiNodeUntuk(const std::string& namaLokasi, size_t indeksFallback, size_t totalLokasi) const {
    const std::string key = hurufKecil(namaLokasi);
    auto it = koordinatNode_.find(key);
    if (it != koordinatNode_.end()) {
        return it->second;
    }

    const double sudut = (totalLokasi > 0)
        ? (2.0 * 3.14159265358979323846 * static_cast<double>(indeksFallback) / static_cast<double>(totalLokasi))
        : 0.0;
    return QPointF(kSceneWidth / 2.0 + 700.0 * std::cos(sudut),
                   kSceneHeight / 2.0 + 440.0 * std::sin(sudut));
}

void MainWindow::renderGraph() {
    scenePeta_->clear();
    scenePeta_->setSceneRect(0, 0, kSceneWidth, kSceneHeight);
    posisiNodeAktif_.clear();

    const std::vector<std::string> semuaLokasi = peta_.daftarLokasi();
    const std::vector<JalanWisata> semuaJalan = peta_.daftarJalan();

    for (size_t i = 0; i < semuaLokasi.size(); ++i) {
        posisiNodeAktif_[hurufKecil(semuaLokasi[i])] = posisiNodeUntuk(semuaLokasi[i], i, semuaLokasi.size());
    }

    std::set<std::pair<std::string, std::string>> sisiRute;
    std::set<std::string> nodeRute;
    std::string keyAsalRute;
    std::string keyTujuanRute;

    if (ruteTerakhir_.ditemukan && !ruteTerakhir_.jalur.empty()) {
        keyAsalRute = hurufKecil(ruteTerakhir_.jalur.front());
        keyTujuanRute = hurufKecil(ruteTerakhir_.jalur.back());
        for (size_t i = 0; i < ruteTerakhir_.jalur.size(); ++i) {
            nodeRute.insert(hurufKecil(ruteTerakhir_.jalur[i]));
            if (i + 1 < ruteTerakhir_.jalur.size()) {
                sisiRute.insert(buatKunciSisi(ruteTerakhir_.jalur[i], ruteTerakhir_.jalur[i + 1]));
            }
        }
    }

    const bool pencarianAktif = !teksKosongAtauSpasi(ui->lineCari->text());
    const bool sorotanAktif = pencarianAktif || !nodeSorotan_.empty();

    const QColor warnaGarisNormal = isDarkMode_
        ? (sorotanAktif ? QColor("#1E293B") : QColor("#334155"))
        : (sorotanAktif ? QColor("#E2E8F0") : QColor("#CBD5E1"));
    const QColor warnaGarisRute = isDarkMode_ ? QColor("#38BDF8") : QColor("#0284C7");
    const QColor warnaGlowRute = isDarkMode_ ? QColor(56, 189, 248, 70) : QColor(14, 165, 233, 75);
    const QColor warnaGarisCari = isDarkMode_ ? QColor("#FBBF24") : QColor("#F59E0B");
    const QColor warnaGlowCari = isDarkMode_ ? QColor(251, 191, 36, 65) : QColor(245, 158, 11, 70);

    const QColor warnaPillBgNormal = isDarkMode_ ? QColor(15, 23, 42, 225) : QColor(255, 255, 255, 230);
    const QColor warnaPillBorderNormal = isDarkMode_ ? QColor("#334155") : QColor("#E2E8F0");
    const QColor warnaPillTeksNormal = isDarkMode_ ? QColor("#94A3B8") : QColor("#64748B");

    const QColor warnaPillBgRute = isDarkMode_ ? QColor("#082F49") : QColor("#F0F9FF");
    const QColor warnaPillBorderRute = isDarkMode_ ? QColor("#38BDF8") : QColor("#7DD3FC");
    const QColor warnaPillTeksRute = isDarkMode_ ? QColor("#7DD3FC") : QColor("#0369A1");

    const QColor warnaPillBgCari = isDarkMode_ ? QColor("#451A03") : QColor("#FFFBEB");
    const QColor warnaPillBorderCari = isDarkMode_ ? QColor("#FBBF24") : QColor("#F59E0B");
    const QColor warnaPillTeksCari = isDarkMode_ ? QColor("#FDE68A") : QColor("#B45309");

    const QFont fontJarak("Segoe UI", 8.5, QFont::Medium);
    const QFont fontJarakAktif("Segoe UI", 8.5, QFont::Bold);
    const QFont fontNode("Segoe UI", 9, QFont::Medium);
    const QFont fontNodeAktif("Segoe UI", 9, QFont::Bold);

    struct InfoLabelNode {
        QRectF rectKotak;
        QPointF posTeks;
        qreal radius = 12.5;
        bool aktif = false;
        bool cocokCari = false;
        bool dalamRute = false;
        bool adalahAsal = false;
        bool adalahTujuan = false;
    };

    std::unordered_map<std::string, InfoLabelNode> infoNodeMap;
    std::vector<QRectF> areaTerpakai;
    areaTerpakai.reserve(semuaLokasi.size() * 2 + semuaJalan.size());

    // Reservasi area legenda pojok kanan atas agar pill jarak tidak masuk ke area legenda
    areaTerpakai.emplace_back(kSceneWidth - 360.0, 0.0, 360.0, 220.0);

    for (const std::string& nama : semuaLokasi) {
        const std::string key = hurufKecil(nama);
        const QPointF pusat = posisiNodeAktif_[key];

        InfoLabelNode info;
        info.adalahAsal = (key == keyAsalRute);
        info.adalahTujuan = (key == keyTujuanRute);
        info.dalamRute = (nodeRute.count(key) > 0);
        info.cocokCari = (nodeSorotan_.count(key) > 0);
        info.aktif = info.dalamRute || info.cocokCari;
        info.radius = (info.cocokCari || info.dalamRute) ? 16.0 : 13.0;

        const QString namaQt = QString::fromStdString(nama);
        const QFont& fNode = info.aktif ? fontNodeAktif : fontNode;
        const QFontMetricsF fmNode(fNode);
        const QRectF teksRect = fmNode.boundingRect(namaQt);

        ArahLabel arah = ArahLabel::Bawah;
        auto itArah = arahLabel_.find(key);
        if (itArah != arahLabel_.end()) {
            arah = itArah->second;
        }

        qreal labelX = pusat.x() - teksRect.width() / 2.0;
        qreal labelY = pusat.y() + info.radius + 6.0;

        switch (arah) {
        case ArahLabel::Atas:
            labelX = pusat.x() - teksRect.width() / 2.0;
            labelY = pusat.y() - info.radius - teksRect.height() - 7.0;
            break;
        case ArahLabel::Bawah:
            labelX = pusat.x() - teksRect.width() / 2.0;
            labelY = pusat.y() + info.radius + 6.0;
            break;
        case ArahLabel::Kiri:
            labelX = pusat.x() - info.radius - teksRect.width() - 12.0;
            labelY = pusat.y() - teksRect.height() / 2.0;
            break;
        case ArahLabel::Kanan:
            labelX = pusat.x() + info.radius + 12.0;
            labelY = pusat.y() - teksRect.height() / 2.0;
            break;
        }

        info.posTeks = QPointF(labelX, labelY);
        info.rectKotak = QRectF(labelX - 5.0, labelY - 1.5, teksRect.width() + 10.0, teksRect.height() + 3.0);
        infoNodeMap.emplace(key, info);

        const qreal rPad = info.radius + 8.0;
        areaTerpakai.emplace_back(pusat.x() - rPad, pusat.y() - rPad, rPad * 2.0, rPad * 2.0);
        areaTerpakai.push_back(info.rectKotak.adjusted(-4.0, -3.0, 4.0, 3.0));
    }

    auto cariRectPillBebas = [&](const QPointF& p1, const QPointF& p2, qreal boxW, qreal boxH) {
        const qreal dx = p2.x() - p1.x();
        const qreal dy = p2.y() - p1.y();
        const qreal panjang = std::hypot(dx, dy);
        const QPointF normal = (panjang > 1e-3) ? QPointF(-dy / panjang, dx / panjang) : QPointF(0.0, -1.0);

        const double kandidatT[] = {0.50, 0.40, 0.60, 0.32, 0.68, 0.24, 0.76};
        const double kandidatOffset[] = {0.0, 14.0, -14.0, 26.0, -26.0};

        QRectF terbaik;
        double minSkorTumpang = 1e18;

        for (const double off : kandidatOffset) {
            for (const double t : kandidatT) {
                const QPointF titik(p1.x() + dx * t + normal.x() * off,
                                    p1.y() + dy * t + normal.y() * off);
                const QRectF kandidat(titik.x() - boxW / 2.0, titik.y() - boxH / 2.0, boxW, boxH);

                double skorTumpang = 0.0;
                for (const QRectF& terpakai : areaTerpakai) {
                    if (kandidat.intersects(terpakai)) {
                        const QRectF irisan = kandidat.intersected(terpakai);
                        skorTumpang += irisan.width() * irisan.height();
                    }
                }
                if (skorTumpang <= 0.1) {
                    areaTerpakai.push_back(kandidat.adjusted(-3.0, -2.0, 3.0, 2.0));
                    return kandidat;
                }
                if (skorTumpang < minSkorTumpang) {
                    minSkorTumpang = skorTumpang;
                    terbaik = kandidat;
                }
            }
        }

        areaTerpakai.push_back(terbaik.adjusted(-3.0, -2.0, 3.0, 2.0));
        return terbaik;
    };

    enum class StatusSisi { Normal, Cari, Rute };

    auto tentukanStatusSisi = [&](const JalanWisata& jalan) {
        const bool dalamRute = sisiRute.count(buatKunciSisi(jalan.asal, jalan.tujuan)) > 0;
        if (dalamRute) {
            return StatusSisi::Rute;
        }
        if (sorotanAktif) {
            const std::string ka = hurufKecil(jalan.asal);
            const std::string kb = hurufKecil(jalan.tujuan);
            if (nodeSorotan_.count(ka) > 0 || nodeSorotan_.count(kb) > 0) {
                return StatusSisi::Cari;
            }
        }
        return StatusSisi::Normal;
    };

    auto gambarSatuJalan = [&](const JalanWisata& jalan, StatusSisi status) {
        const QPointF p1 = posisiNodeAktif_[hurufKecil(jalan.asal)];
        const QPointF p2 = posisiNodeAktif_[hurufKecil(jalan.tujuan)];

        const bool disorotCari = (status == StatusSisi::Cari);
        const bool disorotRute = (status == StatusSisi::Rute);
        const bool aktif = disorotCari || disorotRute;

        if (disorotRute) {
            auto* glowLine = scenePeta_->addLine(
                QLineF(p1, p2),
                QPen(warnaGlowRute, 9.5, Qt::SolidLine, Qt::RoundCap)
            );
            glowLine->setZValue(1.5);

            auto* mainLine = scenePeta_->addLine(
                QLineF(p1, p2),
                QPen(warnaGarisRute, 3.6, Qt::SolidLine, Qt::RoundCap)
            );
            mainLine->setZValue(2.0);
        } else if (disorotCari) {
            auto* glowLine = scenePeta_->addLine(
                QLineF(p1, p2),
                QPen(warnaGlowCari, 8.5, Qt::SolidLine, Qt::RoundCap)
            );
            glowLine->setZValue(1.7);

            auto* mainLine = scenePeta_->addLine(
                QLineF(p1, p2),
                QPen(warnaGarisCari, 3.0, Qt::SolidLine, Qt::RoundCap)
            );
            mainLine->setZValue(2.2);
        } else {
            auto* line = scenePeta_->addLine(
                QLineF(p1, p2),
                QPen(warnaGarisNormal, 1.7, Qt::SolidLine, Qt::RoundCap)
            );
            line->setZValue(0.5);
        }

        const QString labelJarak = QString("%1 km").arg(jalan.jarak);
        const QFont& fontDipakai = aktif ? fontJarakAktif : fontJarak;
        const QFontMetricsF fm(fontDipakai);
        const QRectF teksRect = fm.boundingRect(labelJarak);

        const qreal padX = 6.0;
        const qreal padY = 2.0;
        const qreal boxW = teksRect.width() + padX * 2.0;
        const qreal boxH = teksRect.height() + padY * 2.0;
        const QRectF pillRect = cariRectPillBebas(p1, p2, boxW, boxH);

        const QColor& bgPill = disorotCari ? warnaPillBgCari : (disorotRute ? warnaPillBgRute : warnaPillBgNormal);
        const QColor& bdPill = disorotCari ? warnaPillBorderCari : (disorotRute ? warnaPillBorderRute : warnaPillBorderNormal);
        const QColor& txPill = disorotCari ? warnaPillTeksCari : (disorotRute ? warnaPillTeksRute : warnaPillTeksNormal);

        const qreal zPill = disorotCari ? 3.2 : (disorotRute ? 3.0 : 1.0);
        auto* pill = scenePeta_->addRect(
            pillRect,
            QPen(bdPill, 1.0),
            QBrush(bgPill)
        );
        pill->setZValue(zPill);

        auto* teksItem = scenePeta_->addSimpleText(labelJarak, fontDipakai);
        teksItem->setBrush(QBrush(txPill));
        teksItem->setPos(pillRect.center().x() - teksRect.width() / 2.0,
                         pillRect.center().y() - teksRect.height() / 2.0 - 1.0);
        teksItem->setZValue(zPill + 0.3);
    };

    for (const StatusSisi targetStatus : {StatusSisi::Cari, StatusSisi::Rute, StatusSisi::Normal}) {
        for (const JalanWisata& jalan : semuaJalan) {
            if (tentukanStatusSisi(jalan) == targetStatus) {
                gambarSatuJalan(jalan, targetStatus);
            }
        }
    }

    for (const std::string& nama : semuaLokasi) {
        const std::string key = hurufKecil(nama);
        const QPointF pusat = posisiNodeAktif_[key];
        const InfoLabelNode& info = infoNodeMap.at(key);

        const bool adalahAsal = info.adalahAsal;
        const bool adalahTujuan = info.adalahTujuan;
        const bool dalamRute = info.dalamRute;
        const bool cocokCari = info.cocokCari;
        const bool aktif = info.aktif;
        const qreal radius = info.radius;

        if (cocokCari) {
            auto* haloCari = scenePeta_->addEllipse(
                pusat.x() - (radius + 9.0),
                pusat.y() - (radius + 9.0),
                (radius + 9.0) * 2.0,
                (radius + 9.0) * 2.0,
                QPen(warnaGarisCari, 2.0, Qt::DashLine),
                QBrush(warnaGlowCari)
            );
            haloCari->setZValue(4.2);
        } else if (dalamRute) {
            const QColor warnaHalo = adalahTujuan
                ? (isDarkMode_ ? QColor(52, 211, 153, 75) : QColor(16, 185, 129, 75))
                : (isDarkMode_ ? QColor(56, 189, 248, 75) : QColor(14, 165, 233, 75));
            auto* halo = scenePeta_->addEllipse(
                pusat.x() - (radius + 6.5),
                pusat.y() - (radius + 6.5),
                (radius + 6.5) * 2.0,
                (radius + 6.5) * 2.0,
                Qt::NoPen,
                QBrush(warnaHalo)
            );
            halo->setZValue(4.0);
        }

        QColor warnaIsi = isDarkMode_ ? QColor("#334155") : QColor("#E2E8F0");
        QColor warnaTepi = isDarkMode_ ? QColor("#64748B") : QColor("#64748B");
        QColor warnaTitik = isDarkMode_ ? QColor("#CBD5E1") : QColor("#475569");

        if (sorotanAktif && !aktif) {
            warnaIsi = isDarkMode_ ? QColor("#1E293B") : QColor("#F1F5F9");
            warnaTepi = isDarkMode_ ? QColor("#475569") : QColor("#94A3B8");
            warnaTitik = isDarkMode_ ? QColor("#64748B") : QColor("#94A3B8");
        }

        if (cocokCari && !dalamRute) {
            warnaIsi = QColor("#F59E0B");
            warnaTepi = QColor("#FFFFFF");
            warnaTitik = QColor("#FFFFFF");
        } else if (adalahTujuan) {
            warnaIsi = QColor("#10B981");
            warnaTepi = cocokCari ? warnaGarisCari : QColor("#FFFFFF");
            warnaTitik = QColor("#FFFFFF");
        } else if (adalahAsal) {
            warnaIsi = isDarkMode_ ? QColor("#0EA5E9") : QColor("#0284C7");
            warnaTepi = cocokCari ? warnaGarisCari : QColor("#FFFFFF");
            warnaTitik = QColor("#FFFFFF");
        } else if (dalamRute) {
            warnaIsi = isDarkMode_ ? QColor("#0284C7") : QColor("#0EA5E9");
            warnaTepi = cocokCari ? warnaGarisCari : QColor("#FFFFFF");
            warnaTitik = QColor("#FFFFFF");
        }

        auto* lingkaran = scenePeta_->addEllipse(
            pusat.x() - radius,
            pusat.y() - radius,
            radius * 2.0,
            radius * 2.0,
            QPen(warnaTepi, aktif ? 2.6 : 1.8),
            QBrush(warnaIsi)
        );
        lingkaran->setZValue(4.5);

        const qreal innerR = aktif ? 4.5 : 3.5;
        auto* titikTengah = scenePeta_->addEllipse(
            pusat.x() - innerR,
            pusat.y() - innerR,
            innerR * 2.0,
            innerR * 2.0,
            Qt::NoPen,
            QBrush(warnaTitik)
        );
        titikTengah->setZValue(5.0);

        const QString namaQt = QString::fromStdString(nama);
        const QFont& fNode = aktif ? fontNodeAktif : fontNode;

        QColor bgLabel = isDarkMode_ ? QColor(15, 23, 42, 230) : QColor(255, 255, 255, 235);
        QColor borderLabel = Qt::transparent;
        QColor teksLabel = isDarkMode_
            ? (aktif ? QColor("#F8FAFC") : QColor("#94A3B8"))
            : (aktif ? QColor("#0F172A") : QColor("#475569"));

        if (cocokCari) {
            bgLabel = isDarkMode_ ? QColor("#451A03") : QColor("#FFFBEB");
            borderLabel = warnaGarisCari;
            teksLabel = isDarkMode_ ? QColor("#FDE68A") : QColor("#92400E");
        } else if (sorotanAktif && !dalamRute) {
            teksLabel = isDarkMode_ ? QColor("#64748B") : QColor("#94A3B8");
        }

        auto* latarLabel = scenePeta_->addRect(
            info.rectKotak,
            cocokCari ? QPen(borderLabel, 1.2) : QPen(Qt::NoPen),
            QBrush(bgLabel)
        );
        latarLabel->setZValue(cocokCari ? 5.6 : 5.2);

        auto* teksNode = scenePeta_->addSimpleText(namaQt, fNode);
        teksNode->setBrush(QBrush(teksLabel));
        teksNode->setPos(info.posTeks);
        teksNode->setZValue(cocokCari ? 5.8 : 5.5);
    }

    if (!zoomManual_) {
        sesuaikanTampilanGraph();
    }
}

void MainWindow::sesuaikanTampilanGraph() {
    if (scenePeta_->items().isEmpty()) {
        return;
    }
    ui->graphicsViewPeta->resetTransform();
    ui->graphicsViewPeta->fitInView(scenePeta_->sceneRect().adjusted(-20, -20, 20, 20), Qt::KeepAspectRatio);
}

void MainWindow::fokusKeNode(const std::string& namaLokasi) {
    const std::string key = hurufKecil(namaLokasi);
    auto it = posisiNodeAktif_.find(key);
    if (it == posisiNodeAktif_.end()) {
        return;
    }

    zoomManual_ = true;
    const QTransform current = ui->graphicsViewPeta->transform();
    if (current.m11() < 0.85) {
        ui->graphicsViewPeta->setTransform(QTransform::fromScale(0.9, 0.9));
    }
    ui->graphicsViewPeta->centerOn(it->second);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    if (!zoomManual_) {
        sesuaikanTampilanGraph();
    }
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    if (!zoomManual_) {
        sesuaikanTampilanGraph();
    }
}

void MainWindow::onCariTextChanged(const QString& /*teks*/) {
    terapkanFilterDanUrutan();
    renderGraph();

    if (teksKosongAtauSpasi(ui->lineCari->text()) && ui->comboKategori->currentData().toString().isEmpty()) {
        if (!zoomManual_) {
            sesuaikanTampilanGraph();
        }
        statusBar()->showMessage(QString("Menampilkan semua %1 tempat wisata.").arg(daftarWisata_.size()), 2500);
    } else if (daftarWisataTampil_.empty()) {
        statusBar()->showMessage("Tidak ada tempat wisata yang cocok. Tekan Reset untuk mengembalikan semua data.", 3500);
    } else {
        statusBar()->showMessage(QString("Ditemukan %1 tempat wisata yang cocok (tersorot di peta).").arg(daftarWisataTampil_.size()), 3000);
    }
}

void MainWindow::onCariClicked() {
    const QString keyword = ui->lineCari->text();
    if (teksKosongAtauSpasi(keyword) && ui->comboKategori->currentData().toString().isEmpty()) {
        onResetClicked();
        return;
    }

    terapkanFilterDanUrutan();
    renderGraph();

    if (!daftarWisataTampil_.empty()) {
        fokusKeNode(daftarWisataTampil_.front().nama);
        statusBar()->showMessage(
            QString("Fokus peta ke \"%1\" (%2 hasil cocok).")
                .arg(QString::fromStdString(daftarWisataTampil_.front().nama))
                .arg(daftarWisataTampil_.size()),
            3500
        );
    }
}

void MainWindow::onResetClicked() {
    ui->lineCari->blockSignals(true);
    ui->lineCari->clear();
    ui->lineCari->blockSignals(false);

    ui->comboKategori->blockSignals(true);
    ui->comboKategori->setCurrentIndex(0);
    ui->comboKategori->blockSignals(false);

    nodeSorotan_.clear();
    zoomManual_ = false;
    terapkanFilterDanUrutan();
    renderGraph();
    sesuaikanTampilanGraph();
    statusBar()->showMessage("Daftar wisata dan tampilan peta telah di-reset.", 2500);
}

void MainWindow::onKategoriChanged(int /*index*/) {
    terapkanFilterDanUrutan();
    renderGraph();
}

void MainWindow::onUrutkanClicked() {
    terapkanFilterDanUrutan();
}

void MainWindow::onCariRuteClicked() {
    const std::string asal = ui->comboAsal->currentText().toStdString();
    const std::string tujuan = ui->comboTujuan->currentText().toStdString();

    ruteTerakhir_ = peta_.cariRute(asal, tujuan);
    ruteSudahDicari_ = true;

    perbaruiLabelHasilRute();
    renderGraph();
}

void MainWindow::onThemeToggled() {
    isDarkMode_ = !isDarkMode_;
    terapkanTema();
    statusBar()->showMessage(isDarkMode_ ? "Dark Mode diaktifkan." : "Light Mode diaktifkan.", 2500);
}

void MainWindow::onZoomInClicked() {
    zoomManual_ = true;
    ui->graphicsViewPeta->scale(1.18, 1.18);
}

void MainWindow::onZoomOutClicked() {
    zoomManual_ = true;
    ui->graphicsViewPeta->scale(1.0 / 1.18, 1.0 / 1.18);
}

void MainWindow::onZoomFitClicked() {
    zoomManual_ = false;
    if (teksKosongAtauSpasi(ui->lineCari->text()) &&
        ui->comboKategori->currentData().toString().isEmpty() &&
        !nodeSorotan_.empty()) {
        nodeSorotan_.clear();
        renderGraph();
    }
    sesuaikanTampilanGraph();
}

void MainWindow::onTableRowDoubleClicked(int row, int /*column*/) {
    if (row < 0 || row >= static_cast<int>(daftarWisataTampil_.size())) {
        return;
    }
    const std::string& nama = daftarWisataTampil_[static_cast<size_t>(row)].nama;
    nodeSorotan_.clear();
    nodeSorotan_.insert(hurufKecil(nama));
    renderGraph();
    fokusKeNode(nama);
    statusBar()->showMessage(QString("Fokus ke destinasi \"%1\".").arg(QString::fromStdString(nama)), 3000);
}

void MainWindow::onTambahAntreanClicked() {
    const int baris = ui->tableWisata->currentRow();
    if (baris < 0 || baris >= static_cast<int>(daftarWisataTampil_.size())) {
        statusBar()->showMessage("Pilih salah satu baris tempat wisata di tabel terlebih dahulu.", 3000);
        return;
    }

    const std::string& nama = daftarWisataTampil_[static_cast<size_t>(baris)].nama;
    if (antrean_.tambahAntrean(nama)) {
        perbaruiAntreanUI();
        statusBar()->showMessage(QString("\"%1\" ditambahkan ke antrean kunjungan (Queue).").arg(QString::fromStdString(nama)), 3000);
    } else {
        statusBar()->showMessage("Antrean penuh atau nama tidak valid.", 3000);
    }
}

void MainWindow::onProsesAntreanClicked() {
    if (antrean_.kosong()) {
        statusBar()->showMessage("Antrean kunjungan masih kosong.", 2500);
        return;
    }
    const std::string terdepan = antrean_.depan();
    antrean_.prosesAntrean();
    perbaruiAntreanUI();

    nodeSorotan_.clear();
    nodeSorotan_.insert(hurufKecil(terdepan));
    renderGraph();
    fokusKeNode(terdepan);
    statusBar()->showMessage(QString("Memproses antrean terdepan: \"%1\".").arg(QString::fromStdString(terdepan)), 3500);
}

void MainWindow::onBersihkanAntreanClicked() {
    antrean_.bersihkan();
    perbaruiAntreanUI();
    statusBar()->showMessage("Seluruh antrean kunjungan telah dikosongkan.", 2500);
}

void MainWindow::onTreeItemClicked(QTreeWidgetItem* item, int /*column*/) {
    if (!item) {
        return;
    }
    const QString tipe = item->data(0, Qt::UserRole + 1).toString();
    const QString nilai = item->data(0, Qt::UserRole).toString();

    if (tipe == "kategori") {
        const int idx = ui->comboKategori->findData(nilai);
        if (idx >= 0) {
            ui->comboKategori->setCurrentIndex(idx);
        }
        statusBar()->showMessage(QString("Menyorot kategori \"%1\" di tabel dan peta.").arg(nilai), 3000);
    } else if (tipe == "wisata") {
        const std::string nama = nilai.toStdString();
        nodeSorotan_.clear();
        nodeSorotan_.insert(hurufKecil(nama));
        renderGraph();
        fokusKeNode(nama);
        statusBar()->showMessage(QString("Fokus peta ke \"%1\" dari Tree Kategori.").arg(nilai), 3000);
    }
}
