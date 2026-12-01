#ifndef FAUST_SPIN_CURVES_DIALOG_H
#define FAUST_SPIN_CURVES_DIALOG_H

#include <QDialog>
#include <memory>

class QComboBox;
class QPushButton;

namespace FaustSpinSim {
struct SimulationResult;
}

namespace Ui {
class FaustSpinCurvesDialog;
}

class FaustSpinCurvesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FaustSpinCurvesDialog(QWidget *parent = nullptr);
    ~FaustSpinCurvesDialog();
    void setEnergyResult(const FaustSpinSim::SimulationResult &result);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void generateCurves();
    void refreshSavePlots();
    void saveSelectedPlot();

    Ui::FaustSpinCurvesDialog *ui;
    QPushButton *generateButton_ = nullptr;
    QWidget *savePlotTab_ = nullptr;
    QComboBox *savePlotCombo_ = nullptr;
    QPushButton *savePlotButton_ = nullptr;
    int lastPlotTab_ = -1;
    std::unique_ptr<FaustSpinSim::SimulationResult> curveInput_;
};

#endif // FAUST_SPIN_CURVES_DIALOG_H
