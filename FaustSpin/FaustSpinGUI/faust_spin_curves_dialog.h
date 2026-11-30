#ifndef FAUST_SPIN_CURVES_DIALOG_H
#define FAUST_SPIN_CURVES_DIALOG_H

#include <QDialog>

namespace Ui {
class FaustSpinCurvesDialog;
}

class FaustSpinCurvesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FaustSpinCurvesDialog(QWidget *parent = nullptr);
    ~FaustSpinCurvesDialog();

private:
    Ui::FaustSpinCurvesDialog *ui;
};

#endif // FAUST_SPIN_CURVES_DIALOG_H
