# IT4062 · BattleShip Game

Trò chơi hai người qua TCP với giao diện Qt Widgets. Mỗi người xếp 5 tàu trên bàn 12 × 12, sau đó hai bên lần lượt chọn ô trên bàn đối thủ. Server quản lý trận đấu, cập nhật Elo và lưu các lượt chơi để xem lại.

## Cách đọc mã nguồn

Bắt đầu từ [giao thức TCP](common/protocol.h), sau đó chọn một thao tác trong bảng để theo dõi từ giao diện đến server và ngược lại.

| Thao tác | Client Qt | Server |
|---|---|---|
| Kết nối, nhận bản tin | [connection.cpp](BattleshipClient/connection.cpp) | [battleship.cpp](BattleshipServer/battleship.cpp), [dispatch.cpp](BattleshipServer/dispatch.cpp) |
| Đăng ký, đăng nhập | [account.cpp](BattleshipClient/account.cpp) | [accounts.cpp](BattleshipServer/accounts.cpp) |
| Thách đấu, tìm trận | [lobby.cpp](BattleshipClient/lobby.cpp) | [matchmaking.cpp](BattleshipServer/matchmaking.cpp) |
| Xếp tàu, bắn 1v1 | [duel_view.cpp](BattleshipClient/duel_view.cpp), [gamemanager.cpp](BattleshipClient/gamemanager.cpp) | [duel.cpp](BattleshipServer/duel.cpp) |
| Chat và bảng xếp hạng | [duel_view.cpp](BattleshipClient/duel_view.cpp), [lobby.cpp](BattleshipClient/lobby.cpp) | [social.cpp](BattleshipServer/social.cpp) |
| Kết quả, Elo, lịch sử | [history.cpp](BattleshipClient/history.cpp), [replaymanager.cpp](BattleshipClient/replaymanager.cpp) | [match_result.cpp](BattleshipServer/match_result.cpp), [database.cpp](BattleshipServer/database.cpp) |
| Ghép đội và bắn 2v2 | [teamdialog.h](BattleshipClient/teamdialog.h) | [teams.cpp](BattleshipServer/teams.cpp) |
| Luyện tập với bot | [botdialog.cpp](BattleshipClient/botdialog.cpp) | Xử lý tại client sau đăng nhập, không tính Elo |

### Theo dõi một phát bắn 1v1

1. Người chơi nhấp ô địch. `GameManager::onCellClicked` phát tín hiệu `onShot`. Hàm `MainWindow::shot` tạo `REQUEST_SHOT` và gọi `sendRequest`.
2. Khi `select` báo có dữ liệu, `readClient` gom đủ một `Request` cho socket đó rồi gọi `dispatchRequest`.
3. `handleShot` kiểm tra lượt và tọa độ, cập nhật bàn cờ, gửi kết quả cho hai người rồi kiểm tra thắng thua. Bắn trúng được giữ lượt, bắn trượt thì đổi lượt.
4. `MainWindow::onReadyRead` tách từng phản hồi theo độ dài. `handleResponse` chuyển kết quả đến `MainWindow::handleShot`. Sau hiệu ứng bắn, `GameManager::advance` cập nhật ô và thông báo lượt.

Ở chế độ 2v2, tìm `fireTeam` và `TeamRoom::publish` để xem cách server kiểm tra người bắn và ẩn tàu đối phương trước khi gửi trạng thái cho bốn client.

### Build và kiểm thử sau khi sửa mã

Giữ thư mục `common` cạnh hai thư mục client và server. Khi sửa giao thức, build lại cả hai phía. Server dùng nhiều tệp C++ nên hãy dùng Makefile. Với client, chạy lại qmake sau khi thêm hoặc chuyển tệp.

Dừng server đang dùng cổng 7200 rồi chạy `make -C BattleshipServer test` từ thư mục gốc. Mỗi bài dùng một database tạm. [test_duel.cpp](BattleshipServer/test_duel.cpp) kiểm tra hai lần bắn trúng rồi trượt ở cả hai phía. [test_team.cpp](BattleshipServer/test_team.cpp) kiểm tra ghép đội, lượt bắn, kết quả và mất kết nối. Hai bài TCP này không mở giao diện Qt.

