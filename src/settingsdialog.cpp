#include "settingsdialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(int width, int height, int mines, QWidget* parent) : QDialog(parent) {
	validateInitialValues(width, height, mines);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	setStyleSheet(R"(
            QDialog {
                background: #f5f5f5;
            }
            QLabel {
                font-size: 18px;
                color: #34495e;
                margin: 5px 0;
            }
            QCheckBox {
                font-size: 18px;
                color: #34495e;
                margin: 5px 0;
            }
            QSpinBox {
                font-size: 18px;
                padding: 6px;
                border: 2px solid #bdc3c7;
                border-radius: 4px;
                min-width: 100px;
            }
            QPushButton {
                background: #1abc9c;
                color: white;
                padding: 8px 20px;
                border-radius: 4px;
                min-width: 80px;
            }
            QPushButton:hover {
                background: #16a085;
            }
        )");

    QVBoxLayout* layout = new QVBoxLayout(this);

    layout->addWidget(new QLabel("Width (" + QString::number(MIN_SIZE) + "-" + QString::number(MAX_SIZE) + "):"));
    widthSpin_ = new QSpinBox;
	widthSpin_->setRange(MIN_SIZE, MAX_SIZE);
	widthSpin_->setValue(width);
	layout->addWidget(widthSpin_);

	layout->addWidget(new QLabel("Height (" + QString::number(MIN_SIZE) + "-" + QString::number(MAX_SIZE) + "):"));
	heightSpin_ = new QSpinBox;
	heightSpin_->setRange(MIN_SIZE, MAX_SIZE);
	heightSpin_->setValue(height);
	layout->addWidget(heightSpin_);

	layout->addWidget(new QLabel("Mines (" + QString::number(MIN_MINES) + "-" + QString::number(width * height - 1) + "):"));
	minesSpin_ = new QSpinBox;
	minesSpin_->setRange(MIN_MINES, width * height - 1);
	minesSpin_->setValue(mines);
	layout->addWidget(minesSpin_);

	timeLimitCheckbox_ = new QCheckBox(tr("Enable Time Limited Mode"));
	layout->addWidget(timeLimitCheckbox_);

	QHBoxLayout* timeLayout = new QHBoxLayout();
	timeLayout->addWidget(new QLabel(tr("Time Limit (seconds):")));
	timeLimitSpin_ = new QSpinBox;
	timeLimitSpin_->setRange(1, 9999);
	timeLimitSpin_->setValue(30);
	timeLayout->addWidget(timeLimitSpin_);
	layout->addLayout(timeLayout);

	connect(timeLimitCheckbox_, &QCheckBox::toggled, timeLimitSpin_, &QSpinBox::setEnabled);
	timeLimitSpin_->setEnabled(false);

	QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal);
	layout->addWidget(buttons);

	connect(widthSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsDialog::updateMinesMax);
	connect(heightSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsDialog::updateMinesMax);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void SettingsDialog::updateMinesMax() {
	const int w = widthSpin_->value();
	const int h = heightSpin_->value();
	const int newMax = w * h - 1;

	minesSpin_->blockSignals(true);
    minesSpin_->setMaximum(newMax);
    if (minesSpin_->value() > newMax) {
		minesSpin_->setValue(newMax);
	}

	dynamic_cast<QLabel*>(layout()->itemAt(4)->widget())->setText("Mines (" + QString::number(MIN_MINES) + "-" + QString::number(newMax) + "):");
	minesSpin_->blockSignals(false);
}

void SettingsDialog::validateInitialValues(int& width, int& height, int& mines) {
	width = qBound(MIN_SIZE, width, MAX_SIZE);
	height = qBound(MIN_SIZE, height, MAX_SIZE);
	const int maxMines = qMin(width * height - 1, MAX_SIZE * MAX_SIZE);
	mines = qBound(MIN_MINES, mines, maxMines);
}

void SettingsDialog::getValues(int& width, int& height, int& mines, bool& timeLimited, int& timeLimit) const {
	width = widthSpin_->value();
	height = heightSpin_->value();
	mines = minesSpin_->value();
	timeLimited = timeLimitCheckbox_->isChecked();
	timeLimit = timeLimitSpin_->value();
}
