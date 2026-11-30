# 6 · Kiến trúc và quyền sở hữu dữ liệu

**Trước khi đọc** Xem [các ca sử dụng](../05-system-analysis/requirements-and-use-cases.md). Khi đọc một mũi tên, phân biệt rõ nó biểu diễn dữ liệu chạy qua hay quan hệ phụ thuộc khi build.

## Kiến trúc hệ thống

```mermaid
flowchart TD
  Maker["Blender và bpy"] -->|OBJ MTL PNG| Files["Thư mục assets"]
  Files --> Cache["AssetManager"]
  User["Người dùng"] --> UI["Window và RoomEditor"]
  UI --> Scene["Scene trên CPU"]
  UI <--> PM["ProjectManager"]
  PM <--> Disk["Tệp .roomcraft"]
  Scene --> Render["SceneRenderer"]
  Cache --> Render
  Render --> FBO["OpenGL và texture viewport"]
  FBO --> UI
```

Theo mũi tên từ Blender tới thư mục asset để thấy công việc chuẩn bị. Trong tiến trình đang chạy, Window nhận sự kiện, RoomEditor thay đổi Scene, ProjectManager đọc/ghi biểu diễn lưu trữ. Renderer lấy thông tin đặt vật và dữ liệu hình học từ hai nguồn riêng rồi tạo ảnh cho UI. **Asset ID** là điểm nối giữa hai nguồn. [AssetManager](../../src/assets/AssetManager.cpp) · [SceneRenderer](../../src/graphics/SceneRenderer.cpp) · [ProjectManager](../../src/persistence/ProjectManager.cpp)

## Thành phần khi build

```mermaid
flowchart TD
  App["RoomCraft3D"] --> Eng["roomcraft_engine"]
  Eng --> Sc["roomcraft_scene"]
  Sc --> As["roomcraft_assets"]
  As --> Ge["roomcraft_geometry"]
  Ge --> Ma["roomcraft_math"]
  Ma --> GLM["GLM"]
  As --> AI["Assimp"]
  Eng --> GPU["OpenGL, GLAD, FreeGLUT, ImGui, stb"]
```

Mỗi mũi tên là “target bên trên liên kết với bên dưới”. `roomcraft_scene` gồm cả input, persistence và logic viewport thuần CPU. Camera và Transform có file nằm trong thư mục graphics/scene nhưng được biên dịch ở lớp toán. Vì vậy, khi unit test camera, có thể link target thấp mà chưa tạo cửa sổ. `roomcraft_engine` mới chứa AssetManager vì upload cần OpenGL. CMake của toàn dự án vẫn tìm dependency đồ họa ở bước configure. [Khai báo target](../../CMakeLists.txt)

## Các lớp phối hợp

```mermaid
classDiagram
  Application *-- RoomEditor
  Application *-- AssetManager
  Application *-- Camera
  RoomEditor *-- Scene
  RoomEditor *-- SelectionState
  RoomEditor *-- CommandHistory
  RoomEditor *-- ProjectManager
  Scene *-- Room
  Scene "1" *-- "0..*" SceneObject
  SceneObject *-- Transform
  AssetManager *-- FurnitureCatalog
  SceneObject ..> FurnitureCatalog : assetId
```

Hình thoi đặc là quyền sở hữu theo thành phần, đường đứt biểu thị tham chiếu logic. Scene lưu các lần đặt, Room lưu cấu hình và mesh phòng. SelectionState giữ lựa chọn bằng ID. Camera thuộc Application để các workspace có thể dùng chung đường render. AssetManager quản lý tài nguyên dùng lại, catalog chứa metadata và cách tìm nguồn. `SceneObject` mang ID dạng giá trị, không giữ con trỏ đến mục trong catalog. [Application.hpp](../../include/roomcraft/core/Application.hpp) · [RoomEditor.hpp](../../include/roomcraft/editor/RoomEditor.hpp) · [Scene.hpp](../../include/roomcraft/scene/Scene.hpp)

## Luồng dữ liệu giữa CPU, GPU và đĩa

```mermaid
flowchart LR
  OBJ["OBJ và MTL"] --> Imp["ModelLoader"]
  Proc["FurnitureGenerator"] --> Data["AssetData và MeshData"]
  Imp --> Data
  Data --> GPU["GpuAsset và Mesh"]
  Data --> Hit["PickingSystem"]
  State["SceneObject và Transform"] --> Hit
  State --> Draw["SceneRenderer"]
  GPU --> Draw
  State --> DTO["ProjectData"]
  DTO --> JSON["ProjectSerializer và JSON"]
```

Cùng một hình có hai người đọc: GPU cần buffer để vẽ, CPU dùng submesh để thử tia chọn. Hai nhánh procedural và imported hội tụ trước bước upload. Nhánh đi xuống tệp chỉ mang mô tả cảnh cùng các thiết lập như camera/lighting. Khi mở, có thể dựng lại tài nguyên GPU từ catalog trong context mới. [AssetData](../../include/roomcraft/assets/AssetData.hpp) · [GpuAsset](../../include/roomcraft/assets/AssetManager.hpp) · [ProjectData](../../include/roomcraft/persistence/ProjectData.hpp)

## Quyết định thiết kế và chi phí đi kèm

| Quyết định có trong code | Lợi ích | Đổi lại và cách quan sát |
|---|---|---|
| RAII (gắn vòng đời handle với đối tượng C++) và chuyển quyền sở hữu bằng move | Destructor thu hồi handle, move đặt nguồn về trạng thái rỗng | Context phải còn hiệu lực khi giải phóng. Theo `shutdownGraphics` và test M1 về move |
| Cache theo asset ID và texture path | Nhiều ghế dùng lại mesh và ảnh | Phải xử lý nạp lại và ảnh cũ. Theo `getOrLoadAsset`, `reloadAsset` và cache thumbnail |
| Callback tra cứu bounds/hình học | Collision và picking hoạt động với dữ liệu giả lập trong unit test | Callback có thể trả dữ liệu thiếu. Kiểm tra đường bỏ qua bounds không hợp lệ |
| Lịch sử bằng snapshot (ảnh chụp trạng thái, kiểu Memento) | Dễ khôi phục toàn bộ scene khi thêm/xóa vật | Mỗi bước có bản sao danh sách vật. Giới hạn 64 bước, có chi phí với phòng lớn |
| UI kiểu immediate mode (khai báo lại widget mỗi frame) | Nhãn và bảng thuộc tính lấy trực tiếp từ trạng thái hiện hành | Thứ tự vẽ/input và vòng đời thao tác kéo phải tường minh |

**Tóm tắt và tự kiểm tra.** Thử chỉ đúng lớp cần đọc ở ba tình huống: sofa sai tỷ lệ ngay sau import, sofa đúng hình nhưng không thể click, sofa đúng trong phiên này nhưng mất khi mở tệp. Giải thích vì sao nối OpenGL vào ProjectSerializer làm khó cả kiểm thử lẫn mở tệp trên máy khác.
