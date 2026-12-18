#include "mainwindow.h"
#include "main_window_1.h"
#include "ui_mainwindow.h"
#include "faust_spin_parameters_dialog.h"
#include "faust_spin_visualization.h"
#include "Write_To_File.h"
#include "Additional calculus/Angles.h"
#include "Additional calculus/IonMagnetMoment.h"
#include "faust_spin_curves_dialog.h"

#include <QAbstractTableModel>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMetaType>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QTableView>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QVariant>
#include <QVBoxLayout>

#include <exception>
#include <memory>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace {

using WriteFileFaustSpinSimulation::ResultFrames;

struct AdditionalCalculusFrames
{
    ResultFrames ionMoments = ResultFrames::None;
    ResultFrames totalMoment = ResultFrames::None;
    ResultFrames angles = ResultFrames::None;
};

} // namespace

Q_DECLARE_METATYPE(AdditionalCalculusFrames)

namespace {

enum class MomentType { SingleIon, Total };

ResultFrames selectedResultFrames(const FaustSpinParametersDialog &dialog,
                                  const QString &sectionName,
                                  const QString &allFramesName,
                                  const QString &lastFrameName)
{
    const auto isChecked = [&dialog](const QString &name) {
        const auto *box = dialog.findChild<QCheckBox *>(name);
        return box && box->isChecked();
    };

    if (!isChecked(QStringLiteral("checkBoxAdditionalCalculus")) ||
        !isChecked(sectionName)) {
        return ResultFrames::None;
    }
    if (isChecked(allFramesName)) {
        return ResultFrames::All;
    }
    return isChecked(lastFrameName) ? ResultFrames::Last : ResultFrames::None;
}

class MagneticMomentTableModel final : public QAbstractTableModel
{
public:
    MagneticMomentTableModel(const FaustSpinSim::SimulationResult &result,
                             std::size_t frameIndex, MomentType type, QObject *parent)
        : QAbstractTableModel(parent), result_(result), frameIndex_(frameIndex)
    {
        if (type == MomentType::Total) {
            totalMoment_ = IonMagneticMoment::total_magnetic_moment(result_, frameIndex_);
        }
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        if (parent.isValid()) {
            return 0;
        }
        return totalMoment_ ? 1 : static_cast<int>(result_.spinIndices.size());
    }

    int columnCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : 4;
    }

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override
    {
        if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
            switch (section) {
            case 0: return totalMoment_ ? tr("Frame") : tr("Ion");
            case 1: return tr("Moment X (meV/T)");
            case 2: return tr("Moment Y (meV/T)");
            case 3: return tr("Moment Z (meV/T)");
            }
        }
        return QAbstractTableModel::headerData(section, orientation, role);
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (role != Qt::DisplayRole || !index.isValid()) {
            return {};
        }

        const auto ionIndex = static_cast<std::size_t>(index.row());
        if (index.column() == 0) {
            return static_cast<qulonglong>(
                totalMoment_ ? frameIndex_ : result_.spinIndices[ionIndex]);
        }

        const auto moment = totalMoment_
                                ? *totalMoment_
                                : IonMagneticMoment::ion_magnetic_moment(result_, frameIndex_, ionIndex);
        return QString::number(moment[static_cast<std::size_t>(index.column() - 1)], 'g', 12);
    }

    void setFrameIndex(int frameIndex)
    {
        frameIndex_ = static_cast<std::size_t>(frameIndex);
        if (totalMoment_) {
            totalMoment_ = IonMagneticMoment::total_magnetic_moment(result_, frameIndex_);
        }
        emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1),
                         {Qt::DisplayRole});
    }

private:
    const FaustSpinSim::SimulationResult &result_;
    std::size_t frameIndex_;
    std::optional<FaustSpinSim::Vector3> totalMoment_;
};

class IonAngleTableModel final : public QAbstractTableModel
{
public:
    IonAngleTableModel(const FaustSpinSim::SimulationResult &result,
                       std::size_t frameIndex, QObject *parent)
        : QAbstractTableModel(parent), result_(result),
        angles_(Angless::angles_between_ions_single_frame(result, frameIndex))
    {
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(angles_.size());
    }

