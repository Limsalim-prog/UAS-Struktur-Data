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
#include <QStyle>
#include <QTableWidgetItem>
#include <QTransform>
#include <cmath>
#include <utility>

namespace {

constexpr double kSceneWidth = 1500.0;
constexpr double kSceneHeight = 900.0;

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
    connect(ui->btnUrutkan, &QPushButton::clicked, this, &MainWindow::onUrutkanClicked);
    connect(ui->btnCariRute, &QPushButton::clicked, this, &MainWindow::onCariRuteClicked);
    connect(ui->btnTheme, &QPushButton::clicked, this, &MainWindow::onThemeToggled);
    connect(ui->btnZoomIn, &QPushButton::clicked, this, &MainWindow::onZoomInClicked);
    connect(ui->btnZoomOut, &QPushButton::clicked, this, &MainWindow::onZoomOutClicked);
    connect(ui->btnZoomFit, &QPushButton::clicked, this, &MainWindow::onZoomFitClicked);
    connect(ui->tableWisata, &QTableWidget::cellDoubleClicked, this, &MainWindow::onTableRowDoubleClicked);

    // Pengaturan awal sesuai laporan: Rating Descending & rute Malioboro -> Candi Prambanan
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
    peta_.bersihkan();
    koordinatNode_.clear();
    labelDiAtas_.clear();
    nodeSorotan_.clear();

    // 30 data tempat wisata (10 data utama laporan + 20 destinasi tambahan Indonesia)
    daftarWisata_ = {
        {"Pantai Kuta", 4.5, 12.5},
        {"Candi Borobudur", 4.9, 45.0},
        {"Malioboro", 4.7, 5.0},
        {"Taman Safari", 4.6, 30.2},
        {"Kawah Putih", 4.8, 25.4},
        {"ICE BSD", 4.6, 18.0},
        {"Puncak Bogor", 4.7, 52.5},
        {"Dufan", 4.6, 22.0},
        {"Candi Prambanan", 4.9, 58.0},
        {"Museum Benteng Vredeburg", 4.7, 6.2},
        {"Danau Toba", 4.9, 142.0},
        {"Bukit Lawang", 4.7, 88.5},
        {"Istana Maimun", 4.5, 14.0},
        {"Jam Gadang", 4.8, 215.0},
        {"Ngarai Sianok", 4.8, 218.5},
        {"Lembah Harau", 4.7, 245.0},
        {"Jembatan Ampera", 4.6, 310.0},
        {"Monas", 4.6, 19.5},
        {"Kota Tua Jakarta", 4.5, 21.0},
        {"Taman Mini Indonesia", 4.6, 27.5},
        {"Tangkuban Perahu", 4.7, 48.0},
        {"Gedung Sate", 4.6, 34.0},
        {"Keraton Yogyakarta", 4.8, 5.8},
        {"Pantai Parangtritis", 4.5, 31.0},
        {"Gunung Bromo", 4.9, 165.0},
        {"Kawah Ijen", 4.9, 260.0},
        {"Jatim Park 2", 4.8, 132.0},
        {"Tanah Lot", 4.8, 24.5},
        {"Ubud Monkey Forest", 4.7, 36.0},
        {"Pantai Pandawa", 4.7, 29.0}
    };

    // 12 jalur utama laporan (dipertahankan bobotnya agar rute uji laporan tetap akurat)
    peta_.tambahJalan("Malioboro", "Candi Borobudur", 40);
    peta_.tambahJalan("Malioboro", "Taman Safari", 320);
    peta_.tambahJalan("Candi Borobudur", "Taman Safari", 300);
    peta_.tambahJalan("Taman Safari", "Kawah Putih", 60);
    peta_.tambahJalan("Malioboro", "Pantai Kuta", 550);
    peta_.tambahJalan("Malioboro", "Museum Benteng Vredeburg", 2);
    peta_.tambahJalan("Museum Benteng Vredeburg", "Candi Prambanan", 17);
    peta_.tambahJalan("Candi Prambanan", "Candi Borobudur", 55);
    peta_.tambahJalan("ICE BSD", "Dufan", 38);
    peta_.tambahJalan("Dufan", "Puncak Bogor", 68);
    peta_.tambahJalan("Puncak Bogor", "Taman Safari", 15);
    peta_.tambahJalan("ICE BSD", "Puncak Bogor", 75);

