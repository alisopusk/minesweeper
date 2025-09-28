#include "mainwindow.h"
#include "minesweepergame.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDebug>
#include <QFileDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QtMath>

MainWindow::MainWindow(bool debugMode, QWidget* parent) : QMainWindow(parent), game_(new MinesweeperGame(this)), gridLayout_(new QGridLayout()), debugMode_(debugMode),
    timeUp_(false), timeLimitedMode_(false), isTimerBlinking_(false), awaitingFirstMove_(true) {
	blinkFlagTimer_ = new QTimer(this);
    preGameBlinkTimer_ = new QTimer(this);
    gameTimer_ = new QTimer(this);
	game_->setDebugMode(debugMode);

	QSettings settings("config.ini", QSettings::IniFormat);
	bool gameLoaded = game_->loadState(settings);
	settings.beginGroup("MainWindow");
	timeLimitedMode_ = settings.value("timeLimitedMode", false).toBool();
	timeLimit_ = settings.value("timeLimit", 0).toInt();
	secondsElapsed_ = settings.value("secondsElapsed", 0).toInt();
	awaitingFirstMove_ = settings.value("awaitingFirstMove", true).toBool();
	settings.endGroup();

    if (!gameLoaded) {
		game_->newGame(10, 10, 10);
		timeLimitedMode_ = false;
		timeLimit_ = 0;
		secondsElapsed_ = 0;
		awaitingFirstMove_ = true;
	}

	QWidget* centralWidget = new QWidget(this);
	centralWidget->setLayout(gridLayout_);
	setCentralWidget(centralWidget);
	setMinimumSize(550, 700);
	createMenu();
	createToolbar();
	createGrid();

	connect(game_, &MinesweeperGame::gridChanged, this, &MainWindow::updateUI);
	connect(game_, &MinesweeperGame::gameOver, this, &MainWindow::showCells);
	connect(preGameBlinkTimer_, &QTimer::timeout, this, &MainWindow::blinkTimerBeforeStart);
	connect(gameTimer_, &QTimer::timeout, this, &MainWindow::updateTimer);

	timer_->display(secondsElapsed_);
    if (awaitingFirstMove_) {
		preGameBlinkTimer_->start(200);
	}
    else {
		preGameBlinkTimer_->stop();
    }

    if (gameLoaded && !game_->isGameOver() && !awaitingFirstMove_) {
		gameTimer_->start(1000);
	}

    setWindowTitle("Minesweeper");
	menuBar()->setStyleSheet(
		"QMenuBar {"
		"   font: bold 25px;"
		"   background: #F8F9FA;"
		"}"
		"QMenuBar::item {"
		"   padding: 12px 25px;"
		"   color: #34495E;"
		"   border-radius: 5px;"
		"}"
		"QMenuBar::item:hover {"
		"   color: #1ABC9C;"
		"}"
        "QMenuBar::item:selected {"
        "   background: #1ABC9C;"
        "   color: white;"
        "}");

    statusBar()->setStyleSheet(
		"QStatusBar {"
		"   color: #2c3e50;"
		"   height: 24px;"
		"}");

    QTimer::singleShot(0, this, &MainWindow::updateUI);
}

void MainWindow::onFlagsExceeded() {
    attemptFlagsExceeded_ = true;
    if (!blinkFlagTimer_->isActive()) {
        blinkFlagTimer_->start(200);
        isFlagsBlinking_ = true;
    }
}

void MainWindow::updateTimer() {
    if (timeLimitedMode_) {
        if (secondsElapsed_ > 0) {
			secondsElapsed_--;
            timer_->display(secondsElapsed_);
		}
        else {
			gameTimer_->stop();
			timeUp_ = true;
            game_->triggerGameOverDueToTime();
		}
	}
    else {
		secondsElapsed_++;
		timer_->display(secondsElapsed_);
	}
}

