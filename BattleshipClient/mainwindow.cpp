#include "mainwindow.h"

#include "ui_mainwindow.h"



#include <QMessageBox>

#include <QTableWidget>

#include <QPlainTextEdit>

#include <QTimer>

#include <QHostAddress>



#include <cstring>







MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) , ui(new Ui::MainWindow) {

    ui->setupUi(this);

    ui->stackedWidget->setCurrentWidget(ui->loginPage);



    setWindowFlags(Qt::Window | Qt::MSWindowsFixedSizeDialogHint);



    socket = new QTcpSocket(this);

    connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);

    connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onSocketDisconnected);

    connect(socket, &QAbstractSocket::errorOccurred, this, &MainWindow::onErrorOccurred);

    socket->connectToHost(QHostAddress::LocalHost, 7200);

    if (socket->waitForConnected()) {

        qDebug() << "Connected to Server";

    } else {

        QMessageBox::critical(this, "QTcpClient", QString("The following error occurred: %1.").arg(socket->errorString()));

        exit(EXIT_FAILURE);

    }



    connect(ui->btnSignIn, &QPushButton::clicked, this, [this]() {

        if(socket) {

            if(socket->isOpen()) {

                QString username = ui->edtUsername->text();

                QString password = ui->edtPassword->text();

                if (username.isEmpty() || password.isEmpty()) {

                    QMessageBox::warning(this, "Battleship", "Please fill all required fields");

                    return;

                }



                Request request;

                request.type = REQUEST_SIGN_IN;

                strcpy(request.user.username, username.toStdString().c_str());

                strcpy(request.user.password, password.toStdString().c_str());

                socket->write(reinterpret_cast<const char*>(&request), sizeof(request));

                qDebug() << "REQUEST_SIGN_IN sent";

            } else {

                QMessageBox::critical(this, "Battleship", "Socket doesn't seem to be opened");

                MainWindow::close();

            }

        } else {

            QMessageBox::critical(this, "Battleship", "Not connected");

            MainWindow::close();

        }

    });

    connect(ui->btnSignUp, &QPushButton::clicked, this, [this]() {

        if(socket) {

            if(socket->isOpen()) {

                QString username = ui->edtUsername->text();

                QString password = ui->edtPassword->text();

                if (username.isEmpty() || password.isEmpty()) {

                    QMessageBox::warning(this, "Battleship", "Please fill all required fields");

                    return;

                }



                Request request;

                request.type = REQUEST_SIGN_UP;

                strcpy(request.user.username, username.toStdString().c_str());

                strcpy(request.user.password, password.toStdString().c_str());

                socket->write(reinterpret_cast<const char*>(&request), sizeof(request));

                qDebug() << "REQUEST_SIGN_UP sent";

            } else {

                QMessageBox::critical(this, "Battleship", "Socket doesn't seem to be opened");

                MainWindow::close();

            }

        } else {

            QMessageBox::critical(this, "Battleship", "Not connected");

            MainWindow::close();

        }

    });

    connect(ui->btnSignOut, &QPushButton::clicked, this, [this]() {

        if(socket) {

            if(socket->isOpen()) {

                QMessageBox::StandardButton reply;

                reply = QMessageBox::question(this, "Battleship", "Do you want to signout?", QMessageBox::Yes | QMessageBox::No);

                if (reply == QMessageBox::No) {

                    return;

                }



                Request request;

                request.type = REQUEST_SIGN_OUT;

                request.user = current;

                socket->write(reinterpret_cast<const char*>(&request), sizeof(request));

                qDebug() << "REQUEST_SIGN_OUT sent";

            } else {

                QMessageBox::critical(this, "Battleship", "Socket doesn't seem to be opened");

                MainWindow::close();

            }

        } else {

            QMessageBox::critical(this, "Battleship", "Not connected");

            MainWindow::close();

        }

    });

}



MainWindow::~MainWindow() {

    if (socket->isOpen()) {

        socket->close();

        socket->deleteLater();

    }



    delete ui;

}



void MainWindow::onReadyRead() {

    qDebug() << "onReadyRead()" << socket->bytesAvailable();



    buffer.append(socket->readAll());

    if (buffer.size() <= sizeof(size_t)) {

        return;

    }



    size_t packageSize = 0;

    memcpy(&packageSize, buffer.constData(), sizeof(packageSize));

    qDebug() << "onReadyRead() packageSize:" << packageSize;

    if (packageSize == 0 || buffer.size() < packageSize) {

        return;

    }



    buffer = buffer.mid(sizeof(size_t));

    handleResponse(buffer);

    if (!buffer.isEmpty()) {

        onReadyRead();

    }

}



void MainWindow::onSocketDisconnected() {

    socket->deleteLater();

    socket=nullptr;

    qDebug() << "Disconnected";

}



void MainWindow::onErrorOccurred(QAbstractSocket::SocketError error) {

    switch (error) {

    case QAbstractSocket::RemoteHostClosedError:

        break;



    case QAbstractSocket::HostNotFoundError:

        QMessageBox::information(this, "Battleship", "The host was not found. Please check the host name and port settings.");

        break;



    case QAbstractSocket::ConnectionRefusedError:

        QMessageBox::information(this, "Battleship", "The connection was refused by the peer. Make sure QTCPServer is running, and check that the host name and port settings are correct.");

        break;



    default:

        QMessageBox::information(this, "Battleship", QString("The following error occurred: %1.").arg(socket->errorString()));

        break;

    }

}



void MainWindow::handleResponse(QByteArray& bytes) {

    Response response;

    std::memcpy(&response, bytes.constData(), sizeof(response));

    bytes = bytes.mid(sizeof(response));



    switch (response.type) {

    case REQUEST_SIGN_IN:

        handleSignIn(response, bytes);

        break;



    case REQUEST_SIGN_UP:

        handleSignUp(response, bytes);

        break;



    case REQUEST_SIGN_OUT:

        handleSignOut(response, bytes);

        break;



    default:

        break;

    }

}



void MainWindow::handleSignIn(const Response& response, QByteArray& bytes) {

    if (response.status != STATUS_OK) {

        QMessageBox::warning(this, "Battleship", response.message);

        return;

    }



    current = response.user;

    this->setWindowTitle("Battleship - " + QString(current.username));

    ui->edtPassword->setText("");

    ui->stackedWidget->setCurrentWidget(ui->mainPage);

    ui->txtUsername->setText(QString(current.username));



}



void MainWindow::handleSignUp(const Response& response, QByteArray& bytes) {

    if (response.status != STATUS_OK) {

        QMessageBox::warning(this, "Battleship", response.message);

        return;

    }



    QMessageBox::information(this, "Battleship", response.message);

}



void MainWindow::handleSignOut(const Response& response, QByteArray& bytes) {

    if (response.status != STATUS_OK) {

        QMessageBox::warning(this, "Battleship", response.message);

        return;

    }



    current = User();

    this->setWindowTitle("Battleship");

    ui->stackedWidget->setCurrentWidget(ui->loginPage);

}