    int columnCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : 3;
    }

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override
    {
        if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
            switch (section) {
            case 0: return tr("Ion i");
            case 1: return tr("Ion j");
            case 2: return tr("Angle (deg)");
            }
        }
        return QAbstractTableModel::headerData(section, orientation, role);
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (role != Qt::DisplayRole || !index.isValid()) {
            return {};
        }

        const auto pairIndex = static_cast<std::size_t>(index.row());
        if (index.column() == 2) {
            constexpr double radiansToDegrees = 180.0 / std::numbers::pi;
            return QString::number(angles_[pairIndex] * radiansToDegrees, 'g', 12);
        }

        const auto &pair = result_.exchangePairs[pairIndex];
        const auto ionIndex = index.column() == 0 ? pair.first : pair.second;
        return static_cast<qulonglong>(result_.spinIndices[ionIndex]);
    }

    void setFrameIndex(int frameIndex)
    {
        angles_ = Angless::angles_between_ions_single_frame(
            result_, static_cast<std::size_t>(frameIndex));

        if (!angles_.empty()) {
            emit dataChanged(index(0, 2), index(rowCount() - 1, 2), {Qt::DisplayRole});
        }
    }

private:
    const FaustSpinSim::SimulationResult &result_;
    std::vector<double> angles_;
};

template <typename Model, typename... ModelArgs>
QWidget *createResultPage(const FaustSpinSim::SimulationResult &result,
                          ResultFrames frames, QWidget *parent, bool keyboardTracking,
                          ModelArgs... modelArgs)
{
    const auto lastFrame = result.frames.size() - 1;
    const bool allFrames = frames == ResultFrames::All;

    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *view = new QTableView(page);
    auto *model = new Model(result, allFrames ? 0 : lastFrame, modelArgs..., view);
    view->setModel(model);
    view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    view->verticalHeader()->hide();

    if (allFrames) {
        auto *frameControl = new QSpinBox(page);
        frameControl->setRange(0, static_cast<int>(lastFrame));
        frameControl->setKeyboardTracking(keyboardTracking);

        auto *form = new QFormLayout;
        form->addRow(QObject::tr("Frame"), frameControl);
        layout->addLayout(form);

        QObject::connect(frameControl, qOverload<int>(&QSpinBox::valueChanged),
                         model, &Model::setFrameIndex);
    }

    layout->addWidget(view);
    return page;
}

void showAdditionalResults(QWidget *parent, const FaustSpinSim::SimulationResult &result,
                           ResultFrames ionFrames, ResultFrames totalFrames,
                           ResultFrames angleFrames, const QString &summary)
{
    QDialog dialog(parent);
    dialog.resize(720, 480);

    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(summary, &dialog));

    const int resultCount = (ionFrames != ResultFrames::None) +
                            (totalFrames != ResultFrames::None) +
                            (angleFrames != ResultFrames::None);

    auto *tabs = resultCount > 1 ? new QTabWidget(&dialog) : nullptr;
    if (tabs) {
        dialog.setWindowTitle(QObject::tr("Additional Calculus"));
        layout->addWidget(tabs);
    }

    const auto addPage = [&](QWidget *page, const QString &title) {
        if (tabs) {
            tabs->addTab(page, title);
        } else {
            dialog.setWindowTitle(title);
            layout->addWidget(page);
        }
    };

    if (ionFrames != ResultFrames::None) {
        addPage(createResultPage<MagneticMomentTableModel>(
                    result, ionFrames, &dialog, true, MomentType::SingleIon),
                QObject::tr("Single Ion Magnetic Moments"));
    }

    if (totalFrames != ResultFrames::None) {
        addPage(createResultPage<MagneticMomentTableModel>(
                    result, totalFrames, &dialog, false, MomentType::Total),
                QObject::tr("Total Magnetic Moment"));
    }

    if (angleFrames != ResultFrames::None) {
        addPage(createResultPage<IonAngleTableModel>(
                    result, angleFrames, &dialog, false),
                QObject::tr("Angles Between Ions"));
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainMenu)
{
    ui->setupUi(this);
    ui->FaustPushButtom->setEnabled(true);

    auto *fileMenu = menuBar()->addMenu(tr("&File"));
    saveFaustSpinTxtAction_ = fileMenu->addAction(tr("Save File..."));
    saveFaustSpinTxtAction_->setEnabled(false);
    connect(saveFaustSpinTxtAction_, &QAction::triggered,
            this, &MainWindow::saveFaustSpinTxt);

    connect(ui->FaustPushButtom, &QPushButton::clicked, this, [this] {
        FaustSpinParametersDialog dialog(faustSpinConfig, this);
        auto *dialogMenuBar = new QMenuBar(&dialog);
        dialogMenuBar->setNativeMenuBar(false);
        dialog.layout()->setMenuBar(dialogMenuBar);
        dialogMenuBar->addMenu(tr("&File"))->addAction(saveFaustSpinTxtAction_);

        auto *calculate = dialog.findChild<QPushButton *>("CalculatepushButton");
        calculate->setAutoDefault(false);

        connect(calculate, &QPushButton::clicked, &dialog, [this, &dialog] {
            if (dialog.validateInputs()) {
                startFaustSpin(dialog);
            }
        });

        if (auto *spinVisualization =
            dialog.findChild<QPushButton *>("pushButtonSpinVisualization")) {
            spinVisualization->setAutoDefault(false);
            spinVisualization->setEnabled(faustSpinResult_.has_value());

            connect(spinVisualization, &QPushButton::clicked, &dialog, [this, &dialog] {
                if (!faustSpinResult_ || faustSpinResult_->frames.empty()) {
                    return;
                }

                FaustSpinVisualization visualization(&dialog);
                const auto frames = saveFaustSpinTxtAction_->data().value<AdditionalCalculusFrames>();
                visualization.setResult(*faustSpinResult_, frames.totalMoment);
                visualization.exec();
            });
        }

        if (auto *curvesButton = dialog.findChild<QPushButton *>("pushButtonCurves")) {
            curvesButton->setAutoDefault(false);

            connect(curvesButton, &QPushButton::clicked, &dialog, [this, &dialog] {
                FaustSpinCurvesDialog curvesDialog(&dialog);
                if (faustSpinResult_) {
                    curvesDialog.setEnergyResult(*faustSpinResult_);
                }
                curvesDialog.exec();
            });
        }

        if (dialog.exec() == QDialog::Accepted) {
            dialog.applyTo(faustSpinConfig);
        }
    });
}