void MainWindow::blinkTimerBeforeStart() {
    if (awaitingFirstMove_) {
		isTimerBlinking_ = !isTimerBlinking_;
        timer_->setStyleSheet(isTimerBlinking_ ? "QLCDNumber { background: #FF0000; color: #FFFFFF;  border: 3px solid "
        "#5A5A5A;border-radius: 5px}" : lcdStyle_);
	}
    else {
		preGameBlinkTimer_->stop();
        timer_->setStyleSheet(lcdStyle_);
	}
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!game_->isGameOver()) {
		QSettings settings("config.ini", QSettings::IniFormat);
		game_->saveState(settings);
		settings.beginGroup("MainWindow");
		settings.setValue("timeLimitedMode", timeLimitedMode_);
		settings.setValue("timeLimit", timeLimit_);
		settings.setValue("secondsElapsed", secondsElapsed_);
		settings.setValue("awaitingFirstMove", awaitingFirstMove_);
		settings.endGroup();
	}
    event->accept();
}

void MainWindow::clearGrid() {
	QLayoutItem* item;
    while ((item = gridLayout_->takeAt(0)) != nullptr) {
        delete item->widget();
		delete item;
	}
    buttons_.clear();
}

void MainWindow::resizeEvent(QResizeEvent* event) {
	QMainWindow::resizeEvent(event);
	updateButtonSizes();
	updateUI();
}

void MainWindow::createMenu() {
	QMenuBar* menuBar = this->menuBar();
	QMenu* gameMenu = menuBar->addMenu(tr("Game"));
	QString menuStyle =
		"QMenu {"
		"   background: white;"
		"   color: #34495E;"
		"   border: 2px solid #E0E0E0;"
		"   border-radius: 8px;"
		"}"
		"QMenu::item {"
		"   padding: 12px 40px;"
		"   color: #34495E;"
		"   min-width: 200px;"
		"   background: transparent;"
		"}"
		"QMenu::item:selected {"
		"   background: #E8F8F5;"
		"   color: #1ABC9C;"
		"}";

	gameMenu->setStyleSheet(menuStyle);
	gameMenu->addAction(tr("New Game"), this, &MainWindow::newGame, QKeySequence::New);
	gameMenu->addAction(tr("Settings"), this, &MainWindow::showSettings);
	gameMenu->addSeparator();
	gameMenu->addAction(tr("Save Game"), this, &MainWindow::saveGame, QKeySequence("Ctrl+Shift+S"));
	gameMenu->addAction(tr("Load Game"), this, &MainWindow::loadGame, QKeySequence::Open);
	gameMenu->addSeparator();
	gameMenu->addAction(tr("Quick Save"), this, &MainWindow::quickSave, QKeySequence("Ctrl+S"));
	gameMenu->addAction(tr("Quick Load"), this, &MainWindow::quickLoad, QKeySequence("Ctrl+L"));
	gameMenu->addSeparator();
	gameMenu->addAction(tr("Exit"), qApp, &QApplication::quit, QKeySequence::Quit);

	QMenu* helpMenu = menuBar->addMenu(tr("Help"));
	helpMenu->setStyleSheet(menuStyle);
	helpMenu->addAction(tr("About"), this, &MainWindow::showInfo);
}

