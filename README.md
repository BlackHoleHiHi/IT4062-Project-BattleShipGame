# IT4062 · BattleShip Game

Trò chơi hai người qua TCP với giao diện Qt Widgets. Mỗi người xếp 5 tàu trên bàn 12 × 12, sau đó hai bên lần lượt chọn ô trên bàn đối thủ. Server quản lý trận đấu, cập nhật Elo và lưu các lượt chơi để xem lại.

Nhánh `development` tích hợp theo từng chức năng từ [mã nguồn của YukiElectric](https://github.com/YukiElectric/IT4062-Project-BattleShipGame). [Nhánh `main` tại commit `71f0efb`](https://github.com/BlackHoleHiHi/IT4062-Project-BattleShipGame/tree/71f0efb69b9daaf4001769a7a6e14a7b38075744) lưu bản gốc cùng lịch sử tác giả.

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

Client mặc định kết nối tới `localhost:7200`. Nếu kết nối bị từ chối, kiểm tra server ở terminal 1 rồi mở lại client. Địa chỉ kết nối nằm trong [mainwindow.cpp](BattleshipClient/mainwindow.cpp), cổng lắng nghe nằm trong [battleship.cpp](BattleshipServer/battleship.cpp).

## Chơi thử và xem lại trận

1. Tạo hai tài khoản khác nhau bằng **Sign Up** rồi **Sign In** ở mỗi cửa sổ.
2. Chọn **Refresh** để tìm đối thủ. Nhấn **Challenge** và chấp nhận lời mời ở cửa sổ còn lại. Hai người cũng có thể cùng chọn **Quick Match**.
3. Kéo tàu để di chuyển, nhấp đúp để xoay. Xếp đủ 5 tàu trong bàn, tránh chồng lên nhau, rồi nhấn **OK** ở cả hai cửa sổ.
4. Khi thấy **Your turn!**, chọn một ô trên **Enemy board**. Nhấn Enter trong ô chat để gửi tin nhắn.
5. Chơi đến hết trận hoặc chọn **Surrender**. Mở **Show Rank** để xem điểm, sau đó chọn một trận trong **History** và dùng **Prev** hoặc **Next** để xem từng lượt.

## Kiểm thử

Đã biên dịch server và client bằng g++ và Qt 5.15.10 trên Alpine Linux. Client Qt chạy ở chế độ `offscreen` đã kết nối tới server. Bài kiểm tra TCP dùng hai tài khoản tạm đã xác nhận đăng ký, đăng nhập, danh sách trực tuyến, thách đấu, sẵn sàng, chat, một lượt chơi, đầu hàng, xếp hạng, đọc lịch sử và đăng xuất.