MainWindow::~MainWindow()
{
    if (faustSpinWorker_) {
        faustSpinWorker_->wait();
    }
    delete ui;
}

void MainWindow::startFaustSpin(FaustSpinParametersDialog &dialog)
{
    if (faustSpinWorker_) {
        return;
    }

    auto config = faustSpinConfig;
    dialog.applyTo(config);

    const auto ionMomentFrames = selectedResultFrames(
        dialog, QStringLiteral("checkBoxIonMagnetMoment"),
        QStringLiteral("checkBoxIonMagnetMomentAllFrames"),
        QStringLiteral("checkBoxIonMagnetMomentLastFrame"));

    const auto totalMomentFrames = selectedResultFrames(
        dialog, QStringLiteral("checkBoxTotalMagnetMoment"),
        QStringLiteral("checkBoxIonTotalMagnetMomentAllFrames"),
        QStringLiteral("checkBoxIonTotalMagnetMomentLastFrame"));

    const auto angleFrames = selectedResultFrames(
        dialog, QStringLiteral("checkBox"), QStringLiteral("checkBox_3"),
        QStringLiteral("checkBox_2"));

    struct Outcome {
        std::optional<FaustSpinSim::SimulationResult> result;
        QString error;
    };

    const auto outcome = std::make_shared<Outcome>();
    auto *worker = QThread::create([config = std::move(config), outcome]() mutable {
        try {
            FaustSpinSim::Simulation simulation(std::move(config));
            outcome->result.emplace(simulation.run());
        } catch (const std::exception &error) {
            outcome->error = QString::fromUtf8(error.what());
        } catch (...) {
            outcome->error = QStringLiteral("Unexpected simulation error.");
        }
    });

    worker->setParent(this);
    faustSpinWorker_ = worker;
    saveFaustSpinTxtAction_->setEnabled(false);

    QPointer<QPushButton> calculate(dialog.findChild<QPushButton *>("CalculatepushButton"));
    calculate->setText(tr("Calculating..."));
    calculate->setEnabled(false);

    QPointer<QPushButton> spinVisualization(
        dialog.findChild<QPushButton *>("pushButtonSpinVisualization"));
    if (spinVisualization) {
        spinVisualization->setEnabled(false);
    }

    QPointer<QPushButton> curvesButton(dialog.findChild<QPushButton *>("pushButtonCurves"));
    if (curvesButton) {
        curvesButton->setEnabled(false);
    }

    ui->FaustPushButtom->setEnabled(false);

    connect(worker, &QThread::finished, this,
            [this, worker, outcome, calculate, spinVisualization, curvesButton,
             ionMomentFrames, totalMomentFrames, angleFrames,
             parent = QPointer<QWidget>(&dialog)] {
                faustSpinWorker_ = nullptr;
                worker->deleteLater();
                ui->FaustPushButtom->setEnabled(true);

                const bool succeeded = outcome->result.has_value();
                if (succeeded) {
                    faustSpinResult_ = std::move(outcome->result);
                    saveFaustSpinTxtAction_->setData(QVariant::fromValue(AdditionalCalculusFrames{
                        ionMomentFrames, totalMomentFrames, angleFrames
                    }));
                }

                saveFaustSpinTxtAction_->setEnabled(faustSpinResult_.has_value());

                if (calculate) {
                    calculate->setText(tr("Calculate"));
                    calculate->setEnabled(true);
                }
                if (spinVisualization) {
                    spinVisualization->setEnabled(faustSpinResult_.has_value());
                }
                if (curvesButton) {
                    curvesButton->setEnabled(true);
                }

                QWidget *messageParent = parent ? parent.data() : this;
                if (!succeeded) {
                    QMessageBox::critical(messageParent, tr("FaustSpin error"), outcome->error);
                    return;
                }

                const auto &result = *faustSpinResult_;
                const auto summary = tr("Spins: %1\nInitial energy: %2 meV\n"
                                        "Final energy: %3 meV\nSweeps: %4\nConverged: %5")
                                         .arg(static_cast<qulonglong>(result.spinLengths.size()))
                                         .arg(result.frames.front().energy, 0, 'g', 12)
                                         .arg(result.frames.back().energy, 0, 'g', 12)
                                         .arg(static_cast<qulonglong>(result.completedSweeps))
                                         .arg(result.converged ? tr("Yes") : tr("No"));

                if (ionMomentFrames == ResultFrames::None &&
                    totalMomentFrames == ResultFrames::None &&
                    angleFrames == ResultFrames::None) {
                    QMessageBox::information(messageParent, tr("FaustSpin result"), summary);
                } else {
                    showAdditionalResults(messageParent, result, ionMomentFrames,
                                          totalMomentFrames, angleFrames, summary);
                }
            }, Qt::QueuedConnection);

    worker->start();
}

