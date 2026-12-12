#include "faust_spin_visualization.h"
#include "ui_faust_spin_visualization.h"
#include <QSizePolicy>
#include "FaustSpinSimulation.h"
#include "Write_To_File.h"
#include "Additional calculus/IonMagnetMoment.h"
#include "save_frame_dialog.h"
#include "spin_opengl_widget.h"
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QCoreApplication>
#include <QScrollArea>
#include <QWheelEvent>
#include <QKeySequence>
#include <QShortcut>
#include <QTextBrowser>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>

FaustSpinVisualization::FaustSpinVisualization(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FaustSpinVisualization)
{
    ui->setupUi(this);
    auto *legacyFrameInfoLabel = findChild<QLabel *>(QStringLiteral("frameInfoLabel"));
    frameInfoBrowser_ = findChild<QTextBrowser *>(QStringLiteral("textBrowserFrameInfoLabel"));
    if (!frameInfoBrowser_ && legacyFrameInfoLabel) {
        frameInfoBrowser_ = new QTextBrowser(legacyFrameInfoLabel->parentWidget());
        frameInfoBrowser_->setObjectName(QStringLiteral("textBrowserFrameInfoLabel"));
        frameInfoBrowser_->setGeometry(legacyFrameInfoLabel->geometry());
    }
    if (frameInfoBrowser_) {
        frameInfoBrowser_->setPlainText(tr("No results"));
        if (legacyFrameInfoLabel) {
            legacyFrameInfoLabel->hide();
        }
    }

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
    ui->visualizationScrollArea->widget()->setMinimumHeight(936);
    ui->spinOpenGLWidget->installEventFilter(this);
    ui->spinOpenGLWidget->setPickingEnabled(true);
    ui->visualizationScrollArea->setFocusPolicy(Qt::StrongFocus);
    ui->visualizationScrollArea->setFocus();
    setWindowTitle(tr("FaustSpin Visualization"));

    ui->frameSlider->setRange(0, 0);
    ui->frameSpinBox->setRange(0, 0);
    ui->frameSlider->setEnabled(false);
    ui->frameSpinBox->setEnabled(false);
    ui->saveSvgButton->setEnabled(false);
    ui->checkBoxInduction->setEnabled(false);
    ui->horizontalSliderdensity->setRange(1, 5);
    ui->horizontalSliderdensity->setValue(5);
    ui->horizontalSliderdensity->setEnabled(false);

    connect(ui->checkBoxInduction, &QCheckBox::toggled, this, [this](bool show) {
        ui->horizontalSliderdensity->setEnabled(show);
        updateFrame(ui->frameSpinBox->value());
    });
    connect(ui->horizontalSliderdensity, &QSlider::valueChanged, this, [this] {
        updateFrame(ui->frameSpinBox->value());
    });

    connect(ui->frameSlider, &QSlider::valueChanged,
            ui->frameSpinBox, &QSpinBox::setValue);
    connect(ui->frameSpinBox, &QSpinBox::valueChanged,
            ui->frameSlider, &QSlider::setValue);
    connect(ui->frameSpinBox, &QSpinBox::valueChanged,
            this, &FaustSpinVisualization::updateFrame);

    connect(ui->viewXButton, &QPushButton::clicked,
            ui->spinOpenGLWidget, &SpinOpenGLWidget::setViewAlongX);
    connect(ui->viewYButton, &QPushButton::clicked,
            ui->spinOpenGLWidget, &SpinOpenGLWidget::setViewAlongY);
    connect(ui->viewZButton, &QPushButton::clicked,
            ui->spinOpenGLWidget, &SpinOpenGLWidget::setViewAlongZ);
    connect(ui->resetViewButton, &QPushButton::clicked,
            ui->spinOpenGLWidget, &SpinOpenGLWidget::resetView);
    connect(ui->saveSvgButton, &QPushButton::clicked,
            this, &FaustSpinVisualization::openSaveFrameDialog);
    connect(ui->spinOpenGLWidget, &SpinOpenGLWidget::ionPicked, this, [this](std::size_t ion) {
        selection_ = Selection{ion, std::nullopt};
        updateFrameInfo();
    });
    connect(ui->spinOpenGLWidget, &SpinOpenGLWidget::edgePicked, this,
            [this](std::size_t first, std::size_t second) {
                selection_ = Selection{first, second};
                updateFrameInfo();
            });
    connect(ui->spinOpenGLWidget, &SpinOpenGLWidget::selectionCleared, this, [this] {
        selection_.reset();
        updateFrameInfo();
    });
}

