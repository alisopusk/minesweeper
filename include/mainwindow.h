#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "minesweepergame.h"
#include "settingsdialog.h"

#include <QGridLayout>
#include <QLCDNumber>
#include <QMainWindow>
#include <QPushButton>
#include <QStatusBar>

class MainWindow : public QMainWindow {
	Q_OBJECT

  public:
	void setDebugMode(bool debug);
	explicit MainWindow(bool debugMode = false, QWidget* parent = nullptr);

  protected:
	void resizeEvent(QResizeEvent* event) override;
	void closeEvent(QCloseEvent* event) override;

  private slots:
	void onCellClicked();
	void onCellRightClicked();
	void newGame();
	void showSettings();
	void saveGame();
	void loadGame();
	void quickSave();
	void quickLoad();
	void updateUI();
	void showInfo();
    void blinkTimerBeforeStart();
    void onFlagsExceeded();
	void updateButtonSizes();

  private:
    QWidget* toolbarContainer;
	QWidget* menuContainer;
	QWidget* toolBar;
	QLCDNumber* flags_;
	QLCDNumber* timer_;
	QPushButton* faceButton_;
	QVector<QVector<QPushButton*>> buttons_;
	MinesweeperGame* game_;
	QGridLayout* gridLayout_;
	bool debugMode_;
	QString quickSaveFile_ = "quicksave.msav";
    const QString lcdStyle_ = R"(
            QLCDNumber {
                background: #0D0D0D;
                border: 3px solid #5A5A5A;
                color: #FF0000;
                border-radius: 5px;
            }
        )";

	bool timeUp_ = false;
    int timeLimit_;
    bool timeLimitedMode_;
	bool isFlagsBlinking_;
	bool isTimerBlinking_;
	bool awaitingFirstMove_;
    bool attemptFlagsExceeded_ = false;
	int previousRemainFlags_ = 0;
    QTimer* blinkFlagTimer_;
    QTimer* preGameBlinkTimer_;
    QTimer* gameTimer_;
    int secondsElapsed_;

	void resetFaceButtonIcon();
	void updateTimer();
	void createMenu();
	void createToolbar();
	void createGrid();
	void clearGrid();
    void updateButton(int x, int y);
    void showCells();
};

#endif	  // MAINWINDOW_H
