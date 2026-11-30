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
}
