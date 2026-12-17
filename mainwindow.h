#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "wisata_model.h"

#include <QGraphicsScene>
#include <QMainWindow>
#include <QPointF>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    void onCariTextChanged(const QString& teks);
    void onCariClicked();
    void onResetClicked();
    void onUrutkanClicked();
    void onCariRuteClicked();
    void onThemeToggled();
    void onZoomInClicked();
    void onZoomOutClicked();
    void onZoomFitClicked();
    void onTableRowDoubleClicked(int row, int column);

private:
    enum class ArahLabel {
        Atas,
        Bawah,
        Kiri,
        Kanan
    };

    void muatDataAwal();
    void aturTampilan();
    void terapkanTema();
    void refreshSemuaWidget();
    void terapkanUrutanSaatIni();
    void perbaruiTabel(const std::vector<TempatWisata>& data);
    void perbaruiComboLokasi();
    void perbaruiLabelHasilRute();
    void renderGraph();
    void sesuaikanTampilanGraph();
    void fokusKeNode(const std::string& namaLokasi);
    QPointF posisiNodeUntuk(const std::string& namaLokasi, size_t indeksFallback, size_t totalLokasi) const;

    Ui::MainWindow* ui = nullptr;
    QGraphicsScene* scenePeta_ = nullptr;

    std::vector<TempatWisata> daftarWisata_;
    std::vector<TempatWisata> daftarWisataTampil_;
    PetaWisata peta_;
    HasilRute ruteTerakhir_;
    bool ruteSudahDicari_ = false;
    bool zoomManual_ = false;
    bool isDarkMode_ = false;

    std::set<std::string> nodeSorotan_;
    std::unordered_map<std::string, QPointF> koordinatNode_;
    std::unordered_map<std::string, QPointF> posisiNodeAktif_;
    std::unordered_map<std::string, ArahLabel> arahLabel_;
};

#endif // MAINWINDOW_H
