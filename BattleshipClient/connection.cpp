#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

#include "teamdialog.h"
#include <QHostAddress>
#include <climits>

void MainWindow::setupConnection() {
    socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onSocketDisconnected);
    connect(socket, &QAbstractSocket::errorOccurred, this, &MainWindow::onErrorOccurred);
    socket->connectToHost(QHostAddress::LocalHost, GAME_PORT);
    if (socket->waitForConnected()) {
        qDebug() << "Connected to Server";
    } else {
        QMessageBox::critical(
            this, "QTcpClient",
            QString("The following error occurred: %1.").arg(socket->errorString()));
        exit(EXIT_FAILURE);
    }
}

void MainWindow::onReadyRead() {
    buffer.append(socket->readAll());
    // Consume complete TCP frames. Keep a partial header or payload for the next signal.
    while (buffer.size() >= int(sizeof(size_t))) {
        size_t length;
        memcpy(&length, buffer.constData(), sizeof(length));
        if (length < sizeof(length) + sizeof(Response) || length > size_t(INT_MAX)) {
            socket->abort();
            return;
        }
        if (size_t(buffer.size()) < length)
            return;
        QByteArray frame = buffer.mid(sizeof(length), length - sizeof(length));
        buffer.remove(0, int(length));
        handleResponse(frame);
    }
}

void MainWindow::onSocketDisconnected() {
    socket->deleteLater();
    socket = nullptr;
    qDebug() << "Disconnected";
}

void MainWindow::onErrorOccurred(QAbstractSocket::SocketError error) {
    switch (error) {
    case QAbstractSocket::RemoteHostClosedError:
        break;

    case QAbstractSocket::HostNotFoundError:
        QMessageBox::information(
            this, "Battleship",
            "The host was not found. Please check the host name and port settings.");
        break;

    case QAbstractSocket::ConnectionRefusedError:
        QMessageBox::information(
            this, "Battleship",
            "The connection was refused by the peer. Make sure QTCPServer is running, and check "
            "that the host name and port settings are correct.");
        break;

    default:
        QMessageBox::information(
            this, "Battleship",
            QString("The following error occurred: %1.").arg(socket->errorString()));
        break;
    }
}

void MainWindow::handleResponse(QByteArray &bytes) {
    Response response;
    std::memcpy(&response, bytes.constData(), sizeof(response));
    bytes = bytes.mid(sizeof(response));

    switch (response.type) {
    case REQUEST_TEAM_JOIN: {
        TeamState state;
        memcpy(&state, bytes.constData(), sizeof(state));
        bytes.remove(0, sizeof(state));
        teamDialog->updateState(state);
        break;
    }
    case REQUEST_SIGN_IN:
        handleSignIn(response, bytes);
        break;

    case REQUEST_SIGN_UP:
        handleSignUp(response, bytes);
        break;

    case REQUEST_SIGN_OUT:
        handleSignOut(response, bytes);
        break;

    case REQUEST_GET_USERS:
        handleGetUsers(response, bytes);
        break;

    case REQUEST_GET_MATCHES:
        handleGetMatches(response, bytes);
        break;

    case REQUEST_GET_MOVES:
        handleGetMoves(response, bytes);
        break;

    case REQUEST_ONLINE:
        handleOnline(response, bytes);
        break;

    case REQUEST_OFFLINE:
        handleOffline(response, bytes);
        break;

    case REQUEST_CHALLENGE:
        handleChallenge(response, bytes);
        break;

    case REQUEST_ACCEPT:
        handleAccept(response, bytes);
        break;

    case REQUEST_DECLINE:
        handleDecline(response, bytes);
        break;

    case REQUEST_READY:
        handleReady(response, bytes);
        break;

    case REQUEST_SHOT:
        handleShot(response, bytes);
        break;

    case REQUEST_GAME_OVER:
        handleGameOver(response, bytes);
        break;

    case REQUEST_QUIT:
        handleQuit(response, bytes);
        break;

    case REQUEST_SURRENDER:
        handleSurrender(response, bytes);
        break;

    case REQUEST_GET_RANK:
        handleGetRank(response, bytes);
        break;

    case REQUEST_CHAT:
        handleChat(response, bytes);
        break;

    case REQUEST_QUICK_MATCH:
        handleQuickMatch(response, bytes);
        break;

    default:
        break;
    }
}

bool MainWindow::sendRequest(const Request &request) {
    if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
        QMessageBox::warning(this, "Battleship", "Not connected");
        return false;
    }
    return socket->write(reinterpret_cast<const char *>(&request), sizeof request) ==
           sizeof request;
}
