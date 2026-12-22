#include "gamemanager.h"

#include <QDebug>
#include <QPen>
#include <QBrush>

GameManager::GameManager() {
    myTurn = true;
    shotAnimation = new Blast(0, 0);
    timer = new QTimer(this);
    connect(timer, SIGNAL(timeout()), this, SLOT(advance()));
    timer->start(500 / 20);
}

GameManager::~GameManager() {}

void GameManager::init() {
    isRunning = false;
    count = 0;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            myBoard[r][c] = new BoardCell(myScene, r, c, RECT_SIZE);
            enemyBoard[r][c] = new BoardCell(enemyScene, r, c, RECT_SIZE);
            connect(enemyBoard[r][c], &BoardCell::clicked, this, &GameManager::onCellClicked);
        }
    }

    for (int i = 0; i < 5; i++) {
        ships[i] = new Ship(myScene, i);
        myScene->addItem(ships[i]);
        connect(ships[i], &Ship::onShipPlaced, this, &GameManager::shipPlaced);
    }
}

void GameManager::clear() {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            delete myBoard[r][c];
            delete enemyBoard[r][c];
        }
    }
}

void GameManager::clearShips() {
    for (int i = 0; i < 5; i++) {
        myScene->removeItem(ships[i]);
        delete ships[i];
    }
}

void GameManager::onCellClicked(int row, int col) {
    qDebug() << "onCellClicked():" << row << col << count << myTurn;

    if (count > 0 || !myTurn) {
        return;
    }

    curRow = row;
    curCol = col;
    isShooting = true;
    count = 30;
    shotAnimation->blastframe = 0;
    shotAnimation->incre = true;
    shotAnimation->setPos(col * RECT_SIZE + (RECT_SIZE / 2), row * RECT_SIZE + (RECT_SIZE / 2));
    enemyScene->addItem(shotAnimation);

    emit onShot(row, col);
}

void GameManager::advance() {
    if (count > 0 && isRunning) {
        if (myTurn) {
            --count;
            shotAnimation->advance();
            if (count == 0) {
                if (isShooting) {
                    count = 30;
                    return;
                }

                if (type == CELL_MISS)
                    myTurn = !myTurn;
                enemyScene->removeItem(shotAnimation);
                enemyScene->update();
                enemyBoard[curRow][curCol]->onReceiveShot(type);
                emit onSetStatus(myTurn ? "Hit! Shoot again!" : "Opponent's turn!");
            }
        } else {
            --count;
            shotAnimation->advance();
            if (count == 0) {
                if (type == CELL_MISS)
                    myTurn = !myTurn;
                myScene->removeItem(shotAnimation);
                myScene->update();
                myBoard[curRow][curCol]->onReceiveShot(type);
                emit onSetStatus(myTurn ? "Your turn!" : "Opponent hit! Opponent shoots again!");
            }
        }
    }
}

void GameManager::myShotDone(CellType type) {
    this->type = type;
    isShooting = false;
}

void GameManager::enemyShot(int row, int col, CellType type) {
    this->type = type;
    curRow = row;
    curCol = col;
    myTurn = false;
    count = 30;
    shotAnimation->blastframe = 0;
    shotAnimation->incre = true;
    shotAnimation->setPos(col * RECT_SIZE + (RECT_SIZE / 2), row * RECT_SIZE + (RECT_SIZE / 2));
    myScene->addItem(shotAnimation);
}

bool GameManager::allShipsArePlaced() {
    for (int i = 0; i < 5; ++i) {
        for (int j = i + 1; j < 5; ++j) {
            if (ships[i]->sceneBoundingRect().intersects(ships[j]->sceneBoundingRect()))
                return false;
        }
    }
    return true;
}

void GameManager::shipPlaced() { emit onShipPlaced(); }
