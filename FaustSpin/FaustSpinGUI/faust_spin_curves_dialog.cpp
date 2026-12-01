#include "faust_spin_curves_dialog.h"
#include "ui_faust_spin_curves_dialog.h"
#include "FaustSpinSimulation.h"
#include "Additional calculus/CurvesPart1.h"
#include "energy_plot_dialog.h"

#include <QBrush>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHeaderView>
#include <QKeySequence>
#include <QLayout>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStringList>
#include <QTableWidget>
#include <QTabWidget>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {

using Curve = std::vector<std::pair<double, double>>;
constexpr double radiansPerDegree = std::numbers::pi_v<double> / 180.0;

struct CurveRequest {
    QGraphicsView *view;
    QWidget *tab;
    QString xLabel;
    QString yLabel;
    std::function<Curve(const FaustSpinSim::SimulationResult &)> calculate;
};

struct CurveOutcome {
    Curve points;
    QString error;
};

QGraphicsScene *plotSceneForTab(const QTabWidget &tabs, int index)
{
    auto *tab = tabs.widget(index);
    auto *view = tab ? tab->findChild<QGraphicsView *>() : nullptr;
    auto *scene = view ? view->scene() : nullptr;
    return scene && !scene->items().isEmpty() ? scene : nullptr;
}

Curve anglesInDegrees(Curve points)
{
    for (auto &point : points) {
        point.first /= radiansPerDegree;
    }
    return points;
}

void setupFieldDirection(QTableWidget &table)
{
    table.removeColumn(0);
    table.verticalHeader()->hide();
    table.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    for (int column = 0; column < 3; ++column) {
        auto *editor = new QDoubleSpinBox(&table);
        editor->setRange(-1.0, 1.0);
        editor->setDecimals(8);
        editor->setButtonSymbols(QAbstractSpinBox::NoButtons);
        editor->setValue(column == 2 ? 1.0 : 0.0);
        table.setCellWidget(0, column, editor);
    }
    table.resizeRowsToContents();
}

FaustSpinSim::Vector3 fieldDirection(QTableWidget &table)
{
    const auto value = [&table](int column) {
        auto *editor = static_cast<QDoubleSpinBox *>(table.cellWidget(0, column));
        editor->interpretText();
        return editor->value();
    };
    const FaustSpinSim::Vector3 direction{value(0), value(1), value(2)};
    if (Vector3D_Decart::norm(direction) == 0.0) {
        throw std::invalid_argument("Field direction must be nonzero.");
    }
    return direction;
}

void fitPlot(QGraphicsView &view)
{
    if (view.isVisible() && !view.scene()->items().isEmpty()) {
        view.fitInView(view.sceneRect(), Qt::KeepAspectRatio);
    }
}

