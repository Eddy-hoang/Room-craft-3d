# 10 · Bảo trì và mở rộng có kiểm chứng

**Trước khi đọc** Hoàn thành [bài chạy editor](../08-user-guide/first-room.md) và xem [target CMake](../06-system-design/architecture.md). Các quy trình dưới đây dành cho một thay đổi tương lai được giao.

## Chọn điểm mở rộng nhỏ nhất

| Yêu cầu mới | Điểm vào | Phép kiểm hồi quy |
|---|---|---|
| Đổi hình dáng mẫu C++ | `FurnitureGenerator` và bộ tham số của loại nội thất | Đỉnh hữu hạn, chỉ số hợp lệ, normal đúng, bounds đúng mét; thử đặt và pick |
| Thêm mẫu tạo trong Blender | `assets/models/` + `FurnitureCatalog::registerDefaultEntries` | Asset unit, M3 integration, preview, nhân đôi và mở lại một tệp có ID mới |
| Đổi chính sách placement | `validateCandidateObject` và `isPreventInvalidTransitionAllowed` | Thử cả vật hợp lệ, vật đã vi phạm, thảm, biên tường và luồng kéo thực tế |
| Thêm thuộc tính được lưu | `ProjectData`, serializer, validator, mapper trong RoomEditor | Tệp v1 cũ, round-trip giá trị mới, giá trị ngoài miền, dirty sau Undo |
| Thay tương tác | `ViewportInteraction` và controller tương ứng | Kiểm giữ/nhả/hủy, vật bị khóa, input đang thuộc ô văn bản, thao tác qua menu và phím |
| Thay hiệu ứng vẽ | Shader, `Renderer` hoặc `SceneRenderer` theo cấp object/pass | Compile/link, pixel đối chứng, state sau pass, resize và shutdown |

Quy ước dự án yêu cầu C++17, OpenGL 3.3 Core, FreeGLUT, GLAD, GLSL 330 core, Dear ImGui với backend GLUT/OpenGL3. Tên mã dùng tiếng Anh, giải thích toán bằng tiếng Việt. Thêm theo milestone và dùng Conventional Commits như `docs(project): explain asset pipeline`. [AGENTS.md](../../AGENTS.md)

## Tình huống A · Thêm texture cho vật liệu

1. Chọn đúng submesh: từ `usemtl` trong OBJ tìm `newmtl` cùng tên trong MTL. Trong bản thử của vật liệu đó, đặt `map_Kd fabric.png` và đặt ảnh thật cạnh MTL/OBJ. Tên tương đối giúp chuyển sang thư mục portable.
2. Đảm bảo UV của mặt trải đúng. `ModelLoader` lấy kênh UV đầu tiên. `Texture::loadFromFile` lật dọc ảnh khi giải mã; hãy thử ảnh bất đối xứng có đánh dấu phần trên/dưới.
3. Build đồng bộ asset sang thư mục chạy. Đóng mở lại ứng dụng để kiểm bằng cache mới. `AssetManager::reloadAsset` tạo lại asset nhưng `TextureManager::getOrLoadTexture` còn có cache theo đường dẫn; cân nhắc điều này khi sửa nội dung ảnh và giữ nguyên tên.
4. So với vật liệu cũ cùng ánh sáng và camera. Kiểm riêng mặt có ảnh, mặt chỉ có màu và trường hợp thiếu file. Bổ sung nguồn/giấy phép cho ảnh. [MTL ví dụ](../../assets/models/sofa/modern_sofa.mtl) · [TextureManager](../../src/graphics/TextureManager.cpp) · [Fixture UV](../../tests/fixtures/textured_quad.mtl)

Với **một mẫu hoàn toàn mới**, làm đủ các bước đăng ký, xác minh kích thước/pivot và truy vết nguồn ở [quy trình Blender](../04-blender/asset-workflow.md). Giữ ID của các mẫu đã phát hành vì các dự án đã lưu tham chiếu trực tiếp bằng ID.

## Tình huống B · Thêm shader cho một pass

