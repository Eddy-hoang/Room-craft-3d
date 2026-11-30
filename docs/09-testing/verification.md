# 9 · Kiểm thử, tìm lỗi và đo hiệu năng

**Trước khi đọc** Build được [bản Release](../08-user-guide/first-room.md). *Unit test* cô lập luật tính toán, *integration test* nối nhiều thành phần, *rendering test* kiểm kết quả GPU thực sự tạo ra.

## Bằng chứng của lần biên soạn

Ngày **30/11/2026**, trên checkout mã `c25c3c3`, đã configure preset MinGW x64 Release với nguồn dependency có sẵn (`-DFETCHCONTENT_UPDATES_DISCONNECTED=ON`), chạy build tăng dần và CTest. **19/19 test PASS**, gồm `M7_LightingGpu` và `M9_IntegrationSmokeTest`. Đây là 19 mục CTest, mỗi executable có thể chứa nhiều phép thử. Đã dùng Blender 5.2.3 LTS mở đọc 8/8 tệp nguồn, số liệu tại [bảng asset](../04-blender/asset-workflow.md). Lần này chưa đo benchmark, chưa build MSVC/vcpkg từ đầu trên máy sạch và chưa thao tác tay toàn bộ GUI. Các bài thực hành bên dưới có kết quả mong đợi để tái kiểm.

```powershell
ctest --test-dir build/mingw-x64-release -N
ctest --test-dir build/mingw-x64-release -R UnitTests --output-on-failure
ctest --test-dir build/mingw-x64-release -R "LightingGpu|IntegrationSmokeTest|M0_SmokeTest" --output-on-failure
ctest --test-dir build/mingw-x64-release --output-on-failure
```

`-N` liệt kê, `-R` lọc theo tên. `--output-on-failure` giữ phần log cần đọc khi lỗi. Kết quả chi tiết nằm trong `Testing/Temporary/LastTest.log` **của đúng build directory**. Nếu smoke test thiếu context thì kết quả unit CPU và kết quả GPU phải ghi riêng. [Đăng ký add_test](../../CMakeLists.txt)

