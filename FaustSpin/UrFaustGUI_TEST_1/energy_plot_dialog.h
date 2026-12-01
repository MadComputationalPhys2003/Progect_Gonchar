#ifndef ENERGY_PLOT_DIALOG_H
#define ENERGY_PLOT_DIALOG_H

#include <QDialog>
#include "UrFaustSimulation_1.h"
#include <QGraphicsScene>
class QGraphicsView;
namespace Ui {
class EnergyPlotDialog;
}

class EnergyPlotDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EnergyPlotDialog(QWidget *parent = nullptr);
    ~EnergyPlotDialog();
    void setResult(const UrFaustSim::SimulationResult &result);
    static void drawPlot(QGraphicsView &view,
                         const UrFaustSim::SimulationResult &result,
                         const QString &energyAxisLabel);
    static QString writePlot(QGraphicsScene &scene, const QString &fileName,
                             const QString &title);
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    Ui::EnergyPlotDialog *ui;
    QGraphicsScene *scene = nullptr;
    void savePlot();
};

#endif // ENERGY_PLOT_DIALOG_H