void drawCurve(const CurveRequest &request, const Curve &points)
{
    auto *scene = request.view->scene();
    scene->clear();

    auto [xMin, yMin] = points.front();
    auto [xMax, yMax] = points.front();
    for (const auto &[x, y] : points) {
        xMin = std::min(xMin, x);
        xMax = std::max(xMax, x);
        yMin = std::min(yMin, y);
        yMax = std::max(yMax, y);
    }
    if (xMax == xMin) {
        xMin -= 0.5;
        xMax += 0.5;
    }
    const double yPadding = yMax > yMin ? 0.1 * (yMax - yMin)
                                        : 0.1 * std::max(1.0, std::abs(yMin));
    yMin -= yPadding;
    yMax += yPadding;

    const QRectF plot(110.0, 45.0, 640.0, 350.0);
    const QPen gridPen(QColor(220, 220, 220));
    const QPen axisPen(Qt::black);
    for (int i = 0; i <= 5; ++i) {
        const double fraction = i / 5.0;
        const double x = plot.left() + fraction * plot.width();
        const double y = plot.bottom() - fraction * plot.height();
        scene->addLine(x, plot.top(), x, plot.bottom(), gridPen);
        scene->addLine(plot.left(), y, plot.right(), y, gridPen);

        auto *xTick = scene->addSimpleText(QString::number(std::lerp(xMin, xMax, fraction), 'g', 6));
        xTick->setPos(x - xTick->boundingRect().width() / 2.0, plot.bottom() + 8.0);
        auto *yTick = scene->addSimpleText(QString::number(std::lerp(yMin, yMax, fraction), 'g', 6));
        yTick->setPos(plot.left() - yTick->boundingRect().width() - 8.0,
                      y - yTick->boundingRect().height() / 2.0);
    }
    scene->addLine(plot.left(), plot.top(), plot.left(), plot.bottom(), axisPen);
    scene->addLine(plot.left(), plot.bottom(), plot.right(), plot.bottom(), axisPen);
    scene->addSimpleText(request.yLabel)->setPos(plot.left(), 12.0);
    auto *xLabel = scene->addSimpleText(request.xLabel);
    xLabel->setPos(plot.center().x() - xLabel->boundingRect().width() / 2.0,
                   plot.bottom() + 38.0);

    const auto mapPoint = [&](const auto &point) {
        return QPointF(plot.left() + (point.first - xMin) / (xMax - xMin) * plot.width(),
                       plot.bottom() - (point.second - yMin) / (yMax - yMin) * plot.height());
    };
    QPainterPath path(mapPoint(points.front()));
    for (std::size_t i = 1; i < points.size(); ++i) {
        path.lineTo(mapPoint(points[i]));
    }
    QPen curvePen(QColor(40, 110, 210));
    curvePen.setWidthF(2.0);
    scene->addPath(path, curvePen);
    scene->setSceneRect(scene->itemsBoundingRect().adjusted(-20.0, -20.0, 20.0, 20.0));
    fitPlot(*request.view);
}

} // namespace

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
    for (auto *view : {ui->energyGraphicsView, ui->energyGraphicsView_3, ui->energyGraphicsView_4,
                       ui->energyGraphicsView_5, ui->energyGraphicsView_6, ui->energyGraphicsView_7,
                       ui->energyGraphicsView_8}) {
        view->setScene(new QGraphicsScene(view));
        view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setRenderHint(QPainter::Antialiasing);
        view->setBackgroundBrush(QBrush(Qt::white));
        view->installEventFilter(this);
    }

    for (auto *points : {ui->spinBoxPointsCount, ui->spinBoxPointsCount_2,
                         ui->spinBoxPointsCount_3, ui->spinBoxPointsCount_4,
                         ui->spinBoxPointsCount_9, ui->spinBoxPointsCount_10}) {
        points->setMinimum(2);
        points->setValue(101);
    }
    for (auto *field : {ui->doubleSpinBoxB_min, ui->doubleSpinBoxB_Max,
                        ui->doubleSpinBoxB_Min_1, ui->doubleSpinBoxB_max_1,
                        ui->doubleSpinBoxB_min_2, ui->doubleSpinBoxB_Max_2}) {
        field->setMinimum(0.0);
    }
    ui->doubleSpinBoxB_Max->setValue(1.0);
    ui->doubleSpinBoxB_max_1->setValue(1.0);
    ui->doubleSpinBoxB_Max_2->setValue(1.0);
    ui->doubleSpinBoxB_min_5->setValue(-1.0);
    ui->doubleSpinBoxB_Max_5->setValue(1.0);
    for (auto *angle : {ui->doubleSpinBoxAngleMin_1, ui->doubleSpinBoxAngleMax_1,
                        ui->doubleSpinBoxConstantangle_1, ui->doubleSpinBoxAngleMin_2,
                        ui->doubleSpinBoxAngleMax_2, ui->doubleSpinBoxConstantangle_2}) {
        angle->setMaximum(360.0);
    }
    ui->doubleSpinBoxAngleMax_1->setValue(90.0);
    ui->doubleSpinBoxAngleMax_2->setValue(90.0);
    ui->label_12->setText(tr("B min (T)"));
    ui->label_13->setText(tr("B max (T)"));
    ui->label_18->setText(tr("B min (T)"));
    ui->label_16->setText(tr("B max (T)"));
    ui->label_28->setText(tr("B min (T)"));
    ui->label_26->setText(tr("B max (T)"));
    ui->label_59->setText(tr("B min (T)"));
    ui->label_60->setText(tr("B max (T)"));
    ui->label_27->hide();
    ui->comboBoxAxis_5->hide();
    setupFieldDirection(*ui->magneticFieldTableWidget);
    setupFieldDirection(*ui->magneticFieldTableWidget_2);
    setupFieldDirection(*ui->magneticFieldTableWidget_3);
    setupFieldDirection(*ui->magneticFieldTableWidget_7);

    generateButton_ = new QPushButton(tr("Generate plots"), this);
    generateButton_->setAutoDefault(false);
    generateButton_->setEnabled(false);
    generateButton_->setToolTip(tr("Run Calculate in Parameters before generating plots."));
    ui->verticalLayout->insertWidget(0, generateButton_, 0, Qt::AlignRight);

    savePlotTab_ = new QWidget(ui->tabWidget);
    auto *saveLayout = new QVBoxLayout(savePlotTab_);
    auto *saveForm = new QFormLayout;
    saveForm->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    savePlotCombo_ = new QComboBox(savePlotTab_);
    savePlotCombo_->setObjectName(QStringLiteral("savePlotComboBox"));
    savePlotCombo_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    savePlotCombo_->setPlaceholderText(tr("Build a plot first"));
    saveForm->addRow(tr("&Plot"), savePlotCombo_);
    saveLayout->addLayout(saveForm);
    savePlotButton_ = new QPushButton(tr("Save…"), savePlotTab_);
    savePlotButton_->setObjectName(QStringLiteral("savePlotButton"));
    savePlotButton_->setAutoDefault(false);
    savePlotButton_->setEnabled(false);
    saveLayout->addWidget(savePlotButton_, 0, Qt::AlignLeft);
    saveLayout->addStretch();
    ui->tabWidget->addTab(savePlotTab_, tr("Save Plot"));
    connect(savePlotButton_, &QPushButton::clicked,
            this, &FaustSpinCurvesDialog::saveSelectedPlot);
    connect(savePlotCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index >= 0) {
            lastPlotTab_ = savePlotCombo_->itemData(index).toInt();
        }
    });

    ui->tabWidget->setCurrentWidget(ui->setcurvespage);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, [this](int index) {
        generateButton_->setVisible(ui->tabWidget->currentWidget() == ui->setcurvespage);
        if (ui->tabWidget->currentWidget() == savePlotTab_) {
            refreshSavePlots();
        } else if (plotSceneForTab(*ui->tabWidget, index)) {
            lastPlotTab_ = index;
        }
    });
    connect(generateButton_, &QPushButton::clicked, this, &FaustSpinCurvesDialog::generateCurves);
}