Đã gọi trực tiếp bộ nạp C++ `ProjectManager::loadAndPrepareProject` trên bốn tệp trong [examples](../../examples). Số vật sau khi dựng Scene là **GamingWorkspace 10, JapandiLivingRoom 13, MinimalistLivingRoom 9, ModernBedroom 10**. Khối JSON minh họa trong [đặc tả schema](../PROJECT_FORMAT.md) cũng nạp được thành cảnh một vật. Kiểm tra này bao trùm parse, validate, dựng Scene và Camera trên CPU. [Bộ nạp](../../src/persistence/ProjectManager.cpp#L164)

Đã kiểm tra đích liên kết tương đối, dựng cả chín sơ đồ Mermaid thành SVG và kiểm cú pháp các biểu thức toán của giáo trình bằng KaTeX. Đối với tài nguyên, đã kiểm mặt OBJ có ba đỉnh và lần theo các tham chiếu MTL/ảnh khuếch tán của cả tám mẫu. [Kết quả so tái xuất](../04-blender/asset-workflow.md)

## Ma trận kiểm tra chức năng

| Ca | Thao tác hoặc dữ liệu | Kết quả mong đợi | Đối chứng |
|---|---|---|---|
| V1 Khởi động và viewport | Chạy smoke M0 rồi M1, resize framebuffer | Khung đầu vẽ được, clear/depth và resize đúng, không có lỗi GL ngoài dự kiến | [Integration suite](../../src/core/Application.cpp) |
| V2 Hình học | Thử hai đầu Bézier, quay profile có cực bán kính 0, sinh cửa procedural | Đầu mút đúng, chỉ số hợp lệ, mesh có kích thước hợp lý | [Geometry tests](../../tests/unit/GeometryTestMain.cpp), [FurnitureTests](../../tests/unit/FurnitureTests.cpp) |
| V3 Nạp mẫu | OBJ bốn cạnh thiếu UV/normal, OBJ nhiều vật liệu, MTL trỏ ảnh thiếu | Triangulate, gán vật liệu đúng phần và dùng fallback đúng trường hợp | [ModelLoaderTests](../../tests/unit/ModelLoaderTests.cpp), [fixtures](../../tests/fixtures), M3 GPU |
| V4 Chọn phòng và thêm đồ | Chọn preset, thêm hai bản cùng mẫu, ẩn một bản, nhân đôi vật còn lại | Từng instance có ID riêng, đếm vật và visibility đúng | [SceneTests](../../tests/unit/SceneTests.cpp), [ScenePresetTests](../../tests/unit/ScenePresetTests.cpp) |
| V5 Input và chọn | Click vào nền, qua tường đang hiện, giữa hai chân ghế; kéo rồi Esc | Chọn trúng gần nhất hợp lệ hoặc bỏ chọn, Esc phục hồi transform | [PickingTests](../../tests/unit/PickingTests.cpp), [InteractionTests](../../tests/unit/InteractionTests.cpp) |
| V6 Giao diện và camera | Đổi Top/Perspective, resize panel, duyệt lại các thumbnail | Picking theo đúng vùng ảnh, aspect đúng, cache dùng lại | [CameraControllerTests](../../tests/unit/CameraControllerTests.cpp), [EditorUiTests](../../tests/unit/EditorUiTests.cpp), M6 GPU |
| V7 Vật liệu và đèn | Giảm irradiance, đổi hướng đèn, đổi MSAA, quan sát cạnh và màu | Giá trị pixel nằm trong dung sai, resolve bảo toàn màu. M7 đọc pixel thật | [LightingTests](../../tests/LightingTests.cpp) |
| V8 Bóng | Bật/tắt bóng với cấu hình cảnh của M9, so vùng sáng/tối | Vùng có vật che thay đổi, vùng tường thoáng ít vết tự che | [runM9IntegrationSuiteOnce](../../src/core/Application.cpp#L3645) |
| V9 Kiểm vị trí | Hai OBB chéo nhau, hai mặt vừa chạm, vật vượt biên; thử Warning/Prevent | Phân loại theo dung sai, hiển thị/chặn theo mode và cho phép bước sửa tốt hơn | [CollisionTests](../../tests/unit/CollisionTests.cpp), [ReliabilityTests](../../tests/unit/ReliabilityTests.cpp) |
| V10 Lưu/mở | Save As, mở lại, sau đó mở bản sao có schema lạ hoặc ID trùng | Round-trip giữ dữ liệu, tệp lỗi không làm mất cảnh hiện hành | [PersistenceTests](../../tests/unit/PersistenceTests.cpp) |
| V11 Undo và preferences | Lưu, thêm vật, Undo về mốc, Redo, rồi thử preferences lỗi trong test | Dirty phản ánh thay đổi cảnh; preference lỗi có đường về mặc định | [ReliabilityTests](../../tests/unit/ReliabilityTests.cpp) |
| V12 Tương tác cuối phiên | Sửa tên rồi đóng cửa sổ. Thử Cancel, Save và Discard trong ba phiên | Cancel giữ phiên, Save tiếp tục sau ghi thành công, Discard bỏ lần sửa | Kiểm tay qua [modal](../../src/editor/RoomEditor.cpp#L2175) |

## Chẩn đoán từ ranh giới hẹp nhất

| Triệu chứng | Phép thử cô lập | Cách xử lý theo kết quả |
|---|---|---|
| Configure không nhận preset hoặc compiler | `cmake --version`, `cmake --list-presets` và `Get-Command x86_64-w64-mingw32-g++` | Chọn đúng CMake và thêm đúng thư mục bin. Dùng build directory riêng khi đổi toolchain. |
| Tải dependency thất bại | Đọc URL, hash hoặc tên Git checkout đầu tiên báo lỗi | Kiểm mạng, Git, CA và nguồn cache. Giữ kiểm tra hash khi tải lại. |
| Không mở được cửa sổ | Chạy EXE từ PowerShell, xem vendor/version/profile | Kiểm driver và khả năng tạo context 3.3 Core trong phiên Windows đang dùng. |
| Có panel, phòng đen | Chạy M1 rồi M7. Kiểm log compile/link và FBO complete | Nếu M1 qua, thử mesh đơn và shader màu phẳng trước khi dò texture hoặc đèn. So `P,V,M`, viewport, depth clear và winding. |
| Shader sửa mà ảnh không đổi | So file nguồn với bản cạnh EXE. `resolveAssetPath` ưu tiên bản cạnh EXE | Build để đồng bộ, khởi động lại cho shader được nạp lại. Nền studio có thêm shader fallback nhúng. |
| Click lệch sau resize | So rect của **ảnh** với kích thước framebuffer, thử ở tâm và bốn góc | Dò `mapScreenToNdc`, chiều Y và aspect. Không dùng tọa độ cả màn hình cho panel nhỏ. |
| Save/Open báo lỗi | Xem đường dẫn đích, quyền ghi, format/schema/ID trên **bản sao** | Sửa nguyên nhân cụ thể. Nếu không ghi được thư mục, dùng Save As sang thư mục người dùng và mở lại bản đã ghi để kiểm. |
| Lỗi khi đóng hoặc reload | Đặt breakpoint ở `destroy`, move assignment và `shutdownGraphics` | Kiểm chủ sở hữu, lần cuối dùng handle, cache còn giữ tham chiếu hay context đã bị hủy. |

## Đọc phép đo đúng mục đích

Dùng **Release**, giữ cùng GPU/driver, độ phân giải, camera, preset, số vật, MSAA, bóng và trạng thái cache khi so hai lần. `RoomCraft3D.exe --m9-benchmark` chạy suite riêng có warm-up và FBO ngoài màn hình. `runM9BenchmarkSuiteOnce` ghi CPU submit (thời gian phía CPU gửi lệnh), GPU qua `GL_TIME_ELAPSED` và wall-clock có đồng bộ bằng `glFinish`. P95 là phân vị 95%, giúp phát hiện frame dài mà số trung bình che mất. Thời gian trong phép đo ngoài màn hình và cảm giác kéo chuột trong editor đo hai việc khác nhau. [Mã benchmark](../../src/core/Application.cpp#L3810)

- **CPU tăng khi thêm vật:** xem số cặp được kiểm và thời gian collision. Với $n$ vật, tối đa $n(n-1)/2$ cặp, ví dụ 100 vật có 4.950 cặp trước khi lọc. Theo dõi `validateScene` và tần suất cập nhật trước khi đề xuất chỉ mục không gian.
- **GPU tăng khi bật bóng/MSAA:** thử thay từng biến độc lập. Shadow pass vẽ caster thêm một lần; tăng cạnh shadow map gấp đôi làm số texel gấp bốn. Theo dõi thời gian GPU và active samples.
- **Bộ nhớ tăng:** phân biệt RAM cho mesh CPU/snapshot và bộ nhớ GPU cho buffer, texture, attachment đa mẫu. Lặp thêm–xóa **cùng** mẫu rồi so với thêm mẫu mới; cache giữ tài nguyên dùng lại là hành vi dự kiến. Chỉ kết luận rò rỉ khi xác định được tài nguyên đáng ra đã được thu hồi.
- **Đo lại sau tối ưu:** giữ cùng cảnh, chạy nhiều lượt, ghi cấu hình, CPU/GPU/median/P95 và kiểm lại pixel. Một con số FPS không xác định được nút thắt. [SceneRenderer](../../src/graphics/SceneRenderer.cpp) · [CollisionSystem](../../src/systems/CollisionSystem.cpp)

**Tóm tắt và tự kiểm tra.** Bắt đầu từ thử nghiệm nhỏ nhất phân biệt được hai nguyên nhân. Nếu M3 CPU qua nhưng fixture UV hiển thị ngược ở M3 GPU, em sẽ kiểm chỗ lật ảnh, chỉ số vật liệu hay thuật toán SAT trước?
