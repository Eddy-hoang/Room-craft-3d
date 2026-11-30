# 5 · Yêu cầu của một phiên bố trí phòng

**Trước khi đọc** Biết phân biệt mẫu và vật trong cảnh ở [chương 1](../01-overview/introduction.md). Các yêu cầu dưới đây được rút ra từ hành vi của mã hiện tại, có thể dùng làm tiêu chí nghiệm thu.

## Ranh giới và tác nhân

Người thiết kế làm việc trong một tiến trình desktop với danh mục cục bộ. Đầu vào là thao tác, mẫu nội thất và tệp dự án. Đầu ra là khung hình, phản hồi về vị trí và bố trí lưu được. Người làm tài nguyên dùng Blender ở bước chuẩn bị. Hệ thống tệp là thành phần bên ngoài hỗ trợ lưu/mở. Cửa trang trí thuộc phạm vi dựng cảnh. Mô phỏng kết cấu tường, bóc tách khối lượng thi công và đồng bộ nhiều người nằm ngoài phạm vi quan sát được.

```mermaid
flowchart LR
  U["Người bố trí"] --> A(["UC1 Chọn phòng"])
  U --> B(["UC2 Thêm đồ"])
  U --> C(["UC3 Chọn và biến đổi"])
  U --> D(["UC4 Quan sát và chiếu sáng"])
  U --> E(["UC5 Lưu"])
  U --> F(["UC6 Mở"])
  U --> G(["UC7 Hoàn tác"])
  M["Người làm mẫu"] --> H(["UC8 Kiểm tra mẫu"])
  U --> I(["UC9 Sửa phòng"])
  L["Sinh viên đồ họa"] --> J(["UC10 Thử hình học"])
  E --> FS["Hệ thống tệp"]
  FS --> F
```

Hình chữ nhật biểu thị tác nhân hay hệ thống ngoài, hình bo tròn là mục đích sử dụng. Đường nối là sự tham gia, không ấn định thứ tự. UC1–UC7 và UC9 đi qua Room Editor hoặc menu ứng dụng. UC8 đi qua Asset Inspector, UC10 qua Geometry Lab. [RoomEditor](../../src/editor/RoomEditor.cpp) · [Menu ứng dụng](../../src/core/Application.cpp)

## Đặc tả chức năng

Trong bảng này, **thay thế** là nhánh hợp lệ để đạt mục tiêu hoặc hủy thao tác, **ngoại lệ** là tình huống cần từ chối, khôi phục hoặc báo lỗi.

