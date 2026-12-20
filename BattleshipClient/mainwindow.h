#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>

#include "utils.h"
#include "gamemanager.h"
#include "HistoryReplay/replaymanager.h"

QT_BEGIN_NAMESPACE                           // Bắt đầu vùng namespace của Qt
namespace Ui { class MainWindow; }           // Khai báo trước lớp giao diện được tạo từ mainwindow.ui
QT_END_NAMESPACE                             // Kết thúc vùng namespace của Qt

class MainWindow : public QMainWindow {      // Khai báo cửa sổ chính, kế thừa từ QMainWindow
    Q_OBJECT                                 // Bật các tính năng signal/slot của Qt
    class TeamDialog *teamDialog;            // Con trỏ tới hộp thoại chơi theo đội

public:                                      // Bắt đầu phần thành viên có thể được truy cập từ bên ngoài
    MainWindow(QWidget* parent = nullptr);   // Hàm khởi tạo cửa sổ; parent là cửa sổ cha, mặc định không có
    ~MainWindow();                           // Hàm hủy, dùng để dọn tài nguyên khi cửa sổ bị hủy

private slots:                               // Bắt đầu nhóm hàm slot, được Qt gọi khi có sự kiện
    void onReadyRead();                      // Xử lý khi socket nhận được dữ liệu từ server
    void onSocketDisconnected();             // Xử lý khi kết nối với server bị ngắt
    void onErrorOccurred(QAbstractSocket::SocketError error); // Xử lý lỗi socket; error cho biết loại lỗi

    void setStatusText(QString status);      // Cập nhật nội dung trạng thái trên giao diện
    void setReplayStatusText(QString status);// Cập nhật trạng thái trong màn hình xem lại
    void challengeClick(User user);          // Xử lý khi người chơi bấm thách đấu một User
    void itemHistoryClick(Match match);      // Xử lý khi người chơi chọn một trận trong lịch sử
    void notifyChallengeRequest(User user);  // Hiển thị hoặc xử lý lời mời thách đấu từ User
    void updateListWidget(User user);        // Cập nhật danh sách người chơi trên giao diện
    void updateListWidgetHistory(Match math);// Cập nhật danh sách lịch sử trận đấu; math là dữ liệu trận
    void shipPlaced();                       // Xử lý thông báo rằng tàu đã được đặt
    void shot(int row, int col);             // Xử lý thao tác bắn vào ô hàng row, cột col
    void shotDone(int current, int size);    // Xử lý cập nhật tiến độ hoạt ảnh bắn
    void showReplayPage(Match match, QList<Move> moves); // Mở màn hình phát lại trận với danh sách nước đi

    void getUsers();                         // Gửi yêu cầu lấy danh sách người chơi
    void getMatches();                       // Gửi yêu cầu lấy danh sách trận đấu
    void getMoves(const Match& match);       // Gửi yêu cầu lấy các nước đi của trận match

    void handleResponse(QByteArray& bytes);  // Phân tích dữ liệu nhận được và chuyển tới hàm xử lý phù hợp
    void handleSignIn(const Response& response, QByteArray& bytes); // Xử lý phản hồi đăng nhập
    void handleSignUp(const Response& response, QByteArray& bytes); // Xử lý phản hồi đăng ký
    void handleSignOut(const Response& response, QByteArray& bytes);// Xử lý phản hồi đăng xuất
    void handleGetUsers(const Response& response, QByteArray& bytes); // Xử lý phản hồi danh sách người chơi
    void handleGetMatches(const Response& response, QByteArray& bytes); // Xử lý phản hồi danh sách trận đấu
    void handleGetMoves(const Response& response, QByteArray& bytes); // Xử lý phản hồi danh sách nước đi
    void handleOnline(const Response& response, QByteArray& bytes); // Xử lý thông báo người chơi online
    void handleOffline(const Response& response, QByteArray& bytes);// Xử lý thông báo người chơi offline
    void handleChallenge(const Response& response, QByteArray& bytes); // Xử lý phản hồi thách đấu
    void handleAccept(const Response& response, QByteArray& bytes); // Xử lý phản hồi chấp nhận thách đấu
    void handleDecline(const Response& response, QByteArray& bytes); // Xử lý phản hồi từ chối thách đấu
    void handleReady(const Response& response, QByteArray& bytes); // Xử lý phản hồi người chơi đã sẵn sàng
    void handleShot(const Response& response, QByteArray& bytes);  // Xử lý kết quả hoặc thông báo về lượt bắn
    void handleGameOver(const Response& response, QByteArray& bytes); // Xử lý phản hồi trận đấu kết thúc
    void handleQuit(const Response& response, QByteArray& bytes);  // Xử lý khi người chơi thoát trận
    void handleSurrender(const Response& response, QByteArray& bytes); // Xử lý khi người chơi đầu hàng
    void handleGetRank(const Response& response, QByteArray& bytes); // Xử lý phản hồi bảng xếp hạng
    void handleChat(const Response& response, QByteArray& bytes);  // Xử lý tin nhắn chat nhận từ server
    void handleQuickMatch(const Response& response, QByteArray& bytes); // Xử lý phản hồi tìm trận nhanh

private:                                     // Bắt đầu phần thành viên chỉ được dùng bên trong MainWindow
    Ui::MainWindow* ui;                      // Con trỏ tới các thành phần giao diện được tạo từ mainwindow.ui

    QTcpSocket* socket;                      // Socket TCP dùng để gửi và nhận dữ liệu với server

    QByteArray buffer;                       // Bộ đệm lưu dữ liệu nhận được qua socket
    User current;                            // Thông tin tài khoản người dùng hiện tại
    Match curMatch;                          // Thông tin trận đấu hiện tại

    GameManager* gameManager;                // Đối tượng quản lý bàn cờ và trạng thái ván đang chơi
    ReplayManager* replayManager;            // Đối tượng quản lý chức năng xem lại trận
    bool quickmatch;                         // Ghi nhớ trạng thái có đang tìm trận nhanh hay không
};                                           // Kết thúc khai báo lớp MainWindow

#endif // MAINWINDOW_H                       // Kết thúc điều kiện chống nạp header nhiều lần
