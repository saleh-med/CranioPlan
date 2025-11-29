#ifndef CRANIOPLAN_TRANSFERFUNCTIONDIALOG_H
#define CRANIOPLAN_TRANSFERFUNCTIONDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include "TransferFunctionEditor.h"

class TransferFunctionDialog : public QDialog {
    Q_OBJECT
public:
    explicit TransferFunctionDialog(QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("Edit Transfer Function");
        resize(500, 200);

        QVBoxLayout* layout = new QVBoxLayout(this);

        mEditor = new TransferFunctionEditor(this);

        // Button box
        QDialogButtonBox* box =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

        layout->addWidget(mEditor);
        layout->addWidget(box);

        connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    void setStops(const std::vector<Stop>& stops) {
        mEditor->setStops(stops);
    }

    std::vector<Stop> stops() const {
        return mEditor->stops();
    }

private:
    TransferFunctionEditor* mEditor;
};


#endif //CRANIOPLAN_TRANSFERFUNCTIONDIALOG_H