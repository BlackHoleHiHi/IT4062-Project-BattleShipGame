#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

#include "itemhistory.h"

void MainWindow::setupReplay() {
    replayManager = new ReplayManager();
    replayManager->player1Scene = new QGraphicsScene(this);
    replayManager->player2Scene = new QGraphicsScene(this);

    ui->player1View->setSceneRect(0, 0, BOARD_SIZE * ReplayManager::RECT_SIZE,
                                  BOARD_SIZE * ReplayManager::RECT_SIZE);
    ui->player1View->setScene(replayManager->player1Scene);
    ui->player2View->setSceneRect(0, 0, BOARD_SIZE * ReplayManager::RECT_SIZE,
                                  BOARD_SIZE * ReplayManager::RECT_SIZE);
    ui->player2View->setScene(replayManager->player2Scene);

    connect(replayManager, &ReplayManager::onSetStatus, this, &MainWindow::setReplayStatusText);
    connect(replayManager, &ReplayManager::onShotDone, this, &MainWindow::shotDone);
    connect(ui->btnExit, &QPushButton::clicked, this, [this]() {
        replayManager->count = 0;
        ui->stackedWidget->setCurrentWidget(ui->mainPage);
    });
    connect(ui->btnNext, &QPushButton::clicked, this, [this]() {
        ui->btnNext->setEnabled(false);
        ui->btnPrev->setEnabled(false);
        replayManager->next();
    });
    connect(ui->btnPrev, &QPushButton::clicked, this, [this]() {
        ui->btnNext->setEnabled(false);
        ui->btnPrev->setEnabled(false);
        replayManager->prev();
    });
}

void MainWindow::setReplayStatusText(QString status) { ui->txtReplayStatus->setText(status); }

void MainWindow::itemHistoryClick(Match match) {
    curMatch = match;
    getMoves(match);
}

void MainWindow::updateListWidgetHistory(Match match) {
    auto item = new QListWidgetItem();
    item->setSizeHint(QSize(340, 50));

    auto widget = new ItemHistory(this);
    widget->setData(*item, current, match);

    QObject::connect(widget, &ItemHistory::onClick, this, &MainWindow::itemHistoryClick);

    ui->listWidgetHistory->addItem(item);
    ui->listWidgetHistory->setItemWidget(item, widget);
    ui->listWidgetHistory->update();
    ui->listWidgetHistory->scrollToBottom();
}

void MainWindow::shotDone(int cur, int size) {
    ui->btnPrev->setEnabled(true);
    ui->btnNext->setEnabled(true);
    if (cur == -1) {
        ui->btnPrev->setEnabled(false);
    }
    if (cur == size - 1) {
        ui->btnNext->setEnabled(false);
        if (curMatch.winner == 0) {
            QMessageBox::information(this, "Battleship",
                                     QString(curMatch.player1.username) + " win!");
        } else {
            QMessageBox::information(this, "Battleship",
                                     QString(curMatch.player2.username) + " win!");
        }
    }
}

void MainWindow::showReplayPage(Match match, QList<Move> moves) {
    ui->btnPrev->setEnabled(false);
    if (moves.empty()) {
        ui->btnNext->setEnabled(false);
    } else {
        ui->btnNext->setEnabled(true);
    }

    setReplayStatusText("Ready!!!");

    ui->txtPlayer1->setText(QString(match.player1.username) + "'s board");
    ui->txtPlayer2->setText(QString(match.player2.username) + "'s board");

    replayManager->init(curMatch, moves);
    ui->stackedWidget->setCurrentWidget(ui->replayPage);
}

void MainWindow::getMatches() {
    Request request{};
    request.type = REQUEST_GET_MATCHES;
    request.user = current;
    sendRequest(request);
}

void MainWindow::getMoves(const Match &match) {
    Request request{};
    request.type = REQUEST_GET_MOVES;
    request.user = current;
    request.move.matchID = match.id;
    sendRequest(request);
}

void MainWindow::handleGetMatches(const Response &response, QByteArray &bytes) {
    if (response.status == STATUS_OK) {
        ui->listWidgetHistory->clear();

        size_t size = 0;

        memcpy(&size, bytes.constData(), sizeof(size));
        bytes = bytes.mid(sizeof(size));

        Match match;
        for (size_t i = 0; i < size; i++) {
            memcpy(&match, bytes.constData(), sizeof(match));
            bytes = bytes.mid(sizeof(match));

            updateListWidgetHistory(match);
        }
    } else {
        QMessageBox::critical(this, "Battleship", response.message);
        return;
    }
}

void MainWindow::handleGetMoves(const Response &response, QByteArray &bytes) {
    if (response.status == STATUS_OK) {
        QList<Move> moves;

        size_t size = 0;
        memcpy(&size, bytes.constData(), sizeof(size));
        bytes = bytes.mid(sizeof(size));

        for (size_t i = 0; i < size; i++) {
            Move move;
            memcpy(&move, bytes.constData(), sizeof(move));
            bytes = bytes.mid(sizeof(move));

            moves.append(move);
        }

        for (const Move &move : moves) {
            qDebug() << move.player << move.row << move.col << move.type;
        }

        showReplayPage(curMatch, moves);
    } else {
        QMessageBox::critical(this, "Battleship", response.message);
        return;
    }
}