FaustSpinVisualization::~FaustSpinVisualization()
{
    delete ui;
}

void FaustSpinVisualization::setResult(
    const FaustSpinSim::SimulationResult &result,
    WriteFileFaustSpinSimulation::ResultFrames totalMomentFrames)
{
    result_ = &result;
    totalMomentFrames_ = totalMomentFrames;
    selection_.reset();
    const QSignalBlocker sliderBlocker(ui->frameSlider);
    const QSignalBlocker spinBoxBlocker(ui->frameSpinBox);

    const bool hasFrames = !result.frames.empty();
    const auto maxIndex = static_cast<std::size_t>(std::numeric_limits<int>::max());
    const int lastFrame = hasFrames
                              ? static_cast<int>(std::min(result.frames.size() - 1, maxIndex))
                              : 0;

    ui->frameSlider->setRange(0, lastFrame);
    ui->frameSlider->setValue(lastFrame);
    ui->frameSlider->setEnabled(lastFrame > 0);

    ui->frameSpinBox->setRange(0, lastFrame);
    ui->frameSpinBox->setValue(lastFrame);
    ui->frameSpinBox->setEnabled(lastFrame > 0);

    ui->saveSvgButton->setEnabled(hasFrames);
    const auto &field = result.config.magneticField;
    const bool hasField = hasFrames && result.config.zeemanEnabled &&
                          (field[0] != 0.0 || field[1] != 0.0 || field[2] != 0.0);

    const QSignalBlocker fieldToggleBlocker(ui->checkBoxInduction);
    ui->checkBoxInduction->setEnabled(hasField);
    if (!hasField) {
        ui->checkBoxInduction->setChecked(false);
    }
    ui->horizontalSliderdensity->setEnabled(
        hasField && ui->checkBoxInduction->isChecked());
    if (hasFrames) {
        updateFrame(lastFrame);
    } else {
        ui->spinOpenGLWidget->setFrame({}, {});
        updateFrameInfo();
    }
}

void FaustSpinVisualization::updateFrame(int frameIndex)
{
    if (!result_ || frameIndex < 0 ||
        static_cast<std::size_t>(frameIndex) >= result_->frames.size()) {
        return;
    }

    const auto &config = result_->config;
    const auto index = static_cast<std::size_t>(frameIndex);
    const auto &frame = result_->frames[index];

    UrFaustSim::SimulationConfig viewConfig;
    viewConfig.lx = config.lx;
    viewConfig.ly = config.ly;
    viewConfig.lz = config.lz;

    switch (config.dimension) {
    case FaustSpin::Dimension::one:
        viewConfig.dimension = UrFaust::Dimension::one;
        break;
    case FaustSpin::Dimension::two:
        viewConfig.dimension = UrFaust::Dimension::two;
        break;
    case FaustSpin::Dimension::three:
        viewConfig.dimension = UrFaust::Dimension::three;
        break;
    }

    QVector3D fieldDirection;
    if (config.zeemanEnabled && ui->checkBoxInduction->isChecked()) {
        const auto &field = config.magneticField;
        const double scale = std::max({
            std::abs(field[0]), std::abs(field[1]), std::abs(field[2])});
        if (scale > 0.0) {
            fieldDirection = QVector3D(
                static_cast<float>(field[0] / scale),
                static_cast<float>(field[1] / scale),
                static_cast<float>(field[2] / scale));
        }
    }

    const auto fieldStride = static_cast<std::size_t>(
        ui->horizontalSliderdensity->maximum() -
        ui->horizontalSliderdensity->value() + 1);

    ui->spinOpenGLWidget->setFrame(
        viewConfig, {frame.sweep, frame.energy, frame.spinDirections},
        fieldDirection, fieldStride);
    updateFrameInfo();
}