void MainWindow::createToolbar() {
	QToolBar* toolBar = addToolBar(tr("Tools"));
    toolBar->setMovable(false);
	toolBar->setStyleSheet(
		"QToolBar {"
		"   background: qlineargradient(stop:0 #E0E0E0, stop:1 #C0C0C0);"
		"   border-bottom: 2px solid #A0A0A0;"
        "   padding: 10px 0;"
		"}");

    flags_ = new QLCDNumber(3, this);
	flags_->setSegmentStyle(QLCDNumber::Flat);
    flags_->setFixedSize(120, 60);
	flags_->setStyleSheet(lcdStyle_);

	faceButton_ = new QPushButton(this);
	faceButton_->setIcon(QIcon(":resources/face.png"));
    faceButton_->setFixedSize(90, 90);
    faceButton_->setIconSize(QSize(76, 76));
	faceButton_->setStyleSheet(
		"QPushButton {"
		"   background: qradialgradient(cx:0.5, cy:0.5, radius: 0.7,"
		"       fx:0.5, fy:0.5, stop:0 #F0F0F0, stop:1 #D0D0D0);"
		"   border: 3px outset #909090;"
		"   border-radius: 30px;"
		"}"
		"QPushButton:pressed {"
		"   background: qradialgradient(cx:0.5, cy:0.5, radius: 0.7,"
		"       fx:0.5, fy:0.5, stop:0 #E0E0E0, stop:1 #C0C0C0);"
		"   border-style: inset;"
		"}"
		"QPushButton:hover {"
		"   border: 3px outset #A0A0A0;"
		"}");

	timer_ = new QLCDNumber(3, this);
	timer_->setSegmentStyle(QLCDNumber::Flat);
    timer_->setFixedSize(120, 60);
	timer_->setStyleSheet(lcdStyle_);

	QWidget* centralContainer = new QWidget();
    centralContainer->setFixedWidth(400);
	QHBoxLayout* layout = new QHBoxLayout(centralContainer);
    layout->setContentsMargins(10, 0, 10, 0);
    layout->setSpacing(30);
	layout->addWidget(flags_, 0, Qt::AlignVCenter);
	layout->addWidget(faceButton_, 0, Qt::AlignVCenter);
	layout->addWidget(timer_, 0, Qt::AlignVCenter);

    QWidget* leftSpacer = new QWidget();
    leftSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    QWidget* rightSpacer = new QWidget();
    rightSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    toolBar->addWidget(leftSpacer);
    toolBar->addWidget(centralContainer);
    toolBar->addWidget(rightSpacer);

	connect(faceButton_, &QPushButton::clicked, this, &MainWindow::newGame);
}

void MainWindow::updateUI() {
	const int cols = game_->getWidth();
	const int rows = game_->getHeight();
    for (int x = 0; x < cols; ++x) {
        for (int y = 0; y < rows; ++y) {
			updateButton(x, y);
		}
	}

	int currentRemain = game_->remainFlags();
	flags_->display(currentRemain);

    if (currentRemain != previousRemainFlags_) {
        attemptFlagsExceeded_ = false;
		previousRemainFlags_ = currentRemain;
	}
}

void MainWindow::resetFaceButtonIcon() {
    if (!game_->isGameOver()) {
		faceButton_->setIcon(QIcon(":resources/face.png"));
		faceButton_->setFixedSize(90, 90);
		faceButton_->setIconSize(QSize(76, 76));
	}
}

void MainWindow::createGrid() {
	clearGrid();
	const int cols = game_->getWidth();
	const int rows = game_->getHeight();

	gridLayout_->setSpacing(0);
	gridLayout_->setContentsMargins(0, 0, 0, 0);

	buttons_.resize(cols);
    for (int x = 0; x < cols; ++x) {
		buttons_[x].resize(rows);
        for (int y = 0; y < rows; ++y) {
			QPushButton* btn = new QPushButton(this);
            btn->setMinimumSize(35, 35);
			btn->setProperty("col", x);
			btn->setProperty("row", y);
            btn->setContextMenuPolicy(Qt::CustomContextMenu);

			connect(btn, &QPushButton::clicked, this, &MainWindow::onCellClicked);
			connect(btn, &QPushButton::customContextMenuRequested, this, &MainWindow::onCellRightClicked);

			gridLayout_->addWidget(btn, y, x);
			buttons_[x][y] = btn;
			btn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
		}
	}

    for (int x = 0; x < cols; ++x) {
		gridLayout_->setColumnStretch(x, 1);
	}
    for (int y = 0; y < rows; ++y) {
		gridLayout_->setRowStretch(y, 1);
	}

    QTimer::singleShot(0, this, [this]() {
        updateButtonSizes();
        updateUI();
        });
}

void MainWindow::onCellClicked() {
    if (game_->isGameOver()) {
        return;
    }

    QPushButton* btn = qobject_cast< QPushButton* >(sender());
    if (!btn) {
		return;
    }

    if (awaitingFirstMove_) {
		awaitingFirstMove_ = false;
        if (timeLimitedMode_) {
			secondsElapsed_ = timeLimit_;
			timer_->display(secondsElapsed_);
		}
        gameTimer_->start(1000);
	}

	faceButton_->setIcon(QIcon(":resources/surprised.png"));
	QTimer::singleShot(250, this, &MainWindow::resetFaceButtonIcon);

	int x = btn->property("col").toInt();
	int y = btn->property("row").toInt();
    if (!game_->isValid(x, y)) {
		qWarning() << "Invalid click at:" << x << y;
		return;
	}
	game_->openCell(x, y);
	updateButton(x, y);
}

