#include "minesweepergame.h"

#include <QDataStream>
#include <QDebug>
#include <QFile>
#include <QMessageBox>
#include <QQueue>
#include <QRandomGenerator>

MinesweeperGame::MinesweeperGame(QObject* parent) : QObject(parent), minesCount_(0), setFlags_(0), gameOver_(false), firstMove_(true) {}

void MinesweeperGame::setDebugMode(bool debug) {
	debugMode_ = debug;
	emit gridChanged();
}

bool MinesweeperGame::isValid(int x, int y) const {
	return !grid_.isEmpty() && x >= 0 && x < grid_.size() && y >= 0 && y < grid_[0].size();
}

int MinesweeperGame::getWidth() const {
	return grid_.size();
}

int MinesweeperGame::getHeight() const {
	return grid_.isEmpty() ? 0 : grid_[0].size();
}

int MinesweeperGame::getMinesCount() const {
	return minesCount_;
}

bool MinesweeperGame::isGameOver() const {
	return gameOver_;
}

bool MinesweeperGame::isGameWin() const {
    for (int i = 0; i < grid_.size(); ++i) {
		const QVector< Cell >& row = grid_[i];
        for (int j = 0; j < row.size(); ++j) {
			const Cell& cell = row[j];
            if (!cell.isMine_ && !cell.isOpen_) {
                return false;
            }
		}
	}
	return true;
}

bool MinesweeperGame::isFirstMove() const {
	return firstMove_;
}

bool MinesweeperGame::isDebugMode() const {
    return debugMode_;
}

int MinesweeperGame::remainFlags() const {
	return minesCount_ - setFlags_;
}

const QVector<QVector<MinesweeperGame::Cell>>& MinesweeperGame::getGrid() const {
	return grid_;
}

QVector<QVector<MinesweeperGame::Cell>>& MinesweeperGame::getGrid() {
    return grid_;
}

QPoint MinesweeperGame::lastClick() const {
	return lastClickPos_;
}

void MinesweeperGame::newGame(int width, int height, int mines) {
	const int MIN_SIZE = 3;
	const int MIN_MINES = 1;
	width = qMax(MIN_SIZE, width);
	height = qMax(MIN_SIZE, height);
	mines = qBound(MIN_MINES, mines, width * height - 1);

	grid_ = QVector<QVector<Cell>>(width, QVector<Cell>(height));
	minesCount_ = mines;
	setFlags_ = 0;
	gameOver_ = false;
	firstMove_ = true;
	lastClickPos_ = { -1, -1 };

    emit gridChanged();
}

void MinesweeperGame::openCell(int x, int y) {
    if (!isValid(x, y) || gameOver_) {
		return;
    }

    if (firstMove_) {
		generateMines(x, y);
		calculateNeighborsMines();
		firstMove_ = false;
	}

	Cell& cell = grid_[x][y];
    if (cell.isOpen_ || cell.isFlagged_) {
		return;
	}
	lastClickPos_ = { x, y };

    if (cell.isMine_) {
		gameOver_ = true;
		emit gameOver(false);
		emit gridChanged();
		return;
	}

    if (cell.neighborMine_ == 0) {
		openEmptyCells(x, y);
	}
    else {
		cell.isOpen_ = true;
	}

    if (isGameWin()) {
		gameOver_ = true;
		emit gameOver(true);
	}

	emit gridChanged();
}

void MinesweeperGame::switchFlag(int x, int y) {
    if (!isValid(x, y) || isGameOver()) {
        return;
    }

    Cell& cell = grid_[x][y];
    if (!cell.isOpen_) {
        cell.isFlagged_ = !cell.isFlagged_;
        if (cell.isFlagged_) {
            setFlags_++;
        }
        else {
            setFlags_--;
        }

        emit gridChanged();
    }
}

void MinesweeperGame::generateMines(int clickedX, int clickedY){
    QVector<QPoint> availableCells;
	const int w = getWidth();
	const int h = getHeight();
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            if (x != clickedX || y != clickedY)	 {
				availableCells.append({ x, y });
			}
		}
	}

	QRandomGenerator* rand = QRandomGenerator::global();
    for (int i = availableCells.size() - 1; i > 0; --i) {
		int j = rand->bounded(i + 1);
		qSwap(availableCells[i], availableCells[j]);
	}
    for (int i = 0; i < minesCount_ && i < availableCells.size(); ++i) {
		grid_[availableCells[i].x()][availableCells[i].y()].isMine_ = true;
	}
}

void MinesweeperGame::calculateNeighborsMines() {
	const int w = getWidth();
	const int h = getHeight();
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            if (grid_[x][y].isMine_) {
                continue;
            }
			int count = 0;
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dy = -1; dy <= 1; ++dy) {
                    if (dx == 0 && dy == 0) {
                        continue;
                    }
                    if (isValid(x + dx, y + dy) && grid_[x + dx][y + dy].isMine_) {
						count++;
					}
				}
			}
			grid_[x][y].neighborMine_ = count;
		}
	}
}

