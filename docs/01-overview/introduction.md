# 1 · Một căn phòng, nhiều cách biểu diễn

**Trước khi đọc** Chỉ cần biết mở một tệp trên Windows. Có thể chạy [bài thực hành đầu tiên](../08-user-guide/first-room.md) song song với chương này.

Hãy thử trả lời câu hỏi “chiếc sofa này có vừa sát tường và còn chỗ đặt đèn không?”. Ảnh chụp chỉ cho một góc nhìn. RoomCraft 3D cho phép đặt đồ theo mét, nhìn từ trên xuống để xem mặt bằng, xoay camera để cảm nhận chiều cao rồi lưu phương án. Người bố trí phòng thao tác trên desktop. Người làm nội dung chuẩn bị mẫu trong Blender. Sinh viên có thể mở Geometry Lab để xem cùng một hình thay đổi ra sao khi tăng số đoạn chia.

## Từ một mẫu đến hai chiếc sofa

*Mẫu tài nguyên* (asset) là hình học và vật liệu có thể dùng nhiều lần. *Đối tượng trong cảnh* (scene object) là một lần đặt mẫu vào phòng. Ví dụ có thật trong dự án Japandi là đối tượng `"41"` dùng mẫu `blender-modern-sofa`, đặt ở `[0.25, 0, -2.51999998]`. Khi nhân đôi, hai chiếc có mã đối tượng và vị trí riêng, cùng tham chiếu một mẫu. Tệp bố trí vì vậy nhỏ và vẫn có thể mở trên máy khác có cùng thư viện. [Cảnh Japandi](../../examples/JapandiLivingRoom.roomcraft) · [Cấu trúc SceneObject](../../include/roomcraft/scene/SceneObject.hpp)

| Việc người dùng làm | Dữ liệu thay đổi hoặc được đọc | Cách nhận ra kết quả |
|---|---|---|
| Chọn một trong bốn preset (phòng mẫu) | Kích thước phòng, danh sách đồ và thiết lập tương ứng | So sánh Modern Bedroom 5 × 6 × 3 m với Japandi Living Room 6 × 7 × 3 m |
| Thêm mẫu, đổi tên, ẩn, khóa, di chuyển, xoay hoặc co giãn | Đối tượng và transform (vị trí, hướng, tỷ lệ) | Chọn cùng vật trong cây cảnh và khung nhìn |
| Đặt cửa hoặc cửa sổ | Một mẫu trang trí có hình học riêng được đặt dọc tường nếu còn chỗ | Tìm trong Windows & Doors, kiểm tra ở Top View |
| Kiểm tra cách đặt | Hộp bao của từng vật và biên trong của phòng | Xem cảnh báo khi hai vật lấn nhau |
| Thay ánh sáng, lưới, góc nhìn | Thông số render và camera | Quan sát bóng, độ bóng bề mặt và đường biên |
| Lưu, mở, hoàn tác | Tệp JSON `.roomcraft` và lịch sử phiên làm việc | Mở lại bản vừa lưu, so sánh vị trí và tên |

Danh mục mặc định có 16 mẫu *procedural* (C++ sinh hình theo quy tắc) và 8 mẫu nhập từ Blender. Sáu mẫu cửa/cửa sổ thuộc nhóm procedural. Geometry Lab trình diễn hình học còn Asset Inspector cho xem và tải lại mẫu. Các cửa là vật thể trang trí đóng, thiết kế hiện tại mô tả một phòng và nội thất của nó. [Danh mục](../../src/assets/FurnitureCatalog.cpp) · [Phòng mẫu](../../src/scene/ScenePresets.cpp) · [Công cụ editor](../../src/core/Application.cpp)

## Công nghệ giải quyết phần nào của bài toán?

| Công nghệ | Trách nhiệm và lý do dùng ở đây |
|---|---|
| C++17, GLM | Kiểu dữ liệu và vòng đời đối tượng rõ ràng. GLM cung cấp vector, ma trận, góc và các phép chiếu dùng được trên CPU trước khi gửi sang shader. |
| FreeGLUT, GLAD | FreeGLUT tạo cửa sổ, ngữ cảnh vẽ và chuyển sự kiện Windows. Khi ngữ cảnh đã có, GLAD nạp địa chỉ hàm OpenGL từ driver. |
| OpenGL 3.3 Core, GLSL 330 | OpenGL là giao diện gửi dữ liệu và lệnh vẽ tới GPU. GLSL là ngôn ngữ của các chương trình tính vị trí đỉnh và màu bề mặt trên GPU. |
| Dear ImGui | Tạo panel, menu, inspector mỗi khung hình từ trạng thái hiện tại. Backend GLUT nhận input, backend OpenGL3 vẽ giao diện. |
| Blender, Python `bpy` | Công cụ dựng hình và thư viện điều khiển Blender bằng script. Đây là bước tạo nội dung trước khi chạy editor. |
| Assimp, stb_image | Assimp chuyển OBJ/MTL sang dữ liệu mesh và vật liệu C++. stb_image giải mã ảnh để upload texture. |
| CMake, Ninja hoặc Visual Studio, CTest | CMake lập đồ thị build, công cụ build biên dịch, CTest gọi các chương trình kiểm thử. FetchContent ghim nguồn của dependency, preset MSVC dùng manifest vcpkg có baseline. |

Đọc danh sách target, cờ importer và các phiên bản khóa ngay tại nơi build sử dụng chúng. Phiên bản ứng dụng, nhãn gói portable và phiên bản schema tệp có mục đích riêng. [CMakeLists.txt](../../CMakeLists.txt) · [Presets](../../CMakePresets.json) · [Manifest](../../vcpkg.json)

**Tóm tắt và tự kiểm tra.** Blender tạo mẫu, editor quản lý các lần đặt và OpenGL tạo ảnh. Mở tệp Japandi bằng trình soạn thảo, tìm chiếc sofa và xác định trường nào phải đổi khi chỉ di chuyển nó. Nếu muốn sửa màu vải cho mọi chiếc cùng mẫu, em sẽ bắt đầu từ tài nguyên hay từ vị trí trong cảnh?
