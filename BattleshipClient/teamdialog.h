#pragma once
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QTcpSocket>
#include "../common/protocol.h"

class TeamDialog : public QDialog {
    QLabel *roster = new QLabel;
    QLabel *status = new QLabel;
    QTableWidget *boards[2];
    QPushButton *leave = new QPushButton("Cancel search");
    QTcpSocket *connection;
    bool active = false;
    bool myTurn = false;

    void sendRequest(RequestType type, int row = 0, int col = 0) {
        Request request{};
        request.type = type;
        request.move.row = row;
        request.move.col = col;
        connection->write(reinterpret_cast<const char *>(&request), sizeof(request));
    }

  public:
    TeamDialog(QWidget *parent, QTcpSocket *socket) : QDialog(parent), connection(socket) {
        setWindowTitle("BattleShip  *  2 vs 2");
        setWindowModality(Qt::WindowModal);
        auto layout = new QVBoxLayout(this);
        roster->setTextFormat(Qt::PlainText);
        status->setTextFormat(Qt::PlainText);
        layout->addWidget(roster);
        status->setObjectName("teamStatus");
        layout->addWidget(status);
        auto grids = new QHBoxLayout;
        grids->setSpacing(18);
        layout->addLayout(grids);
        for (int i = 0; i < 2; ++i) {
            auto column = new QVBoxLayout;
            grids->addLayout(column);
            column->addWidget(new QLabel(i ? "Enemy waters" : "Our fleet"));
            auto grid = boards[i] = new QTableWidget(BOARD_SIZE, BOARD_SIZE);
            grid->setFocusPolicy(Qt::NoFocus);
            grid->setEditTriggers(QAbstractItemView::NoEditTriggers);
            grid->setSelectionMode(QAbstractItemView::NoSelection);
            grid->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            grid->horizontalHeader()->setMinimumSectionSize(16);
            grid->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            grid->verticalHeader()->setMinimumSectionSize(16);
            grid->verticalHeader()->setFixedWidth(24);
            grid->setMinimumSize(384, 384);
            for (int r = 0; r < BOARD_SIZE; ++r) {
                grid->setVerticalHeaderItem(r, new QTableWidgetItem(QString(QChar('A' + r))));
                for (int c = 0; c < BOARD_SIZE; ++c) {
                    auto item = new QTableWidgetItem;
                    item->setTextAlignment(Qt::AlignCenter);
                    grid->setItem(r, c, item);
                }
            }
            column->addWidget(grid);
        }
        layout->addWidget(new QLabel("Teal = ship     \u2022 = miss     X = hit     |     Leaving "
                                     "a battle forfeits for your team."));
        layout->addWidget(leave);
        connect(boards[1], &QTableWidget::cellClicked, this, [this](int row, int col) {
            if (!myTurn || !boards[1]->item(row, col)->text().isEmpty())
                return;
            myTurn = false;
            sendRequest(REQUEST_TEAM_FIRE, row, col);
        });
        connect(leave, &QPushButton::clicked, this, &QDialog::reject);
        connect(this, &QDialog::finished, this, [this] {
            if (active)
                sendRequest(REQUEST_TEAM_LEAVE);
            active = myTurn = false;
        });
        connect(socket, &QTcpSocket::disconnected, this, [this] {
            active = false;
            reject();
        });
    }

    void join() {
        active = true;
        updateState(TeamState{});
        open();
        sendRequest(REQUEST_TEAM_JOIN);
    }

    void updateState(const TeamState &s) {
        if (!active)
            return;
        QStringList names;
        for (int i = 0; i < 4; ++i)
            names << (i < s.count ? QString::fromUtf8(s.names[i]) + (s.seat == i ? " (you)" : "")
                                  : "...");
        roster->setText(QString("A   %1 + %2      |      B   %3 + %4")
                            .arg(names[0], names[2], names[1], names[3]));
        active = s.winner < 0;
        myTurn = active && s.count == 4 && s.seat == s.turn;
        leave->setText(!active ? "Close" : s.count < 4 ? "Cancel search" : "Forfeit");
        if (s.winner == 2)
            status->setText("Finish your current match first.");
        else if (!active)
            status->setText(s.winner == s.seat % 2 ? "Victory!" : "Defeat");
        else if (s.count < 4)
            status->setText(QString("Waiting for players  %1 / 4").arg(s.count));
        else
            status->setText(myTurn ? "Your turn   |   Choose a target on the right"
                                   : "Turn   |   " + names[s.turn]);
        boards[1]->setCursor(myTurn ? Qt::CrossCursor : Qt::ArrowCursor);
        for (int b = 0; b < 2; ++b)
            for (int k = 0; k < BOARD_SIZE * BOARD_SIZE; ++k) {
                auto item = boards[b]->item(k / BOARD_SIZE, k % BOARD_SIZE);
                int cell = b ? s.target[k] : s.home[k];
                item->setBackground(QColor(cell == CELL_SHIP   ? "#208e91"
                                           : cell == CELL_HIT  ? "#ca5241"
                                           : cell == CELL_MISS ? "#193c57"
                                                               : "#193c57"));
                item->setForeground(Qt::white);
                item->setText(cell == CELL_HIT ? "X" : cell == CELL_MISS ? "\u2022" : "");
            }
    }
};