void MainWindow::onCellRightClicked() {
    if (game_->isGameOver()) {
        return;
    }

	QPushButton* btn = qobject_cast< QPushButton* >(sender());
    if (!btn) {
		return;
    }

	faceButton_->setIcon(QIcon(":resources/winking.png"));
	QTimer::singleShot(250, this, &MainWindow::resetFaceButtonIcon);

	int x = btn->property("col").toInt();
	int y = btn->property("row").toInt();
    if (x < 0 || x >= game_->getWidth() || y < 0 || y >= game_->getHeight()) {
		qWarning() << "Invalid right click at:" << x << y;
		return;
	}
	game_->switchFlag(x, y);
	updateButton(x, y);
}

void MainWindow::newGame() {
	timeLimitedMode_ = false;
	timeLimit_ = 0;
	secondsElapsed_ = 0;
	timer_->display(secondsElapsed_);
	game_->newGame(game_->getWidth(), game_->getHeight(), game_->getMinesCount());
	timeUp_ = false;
	faceButton_->setIcon(QIcon(":resources/face.png"));
	awaitingFirstMove_ = true;
	gameTimer_->stop();
	preGameBlinkTimer_->start(200);
	createGrid();
}

void MainWindow::showSettings() {
	int currentWidth = game_->getWidth();
	int currentHeight = game_->getHeight();
	int currentMines = game_->getMinesCount();

	SettingsDialog dlg(currentWidth, currentHeight, currentMines, this);
    if (dlg.exec() == QDialog::Accepted) {
		int w, h, m;
		bool timeLimited;
		int timeLimit;
		dlg.getValues(w, h, m, timeLimited, timeLimit);
		game_->newGame(w, h, m);
		timeLimitedMode_ = timeLimited;
        timeLimit_ = timeLimit;
		secondsElapsed_ = timeLimitedMode_ ? timeLimit_ : 0;
		timer_->display(secondsElapsed_);
		awaitingFirstMove_ = true;
		gameTimer_->stop();
		preGameBlinkTimer_->start(200);
		createGrid();
	}
}

void MainWindow::saveGame() {
	QString fileName = QFileDialog::getSaveFileName(this, tr("Save Game"), "", "*.msav");
    if (!fileName.isEmpty()) {
		QSettings settings(fileName, QSettings::IniFormat);
		game_->saveState(settings);
		settings.beginGroup("Timer");
		settings.setValue("timeLimitedMode", timeLimitedMode_);
		settings.setValue("timeLimit", timeLimit_);
		settings.setValue("secondsElapsed", secondsElapsed_);
		settings.setValue("awaitingFirstMove", awaitingFirstMove_);
		settings.endGroup();
		statusBar()->showMessage(tr("Game saved successfully"), 5000);
	}
}

void MainWindow::loadGame() {
	QString fileName = QFileDialog::getOpenFileName(this, tr("Load Game"), "", "*.msav");
    if (!fileName.isEmpty()) {
		QSettings settings(fileName, QSettings::IniFormat);
        if (game_->loadState(settings)) {
			settings.beginGroup("Timer");
			timeLimitedMode_ = settings.value("timeLimitedMode", false).toBool();
			timeLimit_ = settings.value("timeLimit", 0).toInt();
			secondsElapsed_ = settings.value("secondsElapsed", 0).toInt();
			awaitingFirstMove_ = settings.value("awaitingFirstMove", true).toBool();
			settings.endGroup();
			timer_->display(secondsElapsed_);
			flags_->display(game_->remainFlags());

            if (!game_->isGameOver() && !awaitingFirstMove_) {
				gameTimer_->start(1000);
			}
            else {
				gameTimer_->stop();
                if (game_->isGameOver()) {
					showCells();
				}
			}

			createGrid();
			QTimer::singleShot(0, this, &MainWindow::updateUI);
			resetFaceButtonIcon();
		}
	}
	statusBar()->showMessage(tr("Game loaded successfully"), 5000);
}