    // Jalur tambahan untuk menghubungkan seluruh 30 destinasi dalam satu graf terhubung
    peta_.tambahJalan("Bukit Lawang", "Istana Maimun", 82);
    peta_.tambahJalan("Bukit Lawang", "Danau Toba", 160);
    peta_.tambahJalan("Istana Maimun", "Danau Toba", 145);
    peta_.tambahJalan("Istana Maimun", "Lembah Harau", 430);
    peta_.tambahJalan("Danau Toba", "Ngarai Sianok", 390);
    peta_.tambahJalan("Ngarai Sianok", "Jam Gadang", 5);
    peta_.tambahJalan("Lembah Harau", "Jam Gadang", 42);
    peta_.tambahJalan("Jam Gadang", "Jembatan Ampera", 460);
    peta_.tambahJalan("Jembatan Ampera", "Kota Tua Jakarta", 420);
    peta_.tambahJalan("Jembatan Ampera", "ICE BSD", 435);
    peta_.tambahJalan("Kota Tua Jakarta", "Dufan", 6);
    peta_.tambahJalan("Kota Tua Jakarta", "Monas", 7);
    peta_.tambahJalan("Dufan", "Monas", 9);
    peta_.tambahJalan("Monas", "ICE BSD", 32);
    peta_.tambahJalan("Monas", "Taman Mini Indonesia", 16);
    peta_.tambahJalan("Taman Mini Indonesia", "Puncak Bogor", 48);
    peta_.tambahJalan("Puncak Bogor", "Tangkuban Perahu", 95);
    peta_.tambahJalan("Tangkuban Perahu", "Gedung Sate", 22);
    peta_.tambahJalan("Gedung Sate", "Kawah Putih", 46);
    peta_.tambahJalan("Malioboro", "Keraton Yogyakarta", 3);
    peta_.tambahJalan("Museum Benteng Vredeburg", "Keraton Yogyakarta", 4);
    peta_.tambahJalan("Keraton Yogyakarta", "Pantai Parangtritis", 27);
    peta_.tambahJalan("Malioboro", "Jatim Park 2", 310);
    peta_.tambahJalan("Jatim Park 2", "Gunung Bromo", 48);
    peta_.tambahJalan("Gunung Bromo", "Kawah Ijen", 145);
    peta_.tambahJalan("Kawah Ijen", "Tanah Lot", 125);
    peta_.tambahJalan("Kawah Ijen", "Pantai Kuta", 140);
    peta_.tambahJalan("Tanah Lot", "Ubud Monkey Forest", 28);
    peta_.tambahJalan("Tanah Lot", "Pantai Kuta", 22);
    peta_.tambahJalan("Pantai Kuta", "Pantai Pandawa", 18);
    peta_.tambahJalan("Pantai Pandawa", "Ubud Monkey Forest", 36);

    // Tata letak 30 node pada kanvas 1500x900 (terstruktur per wilayah agar rapi & bebas tabrakan label)
    // Wilayah Sumatera
    koordinatNode_[hurufKecil("Bukit Lawang")] = QPointF(110, 115);
    koordinatNode_[hurufKecil("Istana Maimun")] = QPointF(265, 85);
    koordinatNode_[hurufKecil("Lembah Harau")] = QPointF(425, 110);
    koordinatNode_[hurufKecil("Danau Toba")] = QPointF(140, 245);
    koordinatNode_[hurufKecil("Ngarai Sianok")] = QPointF(295, 255);
    koordinatNode_[hurufKecil("Jam Gadang")] = QPointF(435, 215);
    koordinatNode_[hurufKecil("Jembatan Ampera")] = QPointF(450, 345);

    // Wilayah Jabodetabek & Jawa Barat
    koordinatNode_[hurufKecil("Kota Tua Jakarta")] = QPointF(620, 120);
    koordinatNode_[hurufKecil("Dufan")] = QPointF(785, 90);
    koordinatNode_[hurufKecil("Monas")] = QPointF(710, 210);
    koordinatNode_[hurufKecil("Taman Mini Indonesia")] = QPointF(880, 195);
    koordinatNode_[hurufKecil("ICE BSD")] = QPointF(615, 325);
    koordinatNode_[hurufKecil("Puncak Bogor")] = QPointF(840, 315);
    koordinatNode_[hurufKecil("Tangkuban Perahu")] = QPointF(1030, 225);
    koordinatNode_[hurufKecil("Gedung Sate")] = QPointF(1085, 340);
    koordinatNode_[hurufKecil("Taman Safari")] = QPointF(760, 445);
    koordinatNode_[hurufKecil("Kawah Putih")] = QPointF(945, 455);

