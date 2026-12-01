#ifndef FAUST_SPIN_VISUALIZATION_H
#define FAUST_SPIN_VISUALIZATION_H

#include <QDialog>

class QLabel;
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
    void updateFrame(int frameIndex);
    void openSaveFrameDialog();

    Ui::FaustSpinVisualization *ui;
    QLabel *legacyFrameInfoLabel_ = nullptr;
    QTextBrowser *frameInfoBrowser_ = nullptr;
    const FaustSpinSim::SimulationResult *result_ = nullptr;
    WriteFileFaustSpinSimulation::ResultFrames totalMomentFrames_{};
};

#endif // FAUST_SPIN_VISUALIZATION_H