void MainWindow::quickSave() {
    if (!game_->saveGame(quickSaveFile_)) {
		statusBar()->showMessage(tr("Quick save failed!"));
		return;
	}

	QSettings settings("config.ini", QSettings::IniFormat);
	settings.beginGroup("MainWindow");
	settings.setValue("timeLimitedMode", timeLimitedMode_);
	settings.setValue("timeLimit", timeLimit_);
	settings.setValue("secondsElapsed", secondsElapsed_);
	settings.setValue("awaitingFirstMove", awaitingFirstMove_);
	settings.endGroup();
	statusBar()->showMessage(tr("Game quick-saved successfully"), 5000);
}

void MainWindow::quickLoad() {
    if (!QFile::exists(quickSaveFile_)) {
		statusBar()->showMessage(tr("Quick save file not found!"));
		return;
	}
    if (!game_->loadGame(quickSaveFile_)) {
		statusBar()->showMessage(tr("Quick load failed!"));
		return;
	}

	QSettings settings("config.ini", QSettings::IniFormat);
	settings.beginGroup("MainWindow");
	timeLimitedMode_ = settings.value("timeLimitedMode", false).toBool();
	timeLimit_ = settings.value("timeLimit", 0).toInt();
	secondsElapsed_ = settings.value("secondsElapsed", 0).toInt();
	awaitingFirstMove_ = settings.value("awaitingFirstMove", true).toBool();
	settings.endGroup();
	timer_->display(secondsElapsed_);
	flags_->display(game_->remainFlags());

    if (!game_->isGameOver() && !awaitingFirstMove_) {
		gameTimer_->start(1000);
	}
    else {
		gameTimer_->stop();
        if (game_->isGameOver()) {
			showCells();
		}
	}

	createGrid();
	QTimer::singleShot(0, this, &MainWindow::updateUI);
	resetFaceButtonIcon();
	statusBar()->showMessage(tr("Game quick-loaded successfully"), 5000);
}

