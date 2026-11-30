# 7 · Đọc mã theo vòng đời ứng dụng

**Trước khi đọc** Biết đọc hàm C++ có tham số và giá trị trả về. Mở song song [kiến trúc](../06-system-design/architecture.md) và [main.cpp](../../src/main.cpp).

## Bắt đầu và kết thúc ở đâu?

```mermaid
flowchart TD
  M["main đọc đối số và tạo Application"] --> W["Window tạo context rồi nạp GLAD"]
  W --> R["Khởi tạo tài nguyên theo chế độ"]
  R --> I["Khởi tạo ImGui và nối callback"]
  I --> L["FreeGLUT main loop"]
  L --> D["Display callback và renderFrame"]
  D --> L
  L --> C["Đóng cửa sổ hoặc kết thúc smoke test"]
  C --> S["shutdownGraphics và thoát vòng lặp"]
  S --> E["run trả mã kết quả về main"]
```

Theo mũi tên từ trên xuống. Khối lặp nghĩa là FreeGLUT gọi lại chương trình khi có sự kiện, khác với chạy `main` lại từ đầu. Khi khởi tạo thất bại, `main` trả mã lỗi. Smoke test (kiểm thử nhanh đường chạy thật) dùng các nhánh có số frame và tiêu chí riêng. Ở luồng tương tác, `RoomEditor::initialize` tạo Modern Bedroom, sau đó `initEngineResources` áp Japandi Living Room, bỏ chọn, đặt camera isometric và đọc preferences. Đây là lý do cần đọc cả **caller** khi tìm phòng mặc định. [Khởi tạo](../../src/core/Application.cpp#L82) · [Workspace mặc định](../../src/core/Application.cpp#L553) · [Window và callback](../../src/core/Window.cpp)

## Bản đồ tra mã theo câu hỏi

| Khi muốn biết… | Mở file và bắt đầu ở | Đầu vào → đầu ra và điểm dễ sai |
|---|---|---|
| Cữ nhấn, thả và giữ chuột được phân biệt ở đâu? | [InputManager](../../src/core/InputManager.cpp), [ViewportInteraction::processInput](../../src/editor/ViewportInteraction.cpp) | Callback cập nhật trạng thái. Mỗi frame tiêu thụ delta/phím vừa nhấn rồi `endFrame` xóa phần tạm. Muốn bắt đầu kéo cần kiểm vùng ảnh và popup để thao tác panel không xoay phòng. |
| Camera quay quanh điểm nào? | [CameraController](../../src/systems/CameraController.cpp), [Camera](../../src/graphics/Camera.cpp) | Chuột phải điều khiển orbit, chuột giữa pan, con lăn zoom. Camera giữ position, target, up và phép chiếu. `fitBoundingBox` dùng kích thước theo cả hai trục màn hình và aspect để vật nằm trong khung. |
| Thay kích thước phòng ảnh hưởng mesh nào? | [Room](../../src/scene/Room.cpp), [SceneRenderer::syncRoomGpuMeshes](../../src/graphics/SceneRenderer.cpp#L62) | RoomSettings → mesh sàn/tường/trần và phần trang trí. Renderer dùng revision của phòng để biết lúc nào cần upload lại. |
| Thêm đồ có sao chép cả mẫu? | [Scene::addObject](../../src/scene/Scene.cpp), [AssetManager::getOrLoadAsset](../../src/assets/AssetManager.cpp) | Catalog và transform hợp lệ → một object ID. AssetManager giữ cache và `GpuAsset` gồm bản CPU, submesh GPU và texture theo vật liệu. |
| UI, thumbnail và viewport có cùng nhiệm vụ? | [EditorLayout](../../src/editor/EditorLayout.cpp), [RoomEditor](../../src/editor/RoomEditor.cpp), [ThumbnailRenderer](../../src/graphics/ThumbnailRenderer.cpp) | Layout tính hình chữ nhật panel. Editor điều khiển panel/scene. ThumbnailRenderer vẽ preview và tái dùng kết quả; cần khôi phục GL state cho pass kế tiếp. |
| Phần nào ghi tệp và cài đặt cá nhân? | [FileDialog](../../src/core/FileDialog.cpp), [ProjectSerializer](../../src/persistence/ProjectSerializer.cpp), [PreferencesManager](../../src/persistence/PreferencesManager.cpp) | Hộp thoại lấy đường dẫn, serializer ánh xạ dữ liệu dự án sang JSON. Layout, scale UI và mục gần đây thuộc preferences riêng của người dùng. |
| Tên hiển thị, biểu tượng và font ở đâu? | [EditorTheme](../../src/editor/EditorTheme.cpp), [EditorIcons](../../src/editor/EditorIcons.cpp), [tài nguyên Windows](../../resources/roomcraft.rc) | Theme cấu hình style/font, icon trong UI dùng ImDrawList. File RC đưa biểu tượng và thông tin phiên bản vào EXE Windows. |
| Theo thuật toán chọn, xoay và va chạm thế nào? | [Tia, biến đổi và hộp bao](interaction-algorithms.md) | Pixel → tia → object ID rồi đến transform ứng viên và kết quả kiểm tra vị trí. |

`include/roomcraft/` chứa giao diện và cả một số cài đặt header-only như `Ray` hoặc `CommandHistory`. `src/` chứa cài đặt theo module. `tests/unit/` có cả phép thử gọi nhiều thành phần CPU. `tests/fixtures/` giữ bộ OBJ/MTL/PNG nhỏ với kết quả dự đoán được. `assets/` là tài nguyên chạy cùng EXE, `blender/` là nguồn tạo mẫu, `examples/` là cảnh có thể mở, `licenses/` lưu thông báo bên thứ ba. `scripts/` chứa quy trình đóng gói. `build/`, `dist/` là đầu ra cục bộ và có thể thuộc phiên build cũ. [Danh sách nguồn được build](../../CMakeLists.txt) · [Đóng gói](../PACKAGING_GUIDE.md)

## Một frame đang làm gì?

1. `Application::renderInteractiveFrame` chọn workspace. Ở Room Editor, gọi `renderSceneToFramebuffer` với camera, shader, framebuffer và asset manager. Trong editor, reconcile lựa chọn với scene, hủy tương tác mất đích, lập tùy chọn vẽ và chạy [các pass GPU](../03-opengl/rendering.md).
2. Backend mở một ImGui frame. Editor tính layout, vẽ library và ảnh viewport, lấy tọa độ/hover của **ảnh**. `renderUiAndProcessInput` xử lý thao tác, cập nhật trạng thái, vẽ inspector và modal. Vì ảnh phòng đã được dựng trước bước này, thay đổi thường thấy ở ảnh kế tiếp.
3. `ImGui::Render` tạo danh sách lệnh UI. Ứng dụng chọn framebuffer đích, đặt viewport, tắt depth khi ghép UI, gọi `ImGui_ImplOpenGL3_RenderDrawData`. Cuối frame ứng dụng kết thúc input, kiểm tra lỗi GL và swap hai buffer khi hiển thị lên cửa sổ. [Luồng frame](../../src/core/Application.cpp#L1369)
4. Đóng phiên tương tác có thể đi qua **Save / Discard / Cancel**. Khi giải phóng, `shutdownGraphics` lưu preferences nếu thích hợp, dừng backend ImGui, xóa thumbnail, mesh editor, cache asset, texture, framebuffer và shader. Các wrapper có destructor và handle rỗng sau move/destroy để tránh xóa hai lần. Xóa tên GL cần context còn hoạt động. [Giải phóng](../../src/core/Application.cpp#L891) · [Ví dụ move của Mesh](../../src/graphics/Mesh.cpp)

**Tóm tắt và tự kiểm tra.** Đặt breakpoint ở `RoomEditor::addFurnitureToScene`, `Scene::addObject` và `Mesh::draw`. Thêm một ghế rồi chỉ xoay camera. Dự đoán breakpoint nào còn chạy khi camera di chuyển, sau đó thử trả lời ai thực sự sở hữu hình học của ghế.