1. Xác định pass nhận đầu vào nào và ghi đích nào. Ví dụ một pass vẽ đường debug chỉ cần vị trí và màu đồng nhất; cặp `grid.vert/.frag` đã là ví dụ chạy được để học.
2. Đặt cặp file dưới `assets/shaders/`, dùng `#version 330 core`. Ghép location của đầu vào với VAO. Kiểu/tên biến truyền từ vertex sang fragment phải khớp ở bước link. Kiểm tra phép biến đổi bằng tam giác hoặc đường đã biết điểm đầu/cuối.
3. Thêm đối tượng `graphics::Shader` ở thành phần sở hữu vòng đời pass; dùng `loadFromFiles` trong bước init có context, xử lý giá trị trả về và log. Shader thiết yếu bị lỗi cần làm init thất bại; shader bóng trong dự án là ví dụ về hiệu ứng có thể tắt khi thiếu.
4. Bind đúng framebuffer, viewport, program, texture unit và uniform rồi mới draw. Khôi phục culling/depth/polygon mode khi pass dùng trạng thái đặc biệt. Tích hợp release trước khi GL context đóng.
5. Chạy test pixel với đầu vào và màu đích đã biết, render cảnh có bật/tắt hiệu ứng và resize cửa sổ. Xem lại shader đã được copy cạnh EXE. [Shader](../../src/graphics/Shader.cpp) · [Khởi tạo shader](../../src/core/Application.cpp#L473) · [Test GPU](../../tests/LightingTests.cpp)

## Giới hạn hiện tại và đề xuất phát triển

| Quan sát trong checkout | Hệ quả | Đề xuất có thể kiểm chứng |
|---|---|---|
| `validateScene` duyệt từng cặp đồ | Chi phí phần duyệt tăng nhanh theo số vật, dù AABB loại được nhiều phép SAT | Nếu profile chỉ ra CPU kẹt ở đây, thử spatial grid (chia phòng thành ô) và so kết quả với bản duyệt mọi cặp |
| Picking chính xác duyệt tam giác của các phần trúng hộp | Mô hình nhiều mặt làm click đắt hơn | Thử BVH (cây phân cấp hộp bao) trên từng mesh dùng chung; đối chiếu ID và khoảng cách trúng trên cùng bộ tia |
| Lịch sử sao chép danh sách SceneObject, tối đa 64 bước mặc định | Tốn RAM theo kích thước phòng và số bước | Đo kích thước lịch sử trước khi thử lưu riêng phần thay đổi; phải giữ Undo kéo một lần, ID và selection đúng |
| RoomEditor tập trung cả UI, dirty, thao tác và xác nhận | Dễ bỏ sót một đường chỉnh qua inspector, phím hoặc menu | Tách từng thao tác có cùng quy tắc sau khi có test đối chứng cho mọi điểm vào |
| OBJ/MTL và đèn Blinn–Phong là hợp đồng hiện tại | Node shader tùy ý, rig/animation và bộ vật liệu glTF chưa có đường xuyên suốt | Nếu cần glTF, đặc tả cách chuyển material, texture, trục và node rồi thêm fixture trước khi mở importer |
| Script đóng gói có đường dẫn mặc định theo máy và sao chép `CHANGELOG.md` từ gốc; checkout hiện tại thiếu file này | Lần đóng gói mới có thể dừng ở Copy-Item, dù EXE và CTest chạy tốt | Khi xử lý milestone phát hành, thống nhất đầu vào changelog và kiểm điều kiện trước khi thay vùng staging. Đoạn đóng gói hiện tại có xóa gói trùng tên |

Đây là các đề xuất bảo trì; việc lựa chọn phụ thuộc lỗi hoặc số đo tái hiện được. Xem [script đóng gói](../../scripts/package_portable.ps1), [vòng lặp chọn vật](../../src/systems/PickingSystem.cpp) và [lịch sử](../../include/roomcraft/systems/CommandHistory.hpp).

**Tóm tắt và tự kiểm tra.** Giả sử thêm thuộc tính độ bóng mới cho từng lần đặt sofa. Phác đường đi từ Properties đến pixel rồi từ Save qua Open. Liệt kê giá trị mặc định nào cần dùng khi gặp tệp v1 viết trước ngày bổ sung thuộc tính.