## Quick Match 2v2

Start one server and four clients. Sign in with four different accounts and
select **2 vs 2** in each lobby. The first and third players form team A,
the second and fourth form team B. Each team shares one randomly placed
fleet (5, 4, 3, 3, 2) on a 12 x 12 grid. Fire on the right board when
prompted. In both 1v1 and 2v2, each hit lets the same player shoot again. Only a miss passes the turn (A1, B1, A2, B2 in team play). Sink every enemy
ship to win. Leaving during play forfeits for the whole team. Cancelling
while waiting is free. Team matches do not affect Elo or replay history.

On the configured IT4062-BattleShip WSL installation, BattleShip-2v2.cmd
uses the installed start.py with --2v2 to open all four windows.
For a source build, use the normal server command and run the client four times.
To test with an isolated database, stop the server on port 7200 and run
`sh BattleshipServer/test_team.sh` from Linux.

## Chuẩn bị

Dùng Linux có môi trường đồ họa, GNU Make, g++ hỗ trợ C++11, thư viện phát triển SQLite 3 và Qt 5.15 với qmake, Widgets và Network. Trên Ubuntu có thể cài các gói bằng lệnh sau.

```sh
sudo apt update
sudo apt install git build-essential libsqlite3-dev qtbase5-dev qt5-qmake
```

Tải nhánh `development` và chuyển vào thư mục dự án.

```sh
git clone --branch development https://github.com/BlackHoleHiHi/IT4062-Project-BattleShipGame.git
cd IT4062-Project-BattleShipGame
```

## Chạy một server và hai client

**Terminal 1** · Từ thư mục dự án, build và khởi động server. Giữ terminal này mở trong khi chơi.

```sh
cd BattleshipServer
make
./battleship
```

Khi thấy `Starting on port 7200`, server đã sẵn sàng. SQLite tự tạo `file.db` trong thư mục chạy server với ba bảng `Users`, `Matches` và `Moves`. Dùng tài khoản thử nghiệm vì phiên bản này lưu mật khẩu dạng văn bản thuần.

**Terminal 2** · Từ thư mục dự án, build client trong thư mục riêng và mở hai cửa sổ.

```sh
mkdir -p build/client
cd build/client
qmake ../../BattleshipClient/BattleshipClient.pro
make -j2
./BattleshipClient &
./BattleshipClient
```

Client mặc định kết nối tới `localhost:7200`. Nếu kết nối bị từ chối, kiểm tra server ở terminal 1 rồi mở lại client. Địa chỉ kết nối nằm trong [connection.cpp](BattleshipClient/connection.cpp), cổng lắng nghe nằm trong [protocol.h](common/protocol.h).

## Chơi thử và xem lại trận

1. Tạo hai tài khoản khác nhau bằng **Sign Up** rồi **Sign In** ở mỗi cửa sổ.
2. Chọn **Refresh** để tìm đối thủ. Nhấn **Challenge** và chấp nhận lời mời ở cửa sổ còn lại. Hai người cũng có thể cùng chọn **Quick Match**.
3. Kéo tàu để di chuyển, nhấp đúp để xoay. Xếp đủ 5 tàu trong bàn, tránh chồng lên nhau, rồi nhấn **OK** ở cả hai cửa sổ.
4. Khi thấy **Your turn!**, chọn một ô trên **Enemy board**. Nhấn Enter trong ô chat để gửi tin nhắn.
5. Chơi đến hết trận hoặc chọn **Surrender**. Mở **Show Rank** để xem điểm, sau đó chọn một trận trong **History** và dùng **Prev** hoặc **Next** để xem từng lượt.

## Kiểm thử

Đã biên dịch server và client bằng g++ và Qt 5.15.10 trên Alpine Linux. Client Qt chạy ở chế độ `offscreen` đã kết nối tới server. Bài kiểm tra TCP dùng hai tài khoản tạm đã xác nhận đăng ký, đăng nhập, danh sách trực tuyến, thách đấu, sẵn sàng, chat, một lượt chơi, đầu hàng, xếp hạng, đọc lịch sử và đăng xuất.
