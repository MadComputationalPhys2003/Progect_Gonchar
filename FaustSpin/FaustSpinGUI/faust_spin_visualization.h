#ifndef FAUST_SPIN_VISUALIZATION_H
#define FAUST_SPIN_VISUALIZATION_H

#include <QDialog>
#include <cstddef>
#include <optional>

class QTextBrowser;

namespace FaustSpinSim {
struct SimulationResult;
}

namespace WriteFileFaustSpinSimulation {
enum class ResultFrames;
}

namespace Ui {
class FaustSpinVisualization;
}

class FaustSpinVisualization : public QDialog
{
    Q_OBJECT

public:
    explicit FaustSpinVisualization(QWidget *parent = nullptr);
    ~FaustSpinVisualization() override;

    // The result must remain alive and stable while this dialog is open.
    void setResult(const FaustSpinSim::SimulationResult &result,
                   WriteFileFaustSpinSimulation::ResultFrames totalMomentFrames);
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
private:
    struct Selection {
        std::size_t firstIon;
        std::optional<std::size_t> secondIon;
    };

    void updateFrame(int frameIndex);
    void updateFrameInfo();
    void openSaveFrameDialog();

    Ui::FaustSpinVisualization *ui;
    QTextBrowser *frameInfoBrowser_ = nullptr;
    std::optional<Selection> selection_;
    const FaustSpinSim::SimulationResult *result_ = nullptr;
    WriteFileFaustSpinSimulation::ResultFrames totalMomentFrames_{};
};

#endif // FAUST_SPIN_VISUALIZATION_H

