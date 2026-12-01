#include "faust_spin_curves_dialog.h"
#include "ui_faust_spin_curves_dialog.h"
#include "FaustSpinSimulation.h"
#include "energy_plot_dialog.h"
#include <QCheckBox>
#include <QLayout>
#include <QKeySequence>
#include <QShortcut>
#include <initializer_list>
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
    setWindowFlag(Qt::WindowSystemMenuHint, true);
    setWindowFlag(Qt::WindowMinMaxButtonsHint, true);

    auto *fullScreenShortcut = new QShortcut(QKeySequence(Qt::Key_F11), this);
    fullScreenShortcut->setAutoRepeat(false);

    connect(fullScreenShortcut, &QShortcut::activated, this,
            [this, wasMaximized = false]() mutable {
                if (isFullScreen()) {
                    if (wasMaximized) {
                        showMaximized();
                    } else {
                        showNormal();
                    }
                } else {
                    wasMaximized = isMaximized();
                    showFullScreen();
                }
            });
    const auto connectSettings = [](QCheckBox *checkBox,
                                    std::initializer_list<QLayout *> layouts) {
        for (auto *layout : layouts) {
            auto *panel = layout->parentWidget();
            panel->setVisible(checkBox->isChecked());

            QObject::connect(checkBox, &QCheckBox::toggled,
                             panel, &QWidget::setVisible);
        }
    };

    // Spin vs B Direction
    connectSettings(ui->checkBox, {
                                      ui->gridLayout, ui->gridLayout_2, ui->gridLayout_3, ui->gridLayout_5
                                  });

    // Spin vs |B|
    connectSettings(ui->checkBox_2, {
                                        ui->gridLayout_4, ui->gridLayout_6, ui->gridLayout_7, ui->gridLayout_8
                                    });

    // Moment Component vs B Direction
    connectSettings(ui->checkBox_3, {
                                        ui->gridLayout_12, ui->gridLayout_13, ui->gridLayout_14, ui->gridLayout_15
                                    });

    // Moment Component vs |B|
    connectSettings(ui->checkBox_4, {
                                        ui->gridLayout_9, ui->gridLayout_10, ui->gridLayout_11
                                    });

    connectSettings(ui->checkBox_5, {
                                        ui->gridLayout_16, ui->gridLayout_17, ui->gridLayout_37
                                    });

    connectSettings(ui->checkBox_6, {
                                        ui->gridLayout_35, ui->gridLayout_36, ui->gridLayout_38
                                    });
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

void FaustSpinCurvesDialog::setEnergyResult(
    const FaustSpinSim::SimulationResult &result)
{
    UrFaustSim::SimulationResult plotData;
    plotData.frames.reserve(result.frames.size());
    for (const auto &frame : result.frames) {
        plotData.frames.push_back({frame.sweep, frame.energy, {}});
    }

    EnergyPlotDialog::drawPlot(
        *ui->energyGraphicsView, plotData, tr("Energy (meV)"));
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