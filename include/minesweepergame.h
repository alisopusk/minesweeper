#ifndef MINESWEEPERGAME_H
#define MINESWEEPERGAME_H

#include <QObject>
#include <QPoint>
#include <QSettings>
#include <QVector>

const int MIN_SIZE = 3;
const int MAX_SIZE = 50;
const int MIN_MINES = 1;

class MinesweeperGame : public QObject {
	Q_OBJECT

  public:
    struct Cell {
		bool isMine_ = false;
		bool isFlagged_ = false;
		bool isOpen_ = false;
		int neighborMine_ = 0;
		Cell() : isMine_(false), isFlagged_(false), isOpen_(false), neighborMine_(0) {}
	};

	explicit MinesweeperGame(QObject* parent = nullptr);
	void setDebugMode(bool debug);
    bool isDebugMode() const;
	bool isFirstMove() const;
	bool isValid(int x, int y) const;
	void openCell(int x, int y);
    void switchFlag(int x, int y);
	void newGame(int width, int height, int mines);
	bool saveGame(const QString& fileName) const;
	void saveState(QSettings& settings) const;
	bool loadGame(const QString& fileName);
	bool loadState(QSettings& settings);
    void calculateNeighborsMines();
	int getWidth() const;
	int getHeight() const;
	int getMinesCount() const;
	bool isGameOver() const;
	bool isGameWin() const;
	int remainFlags() const;
    const QVector<QVector<Cell>>& getGrid() const;
    QVector<QVector<Cell>>& getGrid();
	QPoint lastClick() const;

  public slots:
    void triggerGameOverDueToTime();

  signals:
	void gridChanged();
	void gameOver(bool win);

  private:
	bool debugMode_ = false;
    QVector<QVector<Cell>> grid_;
	int minesCount_;
	int setFlags_;
	bool gameOver_;
	bool firstMove_;
	QPoint lastClickPos_;
	void quickSave();
	bool quickLoad();
	void generateMines(int clickedX, int clickedY);
	bool openEmptyCells(int x, int y);
};

#endif	  // MINESWEEPERGAME_H