    // Wilayah DIY & Jawa Tengah
    koordinatNode_[hurufKecil("Museum Benteng Vredeburg")] = QPointF(155, 485);
    koordinatNode_[hurufKecil("Candi Prambanan")] = QPointF(330, 435);
    koordinatNode_[hurufKecil("Candi Borobudur")] = QPointF(495, 455);
    koordinatNode_[hurufKecil("Keraton Yogyakarta")] = QPointF(130, 645);
    koordinatNode_[hurufKecil("Malioboro")] = QPointF(310, 645);
    koordinatNode_[hurufKecil("Pantai Parangtritis")] = QPointF(215, 795);

    // Wilayah Jawa Timur & Bali
    koordinatNode_[hurufKecil("Jatim Park 2")] = QPointF(775, 625);
    koordinatNode_[hurufKecil("Gunung Bromo")] = QPointF(965, 595);
    koordinatNode_[hurufKecil("Kawah Ijen")] = QPointF(1135, 635);
    koordinatNode_[hurufKecil("Tanah Lot")] = QPointF(1285, 585);
    koordinatNode_[hurufKecil("Ubud Monkey Forest")] = QPointF(1380, 705);
    koordinatNode_[hurufKecil("Pantai Kuta")] = QPointF(1120, 795);
    koordinatNode_[hurufKecil("Pantai Pandawa")] = QPointF(1295, 825);

    labelDiAtas_[hurufKecil("Bukit Lawang")] = true;
    labelDiAtas_[hurufKecil("Istana Maimun")] = true;
    labelDiAtas_[hurufKecil("Lembah Harau")] = true;
    labelDiAtas_[hurufKecil("Jam Gadang")] = true;
    labelDiAtas_[hurufKecil("Kota Tua Jakarta")] = true;
    labelDiAtas_[hurufKecil("Dufan")] = true;
    labelDiAtas_[hurufKecil("Taman Mini Indonesia")] = true;
    labelDiAtas_[hurufKecil("Puncak Bogor")] = true;
    labelDiAtas_[hurufKecil("Tangkuban Perahu")] = true;
    labelDiAtas_[hurufKecil("Gedung Sate")] = true;
    labelDiAtas_[hurufKecil("Museum Benteng Vredeburg")] = true;
    labelDiAtas_[hurufKecil("Candi Prambanan")] = true;
    labelDiAtas_[hurufKecil("Candi Borobudur")] = true;
    labelDiAtas_[hurufKecil("Jatim Park 2")] = true;
    labelDiAtas_[hurufKecil("Gunung Bromo")] = true;
    labelDiAtas_[hurufKecil("Kawah Ijen")] = true;
    labelDiAtas_[hurufKecil("Tanah Lot")] = true;

    daftarWisataTampil_ = daftarWisata_;
}