bool MinesweeperGame::openEmptyCells(int x, int y) {
	QQueue< QPoint > queue;
	queue.enqueue({ x, y });
	bool changed = false;

    while (!queue.isEmpty()) {
		QPoint p = queue.dequeue();
        if (!isValid(p.x(), p.y())) {
            continue;
        }

		Cell& cell = grid_[p.x()][p.y()];
        if (cell.isFlagged_) {
			cell.isFlagged_ = false;
			setFlags_--;
			changed = true;
		}

        if (cell.isOpen_ || cell.isMine_) {
            continue;
        }

		cell.isOpen_ = true;
		changed = true;

        if (cell.neighborMine_ == 0) {
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dy = -1; dy <= 1; ++dy) {
                    if (dx != 0 || dy != 0) {
						queue.enqueue({ p.x() + dx, p.y() + dy });
					}
				}
			}
		}
	}

    if (changed) {
		emit gridChanged();
	}
	return changed;
}

void MinesweeperGame::triggerGameOverDueToTime() {
    if (!gameOver_) {
		gameOver_ = true;
		emit gameOver(false);
		emit gridChanged();
	}
}

bool MinesweeperGame::saveGame(const QString& fileName) const {
	QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
		qWarning() << "Save failed:" << file.errorString();
		return false;
	}

	QDataStream out(&file);
	out.setVersion(QDataStream::Qt_5_12);
	const int w = getWidth();
	const int h = getHeight();
	out << w << h << minesCount_ << setFlags_ << gameOver_ << firstMove_ << lastClickPos_;

    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
			const Cell& cell = grid_[x][y];
			out << cell.isMine_ << cell.isFlagged_ << cell.isOpen_ << cell.neighborMine_;
		}
	}

	return true;
}

bool MinesweeperGame::loadGame(const QString& fileName) {
	QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
		qWarning() << "Load failed:" << file.errorString();
		return false;
	}

	QDataStream in(&file);
	in.setVersion(QDataStream::Qt_5_12);

	int w, h;
	in >> w >> h >> minesCount_ >> setFlags_;
    if (w < MIN_SIZE || w > MAX_SIZE || h < MIN_SIZE || h > MAX_SIZE || minesCount_ < MIN_MINES || minesCount_ > w * h - 1) {
		qWarning() << "Invalid game parameters!";
		return false;
	}

    grid_ = QVector<QVector<Cell>>(w, QVector<Cell>(h));
	in >> gameOver_ >> firstMove_ >> lastClickPos_;

    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
			in >> grid_[x][y].isMine_ >> grid_[x][y].isFlagged_ >> grid_[x][y].isOpen_ >> grid_[x][y].neighborMine_;
		}
	}

    if (in.status() != QDataStream::Ok) {
		qWarning() << "Invalid save file!";
		return false;
	}

	emit gridChanged();
	return true;
}

void MinesweeperGame::saveState(QSettings& settings) const {
	settings.beginGroup("GameState");
	settings.setValue("width", getWidth());
	settings.setValue("height", getHeight());
	settings.setValue("mines", minesCount_);
	settings.setValue("flags", setFlags_);
	settings.setValue("gameOver", gameOver_);
	settings.setValue("firstMove", firstMove_);
	settings.setValue("lastClickPos", lastClick());
	settings.beginWriteArray("cells", getWidth() * getHeight());

	int index = 0;
    for (int x = 0; x < getWidth(); ++x) {
        for (int y = 0; y < getHeight(); ++y) {
            settings.setArrayIndex(index++);
			const Cell& cell = grid_[x][y];
			settings.setValue("isMine", cell.isMine_);
			settings.setValue("isFlagged", cell.isFlagged_);
			settings.setValue("isOpen", cell.isOpen_);
			settings.setValue("neighbors", cell.neighborMine_);
		}
	}
	settings.endArray();
	settings.endGroup();
}

bool MinesweeperGame::loadState(QSettings& settings) {
	settings.beginGroup("GameState");

	const int w = settings.value("width").toInt();
	const int h = settings.value("height").toInt();
	const int mines = settings.value("mines").toInt();
	const int flags = settings.value("flags").toInt();

    if (w < MIN_SIZE || w > MAX_SIZE || h < MIN_SIZE || h > MAX_SIZE || mines < MIN_MINES || mines > w * h - 1) {
		settings.endGroup();
		return false;
	}

	grid_.resize(w);
    for (int i = 0; i < grid_.size(); ++i) {
		grid_[i].resize(h);
	}

	minesCount_ = mines;
	setFlags_ = flags;
	gameOver_ = settings.value("gameOver").toBool();
	firstMove_ = settings.value("firstMove").toBool();
	lastClickPos_ = settings.value("lastClickPos").toPoint();
	const int size = settings.beginReadArray("cells");
    for (int i = 0; i < size; ++i) {
        settings.setArrayIndex(i);
		const int x = i / h;
		const int y = i % h;

        if (x >= w || y >= h) {
            continue;
        }

		grid_[x][y].isMine_ = settings.value("isMine").toBool();
		grid_[x][y].isFlagged_ = settings.value("isFlagged").toBool();
		grid_[x][y].isOpen_ = settings.value("isOpen").toBool();
		grid_[x][y].neighborMine_ = settings.value("neighbors").toInt();
	}
	settings.endArray();
	settings.endGroup();

	emit gridChanged();
	return true;
}

void MinesweeperGame::quickSave() {
    saveGame("quicksave.msav");
}

bool MinesweeperGame::quickLoad() {
    return loadGame("quicksave.msav");
}
