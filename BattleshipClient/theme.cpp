#include "theme.h"
#include <QApplication>
#include <QPainter>
#include <QListWidget>
#include <QLabel>
#include <random>

static QPixmap horizon() {
    QPixmap image(620, 520);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient sky(0, 0, 0, 360);
    sky.setColorAt(0, QColor("#08203b"));
    sky.setColorAt(.51, QColor("#246584"));
    sky.setColorAt(.86, QColor("#fa9676"));
    sky.setColorAt(1, QColor("#ffd996"));
    p.fillRect(image.rect(), sky);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffdf9f"));
    p.drawEllipse(QPoint(441, 289), 78, 78);
    std::mt19937 rng(92);
    for (int i = 0; i < 48; i++) {
        int x = rng() % 620, y = 160 + rng() % 169;
        p.fillRect(x, y, 20 + rng() % 140, 1 + rng() % 4, QColor(255, 204, 173, 35));
    }
    auto shape = [&](QColor color, std::initializer_list<QPoint> pts) {
        QPolygon poly;
        for (auto pt : pts)
            poly << pt;
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPolygon(poly);
    };
    shape("#866574", {{0, 304}, {70, 330}, {100, 322}, {192, 358}, {0, 360}});
    shape("#61556b", {{620, 295}, {555, 325}, {534, 320}, {432, 358}, {620, 358}});
    QLinearGradient sea(0, 354, 0, 520);
    sea.setColorAt(0, QColor("#397d91"));
    sea.setColorAt(.25, QColor("#104360"));
    sea.setColorAt(1, QColor("#08192b"));
    p.fillRect(0, 354, 620, 166, sea);
    for (int i = 0; i < 490; i++) {
        int x = rng() % 620, y = 354 + rng() % 166;
        bool glint = abs(x - 428) < (y - 315) / 2;
        p.fillRect(x, y, 3 + rng() % 44, 1 + rng() % 3,
                   glint ? QColor(255, 182, 122, 105) : QColor(98, 199, 226, 38));
    }
    const QColor hull("#081b2d"), deck("#16364c");
    auto box = [&](int x, int y, int w, int h) { p.fillRect(x, y, w, h, hull); };
    // Mast, rigging and bridge.
    p.setPen(QPen(hull, 1.5));
    p.drawLine(166, 346, 280, 220);
    p.drawLine(280, 222, 360, 344);
    p.drawLine(280, 238, 512, 343);
    p.drawLine(95, 346, 207, 277);
    box(278, 204, 4, 96);
    box(258, 237, 44, 4);
    box(265, 224, 28, 3);
    box(297, 247, 2, 36);
    box(204, 268, 3, 65);
    box(194, 287, 22, 4);
    shape("#ff714f", {{278, 207}, {245, 211}, {255, 216}, {248, 221}, {278, 218}});
    shape(hull, {{125, 359},
                 {125, 338},
                 {159, 338},
                 {159, 324},
                 {183, 324},
                 {191, 303},
                 {218, 303},
                 {226, 328},
                 {237, 328},
                 {237, 302},
                 {252, 302},
                 {260, 274},
                 {301, 274},
                 {313, 314},
                 {338, 314},
                 {346, 341},
                 {408, 341},
                 {408, 362}});
    box(250, 269, 60, 8);
    box(242, 295, 76, 7);
    box(186, 299, 35, 5);
    for (int x = 260; x < 301; x += 9)
        p.fillRect(x, 281, 5, 4, QColor("#ffc891"));
    for (int x : {134, 370, 432}) {
        int y = x == 370 ? 313 : 328, d = x == 134 ? -1 : 1;
        p.setPen(QPen(hull, 5));
        p.drawLine(x, y + 7, x + 54 * d, y - 7);
        p.drawLine(x, y + 13, x + 54 * d, y - 1);
        box(x - 16, y + 14, 36, 23);
        shape(hull, {{x - 21, y + 17}, {x - 13, y}, {x + 15, y}, {x + 24, y + 17}});
    }
    shape(hull, {{56, 346}, {301, 346}, {557, 337}, {518, 384}, {107, 384}, {78, 371}});
    shape(deck, {{72, 351}, {322, 352}, {543, 343}, {516, 355}, {98, 361}});
    for (int x = 148; x < 420; x += 20)
        p.fillRect(x, 364, 5, 2, QColor("#527b8c"));
    shape("#76cfdb", {{494, 384}, {548, 369}, {525, 379}, {596, 382}});
    shape("#5098ae", {{25, 385}, {129, 378}, {104, 383}, {213, 386}});
    p.setPen(QColor("#a1f3ea"));
    p.setFont(QFont("Sans Serif", 10, QFont::Bold));
    p.drawText(49, 69, "I T 4 0 6 2     /     N A V A L    S T R A T E G Y");
    QFont title("Sans Serif");
    title.setPixelSize(72);
    title.setWeight(QFont::Black);
    title.setLetterSpacing(QFont::AbsoluteSpacing, -2);
    p.setFont(title);
    p.setPen(Qt::white);
    p.drawText(44, 148, "BATTLESHIP");
    return image;
}