void MainWindow::aturTampilan() {
    ui->splitterUtama->setSizes({480, 750});
    ui->splitterUtama->setStretchFactor(0, 4);
    ui->splitterUtama->setStretchFactor(1, 6);

    ui->comboKriteria->addItem("Rating", "rating");
    ui->comboKriteria->addItem("Jarak", "jarak");
    ui->comboKriteria->addItem("Abjad", "abjad");

    ui->comboArah->addItem("Ascending (A-Z / Terkecil)", true);
    ui->comboArah->addItem("Descending (Z-A / Terbesar)", false);

    ui->tableWisata->setColumnCount(3);
    ui->tableWisata->setHorizontalHeaderLabels({"Nama Wisata", "Rating", "Jarak (km)"});
    QHeaderView* header = ui->tableWisata->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setMinimumSectionSize(80);
    ui->tableWisata->verticalHeader()->setDefaultSectionSize(34);

    ui->graphicsViewPeta->setScene(scenePeta_);
    scenePeta_->setSceneRect(0, 0, kSceneWidth, kSceneHeight);
    ui->graphicsViewPeta->setFrameShape(QFrame::NoFrame);
    ui->graphicsViewPeta->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    ui->graphicsViewPeta->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    ui->graphicsViewPeta->setResizeAnchor(QGraphicsView::AnchorViewCenter);

    // Pastikan tombol kontrol zoom memiliki ruang cukup agar simbol +, -, dan Fit tampil jelas
    ui->btnZoomIn->setFixedSize(32, 28);
    ui->btnZoomOut->setFixedSize(32, 28);
    ui->btnZoomFit->setFixedSize(48, 28);
    ui->btnTheme->setMinimumWidth(116);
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
            QLabel#labelAppSubjudul {
                font-size: 9pt;
                color: #94A3B8;
            }
            QLabel#labelJudulKiri, QLabel#labelJudulKanan {
                font-size: 12pt;
                font-weight: 700;
                color: #F8FAFC;
            }
            QLabel#labelJudulGraph {
                font-size: 10.5pt;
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
                width: 24px;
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
                padding: 6px 14px;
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
            QPushButton#btnCariRute, QPushButton#btnCari {
                background-color: #0284C7;
                border: 1px solid #0EA5E9;
                color: #FFFFFF;
            }
            QPushButton#btnCariRute:hover, QPushButton#btnCari:hover {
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
            QTableWidget {
                background-color: #1E293B;
                alternate-background-color: #162032;
                color: #F1F5F9;
                border: 1px solid #334155;
                border-radius: 6px;
                selection-background-color: #0369A1;
                selection-color: #FFFFFF;
                gridline-color: #334155;
                outline: 0;
            }
            QTableWidget::item {
                color: #F1F5F9;
                padding: 6px 8px;
                border-bottom: 1px solid #263449;
            }
            QTableWidget::item:selected {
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
            QLabel#labelAppSubjudul {
                font-size: 9pt;
                color: #64748B;
            }
            QLabel#labelJudulKiri, QLabel#labelJudulKanan {
                font-size: 12pt;
                font-weight: 700;
                color: #0F172A;
            }
            QLabel#labelJudulGraph {
                font-size: 10.5pt;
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
                width: 24px;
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
                padding: 6px 14px;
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
            QPushButton#btnCariRute, QPushButton#btnCari {
                background-color: #0284C7;
                border: 1px solid #0284C7;
                color: #FFFFFF;
            }
            QPushButton#btnCariRute:hover, QPushButton#btnCari:hover {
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
            QTableWidget {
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
            QTableWidget::item {
                color: #0F172A;
                padding: 6px 8px;
                border-bottom: 1px solid #E2E8F0;
            }
            QTableWidget::item:selected {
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
        )");
    }

    perbaruiTabel(daftarWisataTampil_);
    perbaruiLabelHasilRute();
    renderGraph();
}

void MainWindow::refreshSemuaWidget() {
    const QString keyword = ui->lineCari->text();
    nodeSorotan_.clear();

    if (teksKosongAtauSpasi(keyword)) {
        daftarWisataTampil_ = daftarWisata_;
    } else {
        daftarWisataTampil_ = cariWisata(daftarWisata_, keyword.toStdString());
        for (const TempatWisata& w : daftarWisataTampil_) {
            nodeSorotan_.insert(hurufKecil(w.nama));
        }
    }

    terapkanUrutanSaatIni();
    perbaruiTabel(daftarWisataTampil_);
    perbaruiComboLokasi();
    renderGraph();
}

void MainWindow::terapkanUrutanSaatIni() {
    const QString kriteria = ui->comboKriteria->currentData().toString();
    const bool ascending = ui->comboArah->currentData().toBool();

    if (kriteria == "rating") {
        sortingRating(daftarWisataTampil_, ascending);
    } else if (kriteria == "jarak") {
        sortingJarak(daftarWisataTampil_, ascending);
    } else {
        sortingAbjad(daftarWisataTampil_, ascending);
    }
}