| Mã, tên và actor | Mục đích, tiền điều kiện | Luồng chính | Thay thế | Ngoại lệ | Hậu điều kiện thành công |
|---|---|---|---|---|---|
| UC1 Chọn phòng · người bố trí | Bắt đầu từ bố cục có sẵn, editor đã mở | Mở Room Presets → chọn phòng → xác nhận nếu được hỏi → áp cấu hình và các vật mẫu | Hủy khi được hỏi về thay đổi chưa lưu | Nếu chọn lưu trước mà lưu thất bại, xử lý lỗi và giữ việc đang làm | Cảnh hiển thị phòng đã chọn |
| UC2 Thêm đồ · người bố trí | Tạo một instance, mẫu có trong catalog | Tìm mẫu → Add Furniture → lấy/nạp asset → tính vị trí → thêm và chọn vật mới | Nhấp đúp mẫu. Cửa tìm chỗ dọc tường Bắc trước | Lỗi nạp báo qua thông báo. Prevent Invalid chặn vị trí không hợp lệ | Cây cảnh có thêm ID mới, có thể hoàn tác |
| UC3 Chọn và biến đổi · người bố trí | Đặt một vật đúng vị trí, vật hiện và cho phép sửa | Click trúng vật → G → kéo → thả → cập nhật transform và báo cáo vị trí | Chọn trong hierarchy, chỉnh số trong Properties, hoặc Esc khi kéo | Vật khóa chặn sửa. Vị trí vi phạm có thể bị trả lại theo chế độ kiểm tra | Transform mới được giữ khi được chấp nhận |
| UC4 Quan sát · người bố trí | Kiểm tra bố cục và ánh sáng trong phòng đã mở | Chọn góc nhìn → đặt preset ánh sáng → quan sát khung kế | Top View để so mặt bằng, wireframe để xem tam giác | Số mẫu MSAA yêu cầu có thể vượt khả năng driver, kiểm tra Active samples | Ảnh phản ánh camera và các thiết lập render hiện hành |
| UC5 Lưu · người bố trí | Giữ phương án, có scene hợp lệ và đường dẫn ghi được | Save As → chọn tên → kiểm dữ liệu → ghi tệp tạm → thay đích → cập nhật mốc đã lưu | Save dùng đường dẫn hiện hành, Cancel giữ phiên chỉnh sửa | Không ghi được hoặc không thay được đích thì báo lỗi, không đánh dấu lưu thành công | Tệp mở lại được và dấu sửa được cập nhật |
| UC6 Mở · người bố trí | Tiếp tục từ tệp có sẵn | Open → xử lý thay đổi đang chờ → chọn file → parse → validate → dựng cảnh/camera ứng viên → nhận trạng thái mới | Chọn từ danh sách gần đây hoặc hủy hộp thoại | Sai schema, ID trùng, asset lạ, file thiếu hoặc quá lớn thì báo lỗi | Cảnh hợp lệ trở thành dự án hiện hành |
| UC7 Hoàn tác/chạy lại · người bố trí | Sửa nhầm một thao tác có lịch sử | Ctrl+Z → khôi phục snapshot → cập nhật chọn và báo cáo → Ctrl+Y để làm lại | Chỉnh mới sau Undo sẽ tạo nhánh làm việc mới | Stack tương ứng trống thì không có bước để khôi phục | Danh sách vật và trạng thái phòng về bước đã chọn |
| UC8 Kiểm tra mẫu · người làm mẫu | Kiểm hình, vật liệu sau xuất, có mục trong catalog | Asset Inspector → chọn mẫu → xem thông tin/ảnh → Reload Asset sau khi cập nhật dữ liệu runtime | Dùng một mẫu procedural để so hướng hoặc tỷ lệ | Nếu tạo bản thay thất bại, reload báo lỗi và giữ cache cũ. Thiếu riêng ảnh có thể dùng fallback | Mẫu hợp lệ được sử dụng trong editor |
| UC9 Sửa phòng · người bố trí | Thay kích thước hoặc các tường hiển thị, đã có phòng | Vào Room Settings → chỉnh bản nháp → Apply Changes → dựng lại hình học phòng và kiểm biên | Dùng Manual để chọn từng tường hoặc Reset để đặt lại cấu hình | Tham số không hợp lệ bị từ chối. Thu hẹp phòng có thể khiến đồ vượt biên, editor giữ đồ và báo khi kiểm tra được bật | Hình học dùng kích thước mới, người dùng có thể sắp lại vật hoặc Undo |
| UC10 Thử hình học · sinh viên | Quan sát ảnh hưởng của tham số, engine đã khởi tạo | Tools → Geometry Lab → chọn Bézier hoặc mặt tròn xoay → chỉnh số đoạn → xem hình và số đỉnh/tam giác | Bật wireframe để thấy đường chia hoặc trở lại Room Editor | Khi sinh hoặc upload lỗi, đọc thông báo và đưa tham số về miền hợp lệ | Mesh thí nghiệm phản ánh tham số đã chấp nhận, bố trí phòng dùng lại được khi quay về |

Phần điều khiển cụ thể nằm ở [hướng dẫn sử dụng](../08-user-guide/first-room.md). Các rẽ nhánh xuất phát từ [thêm đồ và lịch sử](../../src/editor/RoomEditor.cpp), [nạp có giao dịch](../../src/persistence/ProjectManager.cpp) và [thay asset trong cache](../../src/assets/AssetManager.cpp).

## Yêu cầu phi chức năng và cách nghiệm thu

| Thuộc tính | Ràng buộc có thể kiểm | Bằng chứng phù hợp |
|---|---|---|
| Tương thích | C++17, Windows x64, context OpenGL 3.3 Core, shader 330 | Configure/build đúng preset, đọc log GL version và profile |
| Toàn vẹn | Mở file lỗi phải giữ cảnh đang chỉnh. ID đối tượng phải duy nhất | So cảnh và đường dẫn trước/sau lần mở lỗi trong PersistenceTests |
| Tính nhất quán | Lưu theo mét, quy ước Y-up, ID asset ổn định | Thử cùng một mẫu qua import → đặt → save → open |
| Khả năng phản hồi | Chia sẻ mesh/texture, tránh tạo lại thumbnail khi duyệt lại | Quan sát số lần tạo, draw calls và frame time trong cùng cấu hình |
| Khả năng bảo trì | Luật hình học và cảnh chạy được trên CPU độc lập với cửa sổ | Chạy unit test và tách lỗi miền dữ liệu khỏi lỗi GPU |
| Khả năng phục hồi | Hạn chế kích thước file/số đối tượng, xác thực giá trị trước khi nhận | Kiểm fixture lỗi và kiểm thử Reliability. Giới hạn nhập file không phải cam kết FPS ở giới hạn đó |

**Tóm tắt và tự kiểm tra.** Một yêu cầu tốt nói rõ ai thao tác, điều kiện ban đầu và kết quả quan sát được. Hãy đặc tả ca “mở nhầm tệp hỏng khi phòng hiện tại vừa được chỉnh”. Dữ liệu nào em cần chụp trước và sau để chứng minh UC6?
