#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

#include "itemuser.h"

void MainWindow::setupDuel() {
    connect(ui->btnOk, &QPushButton::clicked, this, [this]() {
        Request request;
        request.type = REQUEST_READY;
        request.user = current;
        for (int i = 0; i < 5; i++) {
            request.rShips[i] = Ship::y_array[i] / GameManager::RECT_SIZE;
            request.cShips[i] = Ship::x_array[i] / GameManager::RECT_SIZE;
            request.oriShips[i] = Ship::orientation_array[i] ? 1 : 0;
            if (request.oriShips[i] == 1) {
                request.cShips[i] = request.cShips[i] - Ship::size_array[i];
            }
        }
        sendRequest(request);
        qDebug() << "REQUEST_READY sent";
    });
    connect(ui->btnSurrender, &QPushButton::clicked, this, [this]() {
        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(this, "Battleship", "Do you want to surrender?",
                                      QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::No) {
            return;
        }

        Request request;
        request.type = REQUEST_SURRENDER;
        request.user = current;
        sendRequest(request);
        qDebug() << "REQUEST_SURRENDER sent";
    });
    connect(ui->chattxt, &QPlainTextEdit::textChanged, this, [this]() {
        QString newText = ui->chattxt->toPlainText();
        if (newText.contains(QChar('\n'))) {
            Request request;
            request.type = REQUEST_CHAT;
            request.user = current;
            const auto message = newText.toUtf8();
            if (message.size() >= int(sizeof request.message.message)) {
                QMessageBox::warning(this, "Battleship", "Message too long");
                return;
            }
            memcpy(request.message.message, message.constData(), message.size());
            sendRequest(request);
            qDebug() << "REQUEST_CHAT sent";
            ui->chattxt->clear();
            ui->listchat->addItem("You: " + QString(newText));
        }
    });

    gameManager = new GameManager();
    gameManager->myScene = new QGraphicsScene(this);
    gameManager->enemyScene = new QGraphicsScene(this);

    ui->myView->setSceneRect(0, 0, BOARD_SIZE * GameManager::RECT_SIZE,
                             BOARD_SIZE * GameManager::RECT_SIZE);
    ui->myView->setScene(gameManager->myScene);
    ui->enemyView->setSceneRect(0, 0, BOARD_SIZE * GameManager::RECT_SIZE,
                                BOARD_SIZE * GameManager::RECT_SIZE);
    ui->enemyView->setScene(gameManager->enemyScene);

    gameManager->init();

    connect(gameManager, &GameManager::onShipPlaced, this, &MainWindow::shipPlaced);
    connect(gameManager, &GameManager::onShot, this, &MainWindow::shot);
    connect(gameManager, &GameManager::onSetStatus, this, &MainWindow::setStatusText);
}

void MainWindow::setStatusText(QString status) { ui->txtStatus->setText(status); }

void MainWindow::shipPlaced() { ui->btnOk->setEnabled(gameManager->allShipsArePlaced()); }

void MainWindow::shot(int row, int col) {
    Request request{};
    request.type = REQUEST_SHOT;
    request.user = current;
    request.move.row = row;
    request.move.col = col;
    sendRequest(request);
}

void MainWindow::handleReady(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    Match match;
    memcpy(&match, bytes.constData(), sizeof(match));
    bytes = bytes.mid(sizeof(match));

    if (match.status1 == 1 && match.status2 == 1) {
        setStatusText("Running...");
        if ((current == match.player1 && match.turn == 0) ||
            (current == match.player2 && match.turn == 1)) {
            gameManager->myTurn = true;
        } else {
            gameManager->myTurn = false;
        }
        gameManager->clearShips();
        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                if (current == match.player1 && match.board1[r][c] == CELL_SHIP) {
                    gameManager->myBoard[r][c]->type = CELL_SHIP;
                }
                if (current == match.player2 && match.board2[r][c] == CELL_SHIP) {
                    gameManager->myBoard[r][c]->type = CELL_SHIP;
                }
            }
        }
        if (gameManager->myTurn) {
            setStatusText("Your turn!");
        } else {
            setStatusText("Opponent's turn!");
        }

        gameManager->isRunning = true;
        gameManager->myScene->update();
        ui->matchPage->setEnabled(true);
        ui->btnOk->setVisible(false);
        ui->btnSurrender->setVisible(true);
    } else if (response.user == current) {
        setStatusText("Waiting opponent...");
        ui->matchPage->setEnabled(false);
    }
}

void MainWindow::handleShot(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    Move move;
    memcpy(&move, bytes.constData(), sizeof(move));
    bytes = bytes.mid(sizeof(move));

    qDebug() << "handleShot():" << move.type;

    if (response.user == current) {
        gameManager->myShotDone(move.type);
    } else {
        gameManager->enemyShot(move.row, move.col, move.type);
    }
}

void MainWindow::handleGameOver(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    Match match;
    memcpy(&match, bytes.constData(), sizeof(match));
    bytes = bytes.mid(sizeof(match));

    if ((current == match.player1 && match.winner == 0) ||
        (current == match.player2 && match.winner == 1)) {
        QMessageBox::information(this, "Battleship", "You win!");
    } else {
        QMessageBox::information(this, "Battleship", "You lose!");
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Battleship", "Do you want to play again with" + QString(match.player2.username),
            QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            challengeClick(match.player2);
            ui->stackedWidget->setCurrentWidget(ui->matchPage);
            gameManager->init();
        }
    }

    gameManager->isRunning = false;
    gameManager->clear();

    ui->stackedWidget->setCurrentWidget(ui->mainPage);

    updateListWidgetHistory(match);
}

void MainWindow::handleQuit(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    Match match;
    memcpy(&match, bytes.constData(), sizeof(match));
    bytes = bytes.mid(sizeof(match));

    if (gameManager->isRunning) {
        QMessageBox::information(this, "Battleship", "Opponents quit. You win!");
        updateListWidgetHistory(match);
    } else {
        QMessageBox::information(this, "Battleship", "Opponents quit!");
    }

    gameManager->isRunning = false;
    gameManager->clear();

    ui->stackedWidget->setCurrentWidget(ui->mainPage);

    for (int i = 0; i < ui->listWidget->count(); i++) {
        QListWidgetItem *item = ui->listWidget->item(i);
        ItemUser *widget = dynamic_cast<ItemUser *>(ui->listWidget->itemWidget(item));
        if (strcmp(widget->getData().username, response.user2.username) == 0) {
            delete ui->listWidget->takeItem(i);
            break;
        }
    }
    ui->listWidget->update();
}

void MainWindow::handleSurrender(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    Match match;
    memcpy(&match, bytes.constData(), sizeof(match));
    bytes = bytes.mid(sizeof(match));

    if (gameManager->isRunning && response.user2 == current) {
        QMessageBox::information(this, "Battleship", "Opponents surrender. You win!");
    }

    gameManager->isRunning = false;
    gameManager->clear();

    ui->stackedWidget->setCurrentWidget(ui->mainPage);

    updateListWidgetHistory(match);
}

void MainWindow::handleChat(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }
    Message message;
    memcpy(&message, bytes.constData(), sizeof(message));
    bytes = bytes.mid(sizeof(message));
    ui->listchat->addItem(QString(message.message));
}