FaustSpinCurvesDialog::~FaustSpinCurvesDialog()
{
    delete ui;
}

void FaustSpinCurvesDialog::setEnergyResult(
    const FaustSpinSim::SimulationResult &result)
{
    curveInput_ = std::make_unique<FaustSpinSim::SimulationResult>();
    curveInput_->config = result.config;
    if (!result.frames.empty()) {
        // The hysteresis sweep starts from the final configuration of the base run.
        curveInput_->frames.push_back(result.frames.back());
    }
    const auto ionCount = result.spinLengths.size();
    const auto lastIon = static_cast<int>(
        std::min(ionCount == 0 ? 0 : ionCount - 1,
                 static_cast<std::size_t>(std::numeric_limits<int>::max())));
    ui->spinBoxIonIndex_1->setMaximum(lastIon);
    ui->spinBoxIonIndex_2->setMaximum(lastIon);
    generateButton_->setEnabled(ionCount != 0);
    generateButton_->setToolTip(ionCount != 0 ? QString{} :
                                    tr("Run Calculate in Parameters before generating plots."));

    UrFaustSim::SimulationResult plotData;
    plotData.frames.reserve(result.frames.size());
    for (const auto &frame : result.frames) {
        plotData.frames.push_back({frame.sweep, frame.energy, {}});
    }

    EnergyPlotDialog::drawPlot(
        *ui->energyGraphicsView, plotData, tr("Energy (meV)"));
    if (ui->tabWidget->currentWidget() == savePlotTab_) {
        refreshSavePlots();
    }
}

