#include "faust_spin_curves_dialog.h"
#include "ui_faust_spin_curves_dialog.h"

FaustSpinCurvesDialog::FaustSpinCurvesDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FaustSpinCurvesDialog)
{
    ui->setupUi(this);
}

FaustSpinCurvesDialog::~FaustSpinCurvesDialog()
{
    delete ui;
}#include "faust_spin_curves_dialog.h"
#include "ui_faust_spin_curves_dialog.h"
#include "FaustSpinSimulation.h"
#include "energy_plot_dialog.h"

#include <QBrush>
#include <QEvent>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPainter>
#include <QTimer>

    FaustSpinCurvesDialog::FaustSpinCurvesDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FaustSpinCurvesDialog)
{
    ui->setupUi(this);

    auto *view = ui->energyGraphicsView;
    view->setScene(new QGraphicsScene(view));
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setRenderHint(QPainter::Antialiasing);
    view->setBackgroundBrush(QBrush(Qt::white));
    view->installEventFilter(this);
}

FaustSpinCurvesDialog::~FaustSpinCurvesDialog()
{
    delete ui;
}

void FaustSpinCurvesDialog::setEnergyResult(const FaustSpinSim::SimulationResult &result)
{
    UrFaustSim::SimulationResult plotData;
    plotData.frames.reserve(result.frames.size());
    for (const auto &frame : result.frames) {
        plotData.frames.push_back({frame.sweep, frame.energy, {}});
    }

    EnergyPlotDialog::drawPlot(*ui->energyGraphicsView, plotData, tr("Energy (meV)"));
}

bool FaustSpinCurvesDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->energyGraphicsView &&
        (event->type() == QEvent::Show || event->type() == QEvent::Resize)) {
        QTimer::singleShot(0, this, &FaustSpinCurvesDialog::fitEnergyPlot);
    }
    return QDialog::eventFilter(watched, event);
}

void FaustSpinCurvesDialog::fitEnergyPlot()
{
    auto *view = ui->energyGraphicsView;
    if (view->isVisible() && !view->scene()->items().isEmpty()) {
        view->fitInView(view->sceneRect(), Qt::KeepAspectRatio);
    }
}