void applyTheme() {
    qApp->setStyleSheet(R"(
        QWidget { color:#e7f2fb; font:14px "Sans Serif"; }
        QMainWindow, QDialog, QMessageBox, #centralwidget { background:#09182a; }
        QLabel { background:transparent; }
        QLabel#heading { font-size:30px; font-weight:bold; }
        QLabel#subtle { color:#93afca; }
        QLabel#section, #mainPage QLabel#txtUsername, QLabel#label_5,
        QLabel#label_3, QLabel#label_4 { font-size:17px; font-weight:bold; }
        QLabel#txtStatus, QLabel#txtReplayStatus, QLabel#teamStatus {
            color:#57e2ce; font-weight:bold; font-size:16px; }
        QPushButton { background:#19334e; border:1px solid #2b4964;
            border-radius:7px; min-height:26px; font-weight:bold; }
        QPushButton:hover { background:#28506b; }
        QPushButton:focus, QLineEdit:focus { border:2px solid #5de5d2; }
        QPushButton#btnSignIn, QPushButton#btnQuickMatch, QPushButton#btnOk {
            background:#54e0c9; color:#062437; border:none; }
        QPushButton#btnSignIn:hover, QPushButton#btnQuickMatch:hover, QPushButton#btnOk:hover {
            background:#85f5dc; }
        QPushButton#btnTeamMatch, QPushButton#btnChallenge { color:#66e5d3; border-color:#328f91; }
        QPushButton#btnChallenge { font-size:12px; }
        QPushButton#btnSignOut, QPushButton#btnSurrender { color:#ffa691; background:#322637; border-color:#694153; }
        QPushButton#btnSignOut:hover, QPushButton#btnSurrender:hover { background:#563444; }
        QPushButton#btnOk:disabled, QPushButton:disabled { color:#859bb2; background:#17263a; }
        QLineEdit, QListWidget, QGraphicsView, QTableWidget, QTextEdit, QPlainTextEdit {
            background:#10263c; border:1px solid #28445d; border-radius:8px;
            selection-background-color:#216079; }
        QLineEdit { padding:0 10px; }
        QListWidget::item { border-bottom:1px solid #203a51; }
        QListWidget::item:hover { background:#17364d; }
        QTableWidget { gridline-color:#2e526b; }
        QHeaderView::section, QTableCornerButton::section { background:#10263c; color:#94cbdb; border:none; }
        QScrollBar:vertical { width:9px; background:#10263c; }
        QScrollBar::handle:vertical { background:#395976; min-height:20px; border-radius:4px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
}

static void emptyHint(QListWidget *list, const QString &text) {
    auto hint = new QLabel(text, list->viewport());
    hint->setObjectName("subtle");
    hint->setAlignment(Qt::AlignCenter);
    hint->setGeometry(0, list->height() / 2 - 36, list->width() - 4, 72);
    hint->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto refresh = [list, hint] { hint->setVisible(list->count() == 0); };
    auto model = list->model();
    QObject::connect(model, &QAbstractItemModel::rowsInserted, hint, refresh);
    QObject::connect(model, &QAbstractItemModel::rowsRemoved, hint, refresh);
    QObject::connect(model, &QAbstractItemModel::modelReset, hint, refresh);
    refresh();
}

void decoratePages(QWidget *login, QWidget *lobby) {
    emptyHint(lobby->findChild<QListWidget *>("listWidget"),
              "No other players online.\nRefresh to check again.");
    emptyHint(lobby->findChild<QListWidget *>("listWidgetHistory"),
              "No matches yet.\nFinish a 1v1 match to see it here.");
    auto mural = new QLabel(login);
    mural->setGeometry(0, 0, 620, 520);
    mural->setPixmap(horizon());
    auto label = [](QWidget *page, const char *name, const char *text, QRect rect) {
        auto l = new QLabel(text, page);
        l->setObjectName(name);
        l->setGeometry(rect);
    };
    label(login, "heading", "Welcome aboard", {694, 50, 360, 46});
    label(login, "subtle", "Sign in or create an account to play.", {696, 100, 360, 24});
    label(lobby, "section", "Online players", {205, 15, 240, 36});
    label(lobby, "subtle", "PLAY", {22, 85, 150, 24});
    label(lobby, "subtle", "ACCOUNT", {22, 20, 150, 20});
}
