#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

void MainWindow::setupAccountActions() {

    connect(ui->btnSignIn, &QPushButton::clicked, this,
            [this] { submitCredentials(REQUEST_SIGN_IN); });
    connect(ui->btnSignUp, &QPushButton::clicked, this,
            [this] { submitCredentials(REQUEST_SIGN_UP); });
    connect(ui->btnSignOut, &QPushButton::clicked, this, [this] {
        if (QMessageBox::question(this, "Battleship", "Do you want to signout?",
                                  QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
            return;
        Request request{};
        request.type = REQUEST_SIGN_OUT;
        request.user = current;
        sendRequest(request);
    });
}

void MainWindow::submitCredentials(RequestType type) {
    const auto username = ui->edtUsername->text().toUtf8();
    const auto password = ui->edtPassword->text().toUtf8();
    Request request{};
    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Battleship", "Please fill all required fields");
        return;
    }
    if (username.size() >= int(sizeof request.user.username) ||
        password.size() >= int(sizeof request.user.password)) {
        QMessageBox::warning(this, "Battleship", "Username or password too long");
        return;
    }
    request.type = type;
    memcpy(request.user.username, username.constData(), username.size());
    memcpy(request.user.password, password.constData(), password.size());
    sendRequest(request);
}

void MainWindow::handleSignIn(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    current = response.user;
    this->setWindowTitle("Battleship - " + QString(current.username));
    ui->edtPassword->setText("");
    ui->stackedWidget->setCurrentWidget(ui->mainPage);
    ui->txtUsername->setText(QString(current.username));

    getUsers();
}

void MainWindow::handleSignUp(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    QMessageBox::information(this, "Battleship", response.message);
}

void MainWindow::handleSignOut(const Response &response, QByteArray &bytes) {
    if (response.status != STATUS_OK) {
        QMessageBox::warning(this, "Battleship", response.message);
        return;
    }

    current = User();
    this->setWindowTitle("Battleship");
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
}
