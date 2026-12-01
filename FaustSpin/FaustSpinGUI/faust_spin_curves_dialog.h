#ifndef FAUST_SPIN_CURVES_DIALOG_H
#define FAUST_SPIN_CURVES_DIALOG_H

#include <QDialog>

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
    void fitEnergyPlot();
    Ui::FaustSpinCurvesDialog *ui;
};

#endif // FAUST_SPIN_CURVES_DIALOG_H