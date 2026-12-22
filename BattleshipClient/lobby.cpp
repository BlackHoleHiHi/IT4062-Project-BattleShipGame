#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

#include "itemuser.h"
#include "listrank.h"
#include "teamdialog.h"
#include "botdialog.h"
#include <QApplication>

void MainWindow::setupLobby() {
    connect(ui->btnGetUsers, &QPushButton::clicked, this, [this]() { getUsers(); });
    connect(ui->btnShowRank, &QPushButton::clicked, this, [this]() {
        Request request;
        request.type = REQUEST_GET_RANK;
        request.user = current;
        sendRequest(request);
        qDebug() << "REQUEST_GET_RANK sent";
    });
    connect(ui->btnPlayWithBot, &QPushButton::clicked, this, [this] {
        auto dialog = new BotDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->open();
    });
    teamDialog = new TeamDialog(this, socket);
    connect(ui->btnTeamMatch, &QPushButton::clicked, this, [this]() {
        if (socket && socket->state() == QAbstractSocket::ConnectedState)
            teamDialog->join();
        else
            QMessageBox::warning(this, "2 vs 2", "Reconnect to the server first.");
    });
    connect(ui->btnQuickMatch, &QPushButton::clicked, this, [this]() {
        Request request;
        request.type = REQUEST_QUICK_MATCH;
        request.user = current;
        if (!sendRequest(request))
            return;
        quickmatch = true;
        QMessageBox msg;
        msg.setText("Searching for a match ...");
        QTimer time;
        int cnt = 0;
        QObject::connect(&time, &QTimer::timeout, [this, &msg, &cnt]() {
            if (quickmatch) {
                msg.setText(QString("Searching for a match (%1 s) ...").arg(cnt++));
            } else {
                msg.close();
            }
        });
        time.start(1000);
        int result = msg.exec();
        if (result == QMessageBox::Ok || result == QMessageBox::Cancel) {
            request.type = REQUEST_CANCEL;
            sendRequest(request);
            qDebug() << "REQUEST_CANCEL sent";
        }
    });
}

void MainWindow::challengeClick(User user) {
    Request request{};
    request.type = REQUEST_CHALLENGE;
    request.user = current;
    request.user2 = user;
    sendRequest(request);
}

void MainWindow::notifyChallengeRequest(User user) {
    QMessageBox::StandardButton reply;
    // Local practice does not reserve a server match.
    reply = dynamic_cast<BotDialog *>(QApplication::activeModalWidget())
                ? QMessageBox::No
                : QMessageBox::question(this, "Battleship",
                                        QString(user.username) +
                                            " sent you a challenge!\nDo you like to accept it?",
                                        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::No) {
        qDebug() << "notifyChallengeRequest():" << "No";
    } else {
        qDebug() << "notifyChallengeRequest():" << "Yes";
    }
    Request request;
    request.type = (reply == QMessageBox::Yes ? REQUEST_ACCEPT : REQUEST_DECLINE);
    request.user = current;
    request.user2 = user;
    sendRequest(request);
    qDebug() << (QString(reply == QMessageBox::Yes ? "REQUEST_ACCEPT" : "REQUEST_DECLINE") +
                 " sent");
}

void MainWindow::updateListWidget(User user) {
    auto widget = new ItemUser(this);
    widget->setData(user);

    QObject::connect(widget, &ItemUser::onChallengeClick, this, &MainWindow::challengeClick);

    auto item = new QListWidgetItem();
    item->setSizeHint(QSize(480, 50));

    ui->listWidget->addItem(item);
    ui->listWidget->setItemWidget(item, widget);
    ui->listWidget->update();
}

void MainWindow::getUsers() {
    Request request{};
    request.type = REQUEST_GET_USERS;
    request.user = current;
    sendRequest(request);
}

