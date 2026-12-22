#include "botdialog.h"
#include "gamemanager.h"
#include <QGraphicsView>
#include <QLabel>
#include <QPushButton>
#include <QRandomGenerator>
#include <QVBoxLayout>
#include <QVector>

namespace {
constexpr int tile = GameManager::RECT_SIZE;
constexpr int side = BOARD_SIZE * tile;
} // namespace

BotDialog::BotDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("BattleShip - Play with bot");
    auto layout = new QVBoxLayout(this);
    status = new QLabel;
    layout->addWidget(status);
    auto boards = new QHBoxLayout;
    layout->addLayout(boards);
    auto addBoard = [&](QString title, QGraphicsScene *scene) {
        auto column = new QVBoxLayout;
        boards->addLayout(column);
        column->addWidget(new QLabel(title));
        auto view = new QGraphicsView(scene);
        view->setMinimumSize(side + 24, side + 24);
        column->addWidget(view);
        return view;
    };
    home = new QGraphicsScene(0, 0, side, side, this);
    target = new QGraphicsScene(0, 0, side, side, this);
    addBoard("Your fleet", home);
    enemyView = addBoard("Bot waters", target);
    auto buttons = new QHBoxLayout;
    layout->addLayout(buttons);
    start = new QPushButton;
    auto leave = new QPushButton("Back to lobby");
    buttons->addWidget(start);
    buttons->addWidget(leave);
    connect(leave, &QPushButton::clicked, this, &QDialog::reject);
    connect(start, &QPushButton::clicked, this, [this] {
        if (phase == Finished)
            reset();
        else if (phase == Placing)
            begin();
    });
    delay.setSingleShot(true);
    delay.setInterval(650);
    connect(&delay, &QTimer::timeout, this, [this] {
        if (phase == Bot)
            shoot(chooseTarget());
    });
    reset();
}

void BotDialog::reset() {
    delay.stop();
    phase = Placing;
    home->clear();
    target->clear();
    for (int i = 0; i < cells; ++i) {
        mine[i] = new BoardCell(home, i / BOARD_SIZE, i % BOARD_SIZE, tile);
        enemy[i] = new BoardCell(target, i / BOARD_SIZE, i % BOARD_SIZE, tile);
        connect(enemy[i], &BoardCell::clicked, this, [this, i] {
            if (phase == Player)
                shoot(i);
        });
    }
    for (int i = 0; i < 5; ++i)
        home->addItem(new Ship(home, i));
    enemyView->setInteractive(false);
    status->setText("Drag ships to move them. Double-click to rotate. A hit earns another shot.");
    start->setText("Start battle");
    start->show();
}

void BotDialog::begin() {
    std::array<bool, cells> occupied{};
    remaining = 0;
    for (int i = 0; i < 5; ++i) {
        bool horizontal = Ship::orientation_array[i];
        int col = Ship::x_array[i] / tile - (horizontal ? Ship::size_array[i] : 0);
        int row = Ship::y_array[i] / tile;
        for (int j = 0; j < Ship::size_array[i]; ++j) {
            int r = row + (horizontal ? 0 : j), c = col + (horizontal ? j : 0);
            if (r < 0 || c < 0 || r >= BOARD_SIZE || c >= BOARD_SIZE ||
                occupied[r * BOARD_SIZE + c]) {
                status->setText("Keep all five ships on the board without overlapping.");
                return;
            }
            occupied[r * BOARD_SIZE + c] = true;
            ++remaining;
        }
    }
    for (auto item : home->items())
        if (auto ship = dynamic_cast<Ship *>(item))
            delete ship;
    for (int i = 0; i < cells; ++i)
        if (occupied[i])
            mine[i]->type = CELL_SHIP;
    home->update();
    botRemaining = remaining;
    placeBotShips();
    phase = Player;
    start->hide();
    enemyView->setInteractive(true);
    status->setText("Your turn! Choose a target on the right.");
}

void BotDialog::placeBotShips() {
    fleet.fill(false);
    auto rng = QRandomGenerator::global();
    for (int i = 4; i >= 0; --i) {
        int length = Ship::size_array[i];
        while (true) {
            bool horizontal = rng->bounded(2);
            int step = horizontal ? 1 : BOARD_SIZE;
            int along = rng->bounded(BOARD_SIZE - length + 1);
            int line = rng->bounded(BOARD_SIZE);
            int pos = horizontal ? line * BOARD_SIZE + along : along * BOARD_SIZE + line;
            int j = 0;
            while (j < length && !fleet[pos + j * step])
                ++j;
            if (j != length)
                continue;
            for (j = 0; j < length; ++j)
                fleet[pos + j * step] = true;
            break;
        }
    }
}

int BotDialog::chooseTarget() const {
    QVector<int> open, adjacent;
    for (int i = 0; i < cells; ++i) {
        if (!mine[i]->isEnabled())
            continue;
        open.append(i);
        if ((i % BOARD_SIZE && mine[i - 1]->type == CELL_HIT) ||
            (i % BOARD_SIZE < BOARD_SIZE - 1 && mine[i + 1]->type == CELL_HIT) ||
            (i >= BOARD_SIZE && mine[i - BOARD_SIZE]->type == CELL_HIT) ||
            (i + BOARD_SIZE < cells && mine[i + BOARD_SIZE]->type == CELL_HIT))
            adjacent.append(i);
    }
    const auto &choices = adjacent.isEmpty() ? open : adjacent;
    return choices.at(QRandomGenerator::global()->bounded(choices.size()));
}

void BotDialog::shoot(int index) {
    bool player = phase == Player;
    auto cell = player ? enemy[index] : mine[index];
    if (!cell->isEnabled())
        return;
    bool hit = player ? fleet[index] : cell->type == CELL_SHIP;
    cell->onReceiveShot(hit ? CELL_HIT : CELL_MISS);
    int &left = player ? botRemaining : remaining;
    if (hit && --left == 0) {
        phase = Finished;
        enemyView->setInteractive(false);
        status->setText(player ? "Victory! You sank the bot's fleet."
                               : "Defeat! The bot sank your fleet.");
        start->setText("Play again");
        start->show();
        return;
    }
    if (!hit)
        phase = player ? Bot : Player;
    enemyView->setInteractive(phase == Player);
    if (phase == Bot) {
        status->setText(hit ? "Bot hit! Bot shoots again." : "Miss! Bot's turn.");
        delay.start();
    } else {
        status->setText(hit ? "Hit! Shoot again." : "Bot missed! Your turn.");
    }
}