void FaustSpinCurvesDialog::refreshSavePlots()
{
    const QSignalBlocker blocker(savePlotCombo_);
    savePlotCombo_->clear();
    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        if (plotSceneForTab(*ui->tabWidget, i)) {
            savePlotCombo_->addItem(ui->tabWidget->tabText(i), i);
        }
    }
    const int lastPlotIndex = savePlotCombo_->findData(lastPlotTab_);
    savePlotCombo_->setCurrentIndex(lastPlotIndex < 0 && savePlotCombo_->count() > 0
                                        ? 0 : lastPlotIndex);
    savePlotButton_->setEnabled(savePlotCombo_->currentIndex() >= 0
                                && ui->setcurvespage->isEnabled());
}

void FaustSpinCurvesDialog::saveSelectedPlot()
{
    if (savePlotCombo_->currentIndex() < 0) {
        return;
    }
    auto *scene = plotSceneForTab(*ui->tabWidget, savePlotCombo_->currentData().toInt());
    if (!scene) {
        refreshSavePlots();
        return;
    }

    const QStringList filters{
        tr("SVG image (*.svg)"),
        tr("PNG image (*.png)"),
        tr("JPEG image (*.jpg *.jpeg)")
    };
    const QStringList suffixes{QStringLiteral("svg"), QStringLiteral("png"), QStringLiteral("jpg")};
    QString selectedFilter = filters.front();
    const QString title = tr("Save Plot");
    QString fileName = QFileDialog::getSaveFileName(
        this, title, QStringLiteral("plot"), filters.join(QStringLiteral(";;")), &selectedFilter);
    if (fileName.isEmpty()) {
        return;
    }

    const QString suffix = suffixes.value(filters.indexOf(selectedFilter), suffixes.front());
    const QString extension = QFileInfo(fileName).suffix().toLower();
    if (extension.isEmpty()) {
        if (!fileName.endsWith(QLatin1Char('.'))) {
            fileName += QLatin1Char('.');
        }
        fileName += suffix;
        // The native dialog only checked the path it returned.
        if (QFileInfo::exists(fileName)
            && QMessageBox::question(this, title, tr("Replace the existing file %1?")
                                                      .arg(QFileInfo(fileName).fileName()),
                                     QMessageBox::Yes | QMessageBox::No,
                                     QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
    } else if (extension != suffix
               && !(suffix == QStringLiteral("jpg") && extension == QStringLiteral("jpeg"))) {
        QMessageBox::warning(this, title, tr("Use the .%1 extension for the selected format.").arg(suffix));
        return;
    }

    const QString error = EnergyPlotDialog::writePlot(*scene, fileName, savePlotCombo_->currentText());
    if (!error.isEmpty()) {
        QMessageBox::critical(this, title, error);
    }
}

void FaustSpinCurvesDialog::generateCurves()
{
    std::vector<CurveRequest> requests;
    const auto checkFieldRange = [](double min, double max) {
        if (min >= max) {
            throw std::invalid_argument("B max must be greater than B min.");
        }
    };
    const auto checkAngleRange = [this](std::size_t angleFlag, double min, double max, double fixed) {
        if (max <= min || (angleFlag == 0 ? max : fixed) > 180.0) {
            throw std::invalid_argument(
                "Choose increasing angle limits and a polar angle from 0 to 180 degrees.");
        }
        if (Vector3D_Decart::norm(curveInput_->config.magneticField) == 0.0) {
            throw std::invalid_argument("Angle sweeps need a nonzero field from Parameters.");
        }
    };
    try {
        if (ui->checkBox->isChecked()) {
            const auto ion = static_cast<std::size_t>(ui->spinBoxIonIndex_1->value());
            const auto axis = static_cast<std::size_t>(ui->comboBoxAxis_1->currentIndex());
            const auto angleFlag = static_cast<std::size_t>(
                ui->comboBoxAngleConstant_1->currentIndex());
            const double min = ui->doubleSpinBoxAngleMin_1->value();
            const double max = ui->doubleSpinBoxAngleMax_1->value();
            const double fixed = ui->doubleSpinBoxConstantangle_1->value();
            const auto points = static_cast<std::uint64_t>(ui->spinBoxPointsCount->value());
            checkAngleRange(angleFlag, min, max, fixed);
            requests.push_back({
                ui->energyGraphicsView_3, ui->spinVsBDirectionTab,
                angleFlag == 0 ? tr("Polar angle (deg)") : tr("Azimuth angle (deg)"),
                tr("Spin direction %1").arg(ui->comboBoxAxis_1->currentText()),
                [ion, axis, angleFlag, min, max, fixed, points](const auto &result) {
                    return anglesInDegrees(Curves1::spin_direction_vs_B_direction(
                        result, ion, axis, angleFlag, max * radiansPerDegree,
                        min * radiansPerDegree, fixed * radiansPerDegree, points));
                }
            });
        }
        if (ui->checkBox_2->isChecked()) {
            const auto ion = static_cast<std::size_t>(ui->spinBoxIonIndex_2->value());
            const auto axis = static_cast<std::size_t>(ui->comboBoxAxis_2->currentIndex());
            const double min = ui->doubleSpinBoxB_min->value();
            const double max = ui->doubleSpinBoxB_Max->value();
            const auto points = static_cast<std::uint64_t>(ui->spinBoxPointsCount_2->value());
            checkFieldRange(min, max);
            const auto direction = fieldDirection(*ui->magneticFieldTableWidget);
            requests.push_back({
                ui->energyGraphicsView_4, ui->spinVsBModuleTab, tr("|B| (T)"),
                tr("Spin direction %1").arg(ui->comboBoxAxis_2->currentText()),
                [ion, axis, direction, min, max, points](const auto &result) {
                    return Curves1::spin_direction_vs_B_module(
                        result, ion, axis, direction, max, min, points);
                }
            });
        }
        if (ui->checkBox_3->isChecked()) {
            const auto axis = static_cast<std::size_t>(ui->comboBoxAxis_4->currentIndex());
            const auto angleFlag = static_cast<std::size_t>(
                ui->comboBoxAngleConstant_2->currentIndex());
            const double min = ui->doubleSpinBoxAngleMin_2->value();
            const double max = ui->doubleSpinBoxAngleMax_2->value();
            const double fixed = ui->doubleSpinBoxConstantangle_2->value();
            const auto points = static_cast<std::uint64_t>(ui->spinBoxPointsCount_4->value());
            checkAngleRange(angleFlag, min, max, fixed);
            requests.push_back({
                ui->energyGraphicsView_5, ui->momentVsBDirectionTab,
                angleFlag == 0 ? tr("Polar angle (deg)") : tr("Azimuth angle (deg)"),
                tr("Total moment %1 (meV/T)").arg(ui->comboBoxAxis_4->currentText()),
                [axis, angleFlag, min, max, fixed, points](const auto &result) {
                    return anglesInDegrees(Curves1::total_magnetic_moment_direction_vs_B_direction(
                        result, axis, angleFlag, max * radiansPerDegree,
                        min * radiansPerDegree, fixed * radiansPerDegree, points));
                }
            });
        }
        if (ui->checkBox_4->isChecked()) {
            const auto axis = static_cast<std::size_t>(ui->comboBoxAxis_3->currentIndex());
            const double min = ui->doubleSpinBoxB_Min_1->value();
            const double max = ui->doubleSpinBoxB_max_1->value();
            const auto points = static_cast<std::uint64_t>(ui->spinBoxPointsCount_3->value());
            checkFieldRange(min, max);
            const auto direction = fieldDirection(*ui->magneticFieldTableWidget_2);
            requests.push_back({
                ui->energyGraphicsView_6, ui->momentVsBModuleTab, tr("|B| (T)"),
                tr("Total moment %1 (meV/T)").arg(ui->comboBoxAxis_3->currentText()),
                [axis, min, max, direction, points](const auto &result) {
                    return Curves1::total_magnetic_moment_direction_vs_B_module(
                        result, axis, max, min, direction, points);
                }
            });
        }
        if (ui->checkBox_5->isChecked()) {
            const double min = ui->doubleSpinBoxB_min_2->value();
            const double max = ui->doubleSpinBoxB_Max_2->value();
            const auto points = static_cast<std::uint64_t>(ui->spinBoxPointsCount_9->value());
            checkFieldRange(min, max);
            const auto direction = fieldDirection(*ui->magneticFieldTableWidget_3);
            requests.push_back({
                ui->energyGraphicsView_7, ui->momentModuleVsBModuleTab, tr("|B| (T)"),
                tr("Total moment magnitude (meV/T)"),
                [min, max, points, direction](const auto &result) {
                    return Curves1::total_magnetic_moment_module_vs_B_module(
                        result, max, min, points, direction);
                }
            });
        }
        if (ui->checkBox_6->isChecked()) {
            const double min = ui->doubleSpinBoxB_min_5->value();
            const double max = ui->doubleSpinBoxB_Max_5->value();
            const auto points = static_cast<std::uint64_t>(ui->spinBoxPointsCount_10->value());
            checkFieldRange(min, max);
            const auto direction = fieldDirection(*ui->magneticFieldTableWidget_7);
            requests.push_back({
                ui->energyGraphicsView_8, ui->hysteresisTab, tr("B (T)"),
                tr("Longitudinal moment (meV/T)"),
                [min, max, direction, points](const auto &result) {
                    return Curves1::hysteresis(result, max, min, direction, points);
                }
            });
        }
    } catch (const std::exception &error) {
        QMessageBox::warning(this, tr("Curve settings"), QString::fromUtf8(error.what()));
        return;
    }
    if (requests.empty()) {
        QMessageBox::information(this, tr("Curves"), tr("Select at least one plot."));
        return;
    }

    auto outcomes = std::make_shared<std::vector<CurveOutcome>>(requests.size());
    auto *worker = QThread::create([input = *curveInput_, requests, outcomes] {
        for (std::size_t i = 0; i < requests.size(); ++i) {
            auto &outcome = (*outcomes)[i];
            try {
                outcome.points = requests[i].calculate(input);
                if (outcome.points.empty() || !std::all_of(
                        outcome.points.begin(), outcome.points.end(), [](const auto &point) {
                            return std::isfinite(point.first) && std::isfinite(point.second);
                        })) {
                    throw std::runtime_error("Curve has no valid data.");
                }
            } catch (const std::exception &error) {
                outcome.error = QString::fromUtf8(error.what());
            } catch (...) {
                outcome.error = QStringLiteral("Unexpected simulation error.");
            }
        }
    });

    generateButton_->setEnabled(false);
    generateButton_->setText(tr("Generating..."));
    ui->setcurvespage->setEnabled(false);
    savePlotButton_->setEnabled(false);
    connect(worker, &QThread::finished, this,
            [this, requests = std::move(requests), outcomes] {
                ui->setcurvespage->setEnabled(true);
                generateButton_->setEnabled(true);
                generateButton_->setText(tr("Generate plots"));

                QWidget *firstTab = nullptr;
                QStringList errors;
                for (std::size_t i = 0; i < requests.size(); ++i) {
                    const auto &request = requests[i];
                    const auto &outcome = (*outcomes)[i];
                    if (!outcome.error.isEmpty()) {
                        request.view->scene()->clear();
                        errors << ui->tabWidget->tabText(ui->tabWidget->indexOf(request.tab))
                                      + QStringLiteral(": ") + outcome.error;
                        continue;
                    }
                    drawCurve(request, outcome.points);
                    if (!firstTab) {
                        firstTab = request.tab;
                    }
                }
                if (ui->tabWidget->currentWidget() == savePlotTab_) {
                    refreshSavePlots();
                } else if (firstTab) {
                    ui->tabWidget->setCurrentWidget(firstTab);
                }
                if (!errors.isEmpty()) {
                    QMessageBox::warning(this, tr("Curve calculation"), errors.join(QLatin1Char('\n')));
                }
            });
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}

bool FaustSpinCurvesDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Show || event->type() == QEvent::Resize) {
        if (auto *view = qobject_cast<QGraphicsView *>(watched)) {
            QTimer::singleShot(0, view, [view] { fitPlot(*view); });
        }
    }
    return QDialog::eventFilter(watched, event);
}