void MainWindow::perbaruiTabel(const std::vector<TempatWisata>& data) {
    ui->tableWisata->setRowCount(static_cast<int>(data.size()));

    const QColor warnaTeks = isDarkMode_ ? QColor("#F1F5F9") : QColor("#0F172A");
    const QColor warnaAksenRating = isDarkMode_ ? QColor("#FBBF24") : QColor("#B45309");

    for (int baris = 0; baris < static_cast<int>(data.size()); ++baris) {
        const TempatWisata& item = data[static_cast<size_t>(baris)];

        auto* itemNama = new QTableWidgetItem(QString::fromStdString(item.nama));
        auto* itemRating = new QTableWidgetItem(QString::number(item.rating, 'f', 1));
        auto* itemJarak = new QTableWidgetItem(QString("%1 km").arg(item.jarak, 0, 'f', 1));

        itemNama->setForeground(QBrush(warnaTeks));
        itemRating->setForeground(QBrush(warnaAksenRating));
        itemJarak->setForeground(QBrush(warnaTeks));

        QFont fontNama = itemNama->font();
        fontNama.setWeight(QFont::Medium);
        itemNama->setFont(fontNama);

        QFont fontRating = itemRating->font();
        fontRating.setWeight(QFont::Bold);
        itemRating->setFont(fontRating);

        itemRating->setTextAlignment(Qt::AlignCenter);
        itemJarak->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        ui->tableWisata->setItem(baris, 0, itemNama);
        ui->tableWisata->setItem(baris, 1, itemRating);
        ui->tableWisata->setItem(baris, 2, itemJarak);
    }

    if (data.size() == daftarWisata_.size()) {
        ui->labelJumlahWisata->setText(QString("%1 Destinasi").arg(data.size()));
    } else {
        ui->labelJumlahWisata->setText(QString("%1 / %2 Cocok").arg(data.size()).arg(daftarWisata_.size()));
    }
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
    return QPointF(kSceneWidth / 2.0 + 520.0 * std::cos(sudut),
                   kSceneHeight / 2.0 + 320.0 * std::sin(sudut));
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

    // Palet warna adaptif Dark / Light Mode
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

    const QFont fontJarak("Segoe UI", 8, QFont::Medium);
    const QFont fontJarakAktif("Segoe UI", 8, QFont::Bold);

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

        // Jika rute aktif dan node ujungnya juga cocok pencarian, prioritaskan highlight pencarian pada sisi cari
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

        const QPointF tengah((p1.x() + p2.x()) / 2.0, (p1.y() + p2.y()) / 2.0);
        const QString labelJarak = QString("%1 km").arg(jalan.jarak);
        const QFont& fontDipakai = aktif ? fontJarakAktif : fontJarak;
        const QFontMetricsF fm(fontDipakai);
        const QRectF teksRect = fm.boundingRect(labelJarak);

        const qreal padX = 5.0;
        const qreal padY = 2.0;
        const qreal boxW = teksRect.width() + padX * 2.0;
        const qreal boxH = teksRect.height() + padY * 2.0;

        const QColor& bgPill = disorotCari ? warnaPillBgCari : (disorotRute ? warnaPillBgRute : warnaPillBgNormal);
        const QColor& bdPill = disorotCari ? warnaPillBorderCari : (disorotRute ? warnaPillBorderRute : warnaPillBorderNormal);
        const QColor& txPill = disorotCari ? warnaPillTeksCari : (disorotRute ? warnaPillTeksRute : warnaPillTeksNormal);

        const qreal zPill = disorotCari ? 3.2 : (disorotRute ? 3.0 : 1.0);
        auto* pill = scenePeta_->addRect(
            tengah.x() - boxW / 2.0,
            tengah.y() - boxH / 2.0,
            boxW,
            boxH,
            QPen(bdPill, 1.0),
            QBrush(bgPill)
        );
        pill->setZValue(zPill);

        auto* teksItem = scenePeta_->addSimpleText(labelJarak, fontDipakai);
        teksItem->setBrush(QBrush(txPill));
        teksItem->setPos(tengah.x() - teksRect.width() / 2.0, tengah.y() - teksRect.height() / 2.0 - 1.0);
        teksItem->setZValue(zPill + 0.3);
    };

    // Urutan render sisi: Normal -> Rute -> Sorotan Pencarian
    for (const StatusSisi targetStatus : {StatusSisi::Normal, StatusSisi::Rute, StatusSisi::Cari}) {
        for (const JalanWisata& jalan : semuaJalan) {
            if (tentukanStatusSisi(jalan) == targetStatus) {
                gambarSatuJalan(jalan, targetStatus);
            }
        }
    }

    // Render seluruh simpul lokasi wisata
    const QFont fontNode("Segoe UI", 8, QFont::Medium);
    const QFont fontNodeAktif("Segoe UI", 8, QFont::Bold);

    for (const std::string& nama : semuaLokasi) {
        const std::string key = hurufKecil(nama);
        const QPointF pusat = posisiNodeAktif_[key];

        const bool adalahAsal = (key == keyAsalRute);
        const bool adalahTujuan = (key == keyTujuanRute);
        const bool dalamRute = (nodeRute.count(key) > 0);
        const bool cocokCari = (nodeSorotan_.count(key) > 0);
        const bool aktif = dalamRute || cocokCari;

        const qreal radius = (cocokCari || dalamRute) ? 15.5 : 12.5;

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
            warnaIsi = isDarkMode_ ? QColor("#F59E0B") : QColor("#F59E0B");
            warnaTepi = QColor("#FFFFFF");
            warnaTitik = QColor("#FFFFFF");
        } else if (adalahTujuan) {
            warnaIsi = isDarkMode_ ? QColor("#10B981") : QColor("#10B981");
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
        const QFontMetricsF fmNode(fNode);
        const QRectF labelRect = fmNode.boundingRect(namaQt);

        const bool diAtas = (labelDiAtas_.find(key) != labelDiAtas_.end() && labelDiAtas_.at(key));
        const qreal labelY = diAtas
            ? (pusat.y() - radius - labelRect.height() - 6.0)
            : (pusat.y() + radius + 5.0);
        const qreal labelX = pusat.x() - labelRect.width() / 2.0;

        QColor bgLabel = isDarkMode_ ? QColor(15, 23, 42, 225) : QColor(255, 255, 255, 230);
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
            labelX - 5.0,
            labelY - 1.5,
            labelRect.width() + 10.0,
            labelRect.height() + 3.0,
            cocokCari ? QPen(borderLabel, 1.2) : QPen(Qt::NoPen),
            QBrush(bgLabel)
        );
        latarLabel->setZValue(cocokCari ? 5.6 : 5.2);

        auto* teksNode = scenePeta_->addSimpleText(namaQt, fNode);
        teksNode->setBrush(QBrush(teksLabel));
        teksNode->setPos(labelX, labelY);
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
    ui->graphicsViewPeta->fitInView(scenePeta_->sceneRect().adjusted(-18, -18, 18, 18), Qt::KeepAspectRatio);
}

