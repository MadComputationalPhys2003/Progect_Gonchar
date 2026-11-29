#pragma once

#include "FaustSpinSimulation.h"
#include "spin_parameters_dialog.h"
#include <optional>
#include <QDialog>
#include <array>

QT_BEGIN_NAMESPACE
namespace Ui { class FaustSpinParametersDialog; }
class QSpinBox;
class QDoubleSpinBox;
QT_END_NAMESPACE

class FaustSpinParametersDialog : public QDialog
{
public:
    explicit FaustSpinParametersDialog(
        const FaustSpinSim::SimulationConfig &config,
        QWidget *parent = nullptr);
    ~FaustSpinParametersDialog() override;

    void accept() override;
    void applyTo(FaustSpinSim::SimulationConfig &config) const;
    bool validateInputs();
private slots:
    void on_buttonBox_accepted();

private:
    void updateDimensionControls(int index);
    void readLattice(FaustSpinSim::SimulationConfig &config) const;
    bool exchangeFitsLattice(const FaustSpinSim::SimulationConfig &config) const;
    bool anisotropyFitsLattice(const FaustSpinSim::SimulationConfig &config) const;

    Ui::FaustSpinParametersDialog *ui;
    FaustSpinSim::SimulationConfig exchangeConfig_;
    FaustSpinSim::SimulationConfig anisotropyConfig_;
    FaustSpinSim::SimulationConfig gFactorConfig_;
    std::array<QSpinBox *, 3> sizeEditors{};
    void setupMagneticFieldEditors();
    bool readMagneticField();

std::optional<SpinParametersDialog::Settings> spinSettings_;
    FaustSpinSim::Vector3 magneticField_;
    std::array<QDoubleSpinBox *, 4> magneticFieldEditors_{};
};