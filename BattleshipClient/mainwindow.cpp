#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

#include "theme.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
    applyTheme();
    ui->setupUi(this);
    setFixedSize(size());
    decoratePages(ui->loginPage, ui->mainPage);
    ui->chattxt->setPlaceholderText("Type a message");
    ui->stackedWidget->setCurrentWidget(ui->loginPage);

    setWindowFlags(Qt::Window | Qt::MSWindowsFixedSizeDialogHint);

    setupConnection();
    setupAccountActions();
    setupLobby();
    setupDuel();
    setupReplay();
}

MainWindow::~MainWindow() {
    if (socket)
        socket->close();
    delete ui;
}