void MainWindow::saveFaustSpinTxt()
{
    if (!faustSpinResult_ || faustSpinWorker_) {
        return;
    }

    auto *dialogParent = QApplication::activeModalWidget();
    if (!dialogParent) {
        dialogParent = this;
    }

    const QString parentDirectory = QFileDialog::getExistingDirectory(
        dialogParent, tr("Choose parent folder for FaustSpin results"));
    if (parentDirectory.isEmpty()) {
        return;
    }

    bool accepted = false;
    const QString folderName = QInputDialog::getText(
                                   dialogParent, tr("Save File"), tr("Results folder name:"), QLineEdit::Normal,
                                   QStringLiteral("FaustSpin"), &accepted).trimmed();
    if (!accepted) {
        return;
    }
    if (folderName.isEmpty() || folderName.endsWith(u'.') || folderName.contains(u'/') ||
        folderName.contains(u'\\') || folderName.contains(u':')) {
        QMessageBox::warning(dialogParent, tr("Invalid folder name"),
                             tr("Enter a folder name without a path or a trailing period."));
        return;
    }

    QDir destination(parentDirectory);
    const QString savePath = destination.filePath(folderName);
    if (QFileInfo::exists(savePath)) {
        QMessageBox::warning(dialogParent, tr("Name already in use"),
                             tr("Choose a different name for the results folder."));
        return;
    }

    QTemporaryDir directory(destination.filePath(QStringLiteral(".FaustSpin_XXXXXX")));
    if (!directory.isValid()) {
        QMessageBox::critical(dialogParent, tr("TXT export error"), directory.errorString());
        return;
    }

    try {
        const auto frames = saveFaustSpinTxtAction_->data().value<AdditionalCalculusFrames>();
        WriteFileFaustSpinSimulation::write_all_txt(
            *faustSpinResult_, QFileInfo(directory.path()).filesystemFilePath(),
            frames.ionMoments, frames.totalMoment, frames.angles);
    } catch (const std::exception &error) {
        QMessageBox::critical(dialogParent, tr("TXT export error"), QString::fromUtf8(error.what()));
        return;
    }

    if (!destination.rename(QFileInfo(directory.path()).fileName(), folderName)) {
        QMessageBox::critical(dialogParent, tr("TXT export error"),
                              tr("Could not save the results to:\n%1")
                                  .arg(QDir::toNativeSeparators(savePath)));
        return;
    }
    directory.setAutoRemove(false);

    QMessageBox::information(dialogParent, tr("Saved"),
                             tr("Files saved to:\n%1").arg(QDir::toNativeSeparators(savePath)));
}