void MainWindow::fokusKeNode(const std::string& namaLokasi) {
    const std::string key = hurufKecil(namaLokasi);
    auto it = posisiNodeAktif_.find(key);
    if (it == posisiNodeAktif_.end()) {
        return;
    }

    zoomManual_ = true;
    const QTransform current = ui->graphicsViewPeta->transform();
    if (current.m11() < 0.9) {
        ui->graphicsViewPeta->setTransform(QTransform::fromScale(0.95, 0.95));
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

void MainWindow::onCariTextChanged(const QString& teks) {
    nodeSorotan_.clear();

    if (teksKosongAtauSpasi(teks)) {
        daftarWisataTampil_ = daftarWisata_;
        terapkanUrutanSaatIni();
        perbaruiTabel(daftarWisataTampil_);
        renderGraph();
        if (!zoomManual_) {
            sesuaikanTampilanGraph();
        }
        statusBar()->showMessage(QString("Menampilkan semua %1 tempat wisata.").arg(daftarWisata_.size()), 2500);
        return;
    }

    daftarWisataTampil_ = cariWisata(daftarWisata_, teks.toStdString());
    terapkanUrutanSaatIni();
    for (const TempatWisata& w : daftarWisataTampil_) {
        nodeSorotan_.insert(hurufKecil(w.nama));
    }

    perbaruiTabel(daftarWisataTampil_);
    renderGraph();

    if (daftarWisataTampil_.empty()) {
        statusBar()->showMessage("Tidak ada tempat wisata yang cocok. Tekan Reset untuk mengembalikan semua data.", 3500);
    } else {
        statusBar()->showMessage(QString("Ditemukan %1 tempat wisata yang cocok (tersorot di peta).").arg(daftarWisataTampil_.size()), 3000);
    }
}

void MainWindow::onCariClicked() {
    const QString keyword = ui->lineCari->text();
    if (teksKosongAtauSpasi(keyword)) {
        onResetClicked();
        return;
    }

    onCariTextChanged(keyword);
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

    nodeSorotan_.clear();
    zoomManual_ = false;
    refreshSemuaWidget();
    sesuaikanTampilanGraph();
    statusBar()->showMessage("Daftar wisata dan tampilan peta telah di-reset.", 2500);
}

void MainWindow::onUrutkanClicked() {
    terapkanUrutanSaatIni();
    perbaruiTabel(daftarWisataTampil_);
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
    if (teksKosongAtauSpasi(ui->lineCari->text()) && !nodeSorotan_.empty()) {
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
