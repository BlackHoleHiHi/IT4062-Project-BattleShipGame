#pragma once
#include <QDialog>
#include <QTimer>
#include <array>
#include "../common/protocol.h"

class BoardCell;
class QLabel;
class QPushButton;
class QGraphicsScene;
class QGraphicsView;

class BotDialog : public QDialog {
  public:
    explicit BotDialog(QWidget *parent);

  private:
    enum Phase { Placing, Player, Bot, Finished } phase = Placing;

    static constexpr int cells = BOARD_SIZE * BOARD_SIZE;
    QGraphicsScene *home, *target;
    QGraphicsView *enemyView;
    QLabel *status;
    QPushButton *start;
    QTimer delay;
    std::array<BoardCell *, cells> mine, enemy;
    std::array<bool, cells> fleet{};
    int remaining, botRemaining;

    void reset();
    void begin();
    void placeBotShips();
    int chooseTarget() const;
    void shoot(int index);
};