void FaustSpinVisualization::updateFrameInfo()
{
    if (!frameInfoBrowser_) {
        return;
    }
    if (!result_ || result_->frames.empty()) {
        frameInfoBrowser_->setPlainText(tr("No results"));
        return;
    }

    const auto index = static_cast<std::size_t>(ui->frameSpinBox->value());
    const auto &frame = result_->frames[index];
    const auto formatMoment = [this](const FaustSpinSim::Vector3 &moment) {
        return tr("(%1, %2, %3) meV/T")
        .arg(moment[0], 0, 'g', 12)
            .arg(moment[1], 0, 'g', 12)
            .arg(moment[2], 0, 'g', 12);
    };
    using WriteFileFaustSpinSimulation::ResultFrames;
    const bool hasTotalMoment = totalMomentFrames_ == ResultFrames::All ||
                                (totalMomentFrames_ == ResultFrames::Last && index == result_->frames.size() - 1);
    const QString momentText = hasTotalMoment
                                   ? formatMoment(IonMagneticMoment::total_magnetic_moment(*result_, index))
                                   : tr("Not calculated for this frame");
    QString info = tr("Iteration: %1\nEnergy: %2 meV\nTotal magnetic moment (Mx, My, Mz): %3")
                       .arg(static_cast<qulonglong>(frame.sweep))
                       .arg(frame.energy, 0, 'g', 12)
                       .arg(momentText);

    if (selection_) {
        const auto first = selection_->firstIon;
        const auto firstId = static_cast<qulonglong>(result_->spinIndices[first]);
        if (selection_->secondIon) {
            const auto second = *selection_->secondIon;
            const auto secondId = static_cast<qulonglong>(result_->spinIndices[second]);
            const double cosAngle = Vector3D_Decart::scalar_product(
                frame.spinDirections[first], frame.spinDirections[second]);
            const double angle = std::acos(std::clamp(cosAngle, -1.0, 1.0))
                                 * (180.0 / std::numbers::pi);
            info += tr("\n\nIons: %1 and %2\nAngle between spins: %3 degrees")
                        .arg(firstId)
                        .arg(secondId)
                        .arg(angle, 0, 'g', 12);
        } else {
            const auto moment = IonMagneticMoment::ion_magnetic_moment(*result_, index, first);
            info += tr("\n\nIon: %1\nMagnetic moment (Mx, My, Mz): %2")
                        .arg(firstId)
                        .arg(formatMoment(moment));
        }
    }
    frameInfoBrowser_->setPlainText(info);
}

void FaustSpinVisualization::openSaveFrameDialog()
{
    if (!result_ || result_->frames.empty()) {
        return;
    }

    SaveFrameDialog dialog(this);
    dialog.setFrameSource(ui->spinOpenGLWidget, ui->frameSpinBox->value());
    dialog.exec();
}
bool FaustSpinVisualization::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->spinOpenGLWidget && event->type() == QEvent::Wheel) {
        auto *wheel = static_cast<QWheelEvent *>(event);
        if (!wheel->modifiers().testFlag(Qt::ControlModifier)) {
            auto *viewport = ui->visualizationScrollArea->viewport();
            QWheelEvent scrollEvent(
                viewport->mapFromGlobal(wheel->globalPosition()),
                wheel->globalPosition(),
                wheel->pixelDelta(), wheel->angleDelta(),
                wheel->buttons(), wheel->modifiers(),
                wheel->phase(), wheel->inverted(),
                wheel->source(), wheel->pointingDevice());

            QCoreApplication::sendEvent(viewport, &scrollEvent);
            return true;
        }
    }

    return QDialog::eventFilter(watched, event);
}