void MainWindow::handleGetUsers(const Response &response, QByteArray &bytes) {
    if (response.status == STATUS_OK) {
        ui->listWidget->clear();

        size_t size = 0;

        memcpy(&size, bytes.constData(), sizeof(size));
        bytes = bytes.mid(sizeof(size));

        User user;
        for (size_t i = 0; i < size; i++) {
            memcpy(&user, bytes.constData(), sizeof(user));
            bytes = bytes.mid(sizeof(user));

            updateListWidget(user);
        }

        getMatches();
    } else {
        QMessageBox::critical(this, "Battleship", response.message);
        return;
    }
}

void MainWindow::handleOnline(const Response &response, QByteArray &bytes) {
    if (response.status == STATUS_OK) {
        updateListWidget(response.user);
    }

    qDebug() << "handleOnline():"
             << (response.user.username + QString(", ") + QString::number(response.user.elo));
}

void MainWindow::handleOffline(const Response &response, QByteArray &bytes) {
    if (response.status == STATUS_OK) {
        for (int i = 0; i < ui->listWidget->count(); i++) {
            QListWidgetItem *item = ui->listWidget->item(i);
            ItemUser *widget = dynamic_cast<ItemUser *>(ui->listWidget->itemWidget(item));
            if (strcmp(widget->getData().username, response.user.username) == 0) {
                delete ui->listWidget->takeItem(i);
                break;
            }
        }
        ui->listWidget->update();
    }

    qDebug() << "handleOffline():"
             << (response.user.username + QString(", ") + QString::number(response.user.elo));
}

void MainWindow::handleChallenge(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    if (response.user == current) {
        gameManager->init();
        ui->stackedWidget->setCurrentWidget(ui->matchPage);
        ui->btnOk->setVisible(true);
        ui->btnSurrender->setVisible(false);
        ui->matchPage->setEnabled(false);
        ui->txtMe->setText(response.user.username);
        ui->txtEnemy->setText(response.user2.username);
        setStatusText("Waiting for opponent's response request");
    } else {
        notifyChallengeRequest(response.user);
    }
}

void MainWindow::handleAccept(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    if (response.user == current) {
        ui->txtMe->setText(response.user.username);
        ui->txtEnemy->setText(response.user2.username);
    } else {
        ui->txtMe->setText(response.user2.username);
        ui->txtEnemy->setText(response.user.username);
    }

    gameManager->init();
    ui->stackedWidget->setCurrentWidget(ui->matchPage);
    ui->matchPage->setEnabled(true);
    ui->btnOk->setVisible(true);
    ui->btnSurrender->setVisible(false);
    setStatusText("Placing ships");
}

void MainWindow::handleDecline(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    if (!(response.user == current)) {
        ui->stackedWidget->setCurrentWidget(ui->mainPage);
        QMessageBox::information(this, "Battleship",
                                 QString(response.user.username) + " rejects your challenge!");
    }
}

void MainWindow::handleGetRank(const Response &response, QByteArray &bytes) {
    listrank *w = new listrank();
    if (response.status == STATUS_OK) {
        size_t size = 0;

        memcpy(&size, bytes.constData(), sizeof(size));
        bytes = bytes.mid(sizeof(size));

        QTableWidget *table = w->findChild<QTableWidget *>("rank");
        User user;
        for (size_t i = 0; i < size; i++) {
            memcpy(&user, bytes.constData(), sizeof(user));
            bytes = bytes.mid(sizeof(user));
            int rowCount = table->rowCount();
            table->insertRow(rowCount);
            table->setItem(i, 0, new QTableWidgetItem(QString(user.username)));
            table->setItem(i, 1, new QTableWidgetItem(QString::number(user.elo)));
        }
        w->setWindowTitle("Rank");
        w->show();
    }
}

void MainWindow::handleQuickMatch(const Response &response, QByteArray &bytes) {
    if (response.status == STATUS_OK) {
        quickmatch = false;
        ui->stackedWidget->setCurrentWidget(ui->matchPage);
        gameManager->init();
        ui->matchPage->setEnabled(true);
        ui->btnSurrender->setVisible(false);
        ui->btnOk->setVisible(true);
        setStatusText("Placing ships");
    }
}