void MainWindow ::showInfo() {
	QString aboutText =
		"<div style='font-family: \"Segoe UI\", Arial; color: #2c3e50'>"
		"<h1 style='color: #1abc9c; font-weight: bold;'>Minesweeper QT</h1>"
		"<p style='font-size: 16px; line-height: 1.8;'>"
		"<b>Version:</b> 1.0<br>"
		"<b>Developed with:</b> Qt 5.14.2<br>"
		"</p>"
		"</div>";

	QMessageBox aboutBox;
	aboutBox.setWindowTitle(tr("About Minesweeper"));
    aboutBox.setTextFormat(Qt::RichText);
	aboutBox.setText(aboutText);
    aboutBox.setIconPixmap(QPixmap(":resources/mine.png").scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	aboutBox.setStyleSheet(R"(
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
	aboutBox.exec();
}

void MainWindow::showCells() {
	gameTimer_->stop();

	QSettings settings("config.ini", QSettings::IniFormat);
	settings.remove("GameState");
	settings.sync();
	QMessageBox msgBox;
	msgBox.setStyleSheet(R"(
         QMessageBox QPushButton {
            background: #1abc9c;
            color: white;
            padding: 8px 20px;
            border-radius: 4px;
            min-width: 80px;
        }
        QMessageBox QPushButton:hover {
            background: #16a085;
        }
    )");
	msgBox.setWindowTitle(tr("Game Over"));

	QString messageText;
	QString faceIcon;

    if (game_->isGameWin()) {
		messageText = tr(R"(
            <div style='font-size: 22px; color: #34495E; font-weight: bold;'>
                Victory!
            </div>
            <div style='text-align: color: margin-top: 8px;'>
                All mines cleared!
            </div>
        )");
		faceIcon = ":resources/cool.png";
	}
    else {
		messageText = tr(R"(
            <div style='font-size: 22px; text-align: center;   color: #34495E; font-weight: bold;'>
                Game Over
            </div>
            <div style='text-align: center; margin-top: 8px;'>
                Try again!
            </div>
        )");
		faceIcon = ":resources/dead.png";
	}

	msgBox.setText(messageText);
	faceButton_->setIcon(QIcon(faceIcon));
	QPushButton* okButton = msgBox.addButton(QMessageBox::Ok);
	okButton->setText(tr("OK"));
	msgBox.exec();
	timeUp_ = false;
	updateUI();
}

void MainWindow::updateButton(int x, int y) {
    if (x < 0 || x >= buttons_.size() || y < 0 || y >= buttons_[x].size()) {
        return;
    }

	QPushButton* btn = buttons_[x][y];
	const MinesweeperGame::Cell& cell = game_->getGrid()[x][y];
	btn->setText("");
	btn->setIcon(QIcon());

	QString style;
	QString color;
    const int btnSize = qMin(btn->width(), btn->height());
    const int iconSize = btnSize;
    const int fontSize = qBound(12, btnSize / 2, 30);

    if (cell.isOpen_) {
		style = QString("background: #D0D0D0;"
						"border: 1px inset #909090;"
                        "font: bold %1px 'Arial Black';") .arg(fontSize);

        if (cell.neighborMine_ > 0) {
			btn->setText(QString::number(cell.neighborMine_));
            switch (cell.neighborMine_) {
			case 1:
				color = "#0000FF";
				break;
			case 2:
				color = "#008000";
				break;
			case 3:
				color = "#FF0000";
				break;
			case 4:
				color = "#800080";
				break;
			case 5:
				color = "#804000";
				break;
			case 6:
				color = "#008080";
				break;
			case 7:
				color = "#000000";
				break;
			case 8:
				color = "#808080";
				break;
			default:
				color = "black";
			}
		}
		style += QString("color: %1;").arg(color);
	}
    else {
		style = "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #B0B0B0, stop:1 #909090);"
				"border: 2px outset #808080;";
	}

    if (cell.isFlagged_ && !cell.isOpen_) {
		QIcon icon;
        if (game_->isGameOver() && !cell.isMine_) {
			QPixmap flagPixmap(":resources/flag.png");
			QPixmap crossPixmap(":resources/cross.png");
			QPainter painter(&flagPixmap);
			painter.drawPixmap(0, 0, crossPixmap.scaled(flagPixmap.size()));
			icon = QIcon(flagPixmap);
		}
        else {
			icon = QIcon(":resources/flag.png");
		}
		btn->setIcon(icon);
		btn->setIconSize(QSize(iconSize, iconSize));
	}
    else if ((debugMode_ && cell.isMine_) || (game_->isGameOver() && cell.isMine_)) {
		QPixmap minePixmap(":resources/mine.png");
		btn->setIcon(QIcon(minePixmap.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
		btn->setIconSize(QSize(iconSize, iconSize));
	}

    if (game_->lastClick() == QPoint(x, y) && cell.isMine_) {
		btn->setStyleSheet("background-color: red; color: white;");
	}
    else {
		btn->setStyleSheet(style + QString("color: %1;").arg(color));
	}
}

void MainWindow::updateButtonSizes() {
	int cols = game_->getWidth();
	int rows = game_->getHeight();
    if (cols == 0 || rows == 0) {
        return;
    }

	QWidget* central = centralWidget();
	int availableWidth = central->width();
	int availableHeight = central->height();
    float cellWidth = availableWidth / cols;
    float cellHeight = availableHeight / rows;
	int cellSize = qFloor(qMin(cellWidth, cellHeight));
    cellSize = qMax(cellSize, 20);
	int totalWidth = cellSize * cols;
	int totalHeight = cellSize * rows;

	gridLayout_->setContentsMargins(
		(availableWidth - totalWidth) / 2,
		(availableHeight - totalHeight) / 2,
		(availableWidth - totalWidth) / 2,
		(availableHeight - totalHeight) / 2);

    for (int x = 0; x < cols; ++x) {
        for (int y = 0; y < rows; ++y) {
            if (QPushButton* btn = buttons_[x][y]) {
				btn->setFixedSize(cellSize, cellSize);
			}
		}
	}
}
