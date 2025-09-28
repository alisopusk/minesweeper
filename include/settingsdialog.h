#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H
#include "minesweepergame.h"

#include <QCheckBox>
#include <QDialog>
#include <QLabel>
#include <QSpinBox>

class SettingsDialog : public QDialog {
	Q_OBJECT

  public:
	SettingsDialog(int width, int height, int mines, QWidget* parent = nullptr);
    void getValues(int& width, int& height, int& mines, bool& timeLimited, int& timeLimit) const;

  private:
	QLabel* minesLabel_;
	QSpinBox* widthSpin_;
	QSpinBox* heightSpin_;
	QSpinBox* minesSpin_;
	QCheckBox* timeLimitCheckbox_;
	QSpinBox* timeLimitSpin_;
	void validateInitialValues(int& width, int& height, int& mines);

  private slots:
    void updateMinesMax();
};

#endif	  // SETTINGSDIALOG_H
