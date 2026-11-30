# 8 · Từ máy Windows đến căn phòng đầu tiên

**Trước khi đọc** Biết mở PowerShell và nhận ra thư mục gốc qua tệp `CMakeLists.txt`. Người đã có gói portable có thể bắt đầu ngay ở phần thử bố trí.

## Chọn cách chạy

- **Có bản portable**: giải nén toàn bộ ZIP vào một thư mục, giữ `assets` cạnh `RoomCraft3D.exe` và mở EXE. Có thể mở các cảnh từ thư mục `examples`. Cần Windows x64 và driver có OpenGL 3.3 Core. Repo không đặt một mức RAM hay VRAM tối thiểu đã đo.
- **Muốn học hoặc sửa C++**: cài Git, Python 3, Ninja, CMake và trình biên dịch WinLibs MinGW-w64 x64 UCRT. Dùng CMake **3.25 trở lên** để đọc `CMakePresets.json` schema 6; dòng `cmake_minimum_required(VERSION 3.20)` trong CMakeLists là một điều kiện khác. Có thể làm việc với IDE bất kỳ dùng được preset; các lệnh dưới đây chạy trực tiếp trong PowerShell. Lần cấu hình mới cần truy cập nguồn dependency. [Build guide](../BUILD_GUIDE.md) · [CMake Presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html)
- **Muốn sửa mô hình nguồn**: thêm Blender. Blender đã được dùng để kiểm kê tệp nguồn trong [chương 4](../04-blender/asset-workflow.md). Chạy editor với OBJ đã xuất chỉ cần tài nguyên runtime.

Nếu dùng WinGet, các gói `Git.Git`, `Kitware.CMake`, `Ninja-build.Ninja` và `BrechtSanders.WinLibs.POSIX.UCRT` cung cấp công cụ tương ứng; cài Python 3 có lệnh `python`. Với WinLibs giải nén thủ công, thêm thư mục `mingw64\bin` của bản x64 vào PATH của phiên shell. Mở PowerShell mới sau khi cài và kiểm tra compiler đúng tên preset yêu cầu:

```powershell
Get-Command cmake, ninja, git, python, x86_64-w64-mingw32-gcc, x86_64-w64-mingw32-g++
cmake --version
cmake --list-presets
```

## Build, kiểm và chạy

Chạy lần lượt tại **thư mục gốc checkout**. Configure tạo hệ thống build. Build biên dịch/liên kết và chép asset runtime cạnh EXE. CTest chạy các bộ kiểm thử đã đăng ký. Chỉ chạy bước tiếp khi bước trước thành công.

```powershell
cmake --preset mingw-x64-release
cmake --build --preset mingw-x64-release
ctest --test-dir build/mingw-x64-release --output-on-failure
.\build\mingw-x64-release\RoomCraft3D.exe
```

Để đặt breakpoint, thay `mingw-x64-release` bằng `mingw-x64-debug` ở cả ba lệnh và đường dẫn EXE. Preset thay thế `msvc-x64-vcpkg-debug` cần Visual Studio 2022 với workload Desktop development with C++, Windows SDK, vcpkg và `VCPKG_ROOT` trỏ tới thư mục chứa `scripts/buildsystems/vcpkg.cmake`. Chạy configure/build với tên preset đó, rồi `ctest --test-dir build/msvc-x64-vcpkg -C Debug --output-on-failure`. [Presets thực tế](../../CMakePresets.json) · [Kết quả kiểm chứng](../09-testing/verification.md)

## Bài thực hành có điểm kiểm tra

1. Khởi động bản tương tác. Quan sát phòng Japandi ở góc isometric (nhìn xiên trực giao). Chọn **Room Presets → Modern Bedroom** để mọi người bắt đầu cùng một bố cục.
2. Trong **Furniture Library**, tìm **Desk Lamp**, thêm vào cảnh. Trong **Scene Hierarchy**, chọn chiếc đèn mới; **Properties** phải hiển thị tên và transform của nó. Đổi tên để nhận ra đúng instance ở bước cuối.
3. Đưa chuột vào viewport, nhấn **G** để Move. Kéo mũi tên X hoặc Z để trượt ngang. Để đặt đèn lên bàn, xem cao độ cần thiết và chỉnh Y trong Properties. Kéo ngang lần nữa, kiểm tra cao độ vẫn giữ nguyên. **Esc** trong khi kéo trả về transform đầu thao tác.
4. Chọn **Warning Only** trong Room Settings để thử đặt lấn. Xem cảnh báo. Chuyển sang **Prevent Invalid**, bắt đầu ở vị trí hợp lệ, kéo món đồ xuyên biên rồi thả; kiểm tra transform được trả lại. Đổi sang Top View để nhìn mặt bằng rõ hơn.
5. Chọn một preset ánh sáng trong **Room Settings → Lighting Settings**. Soi cùng một bề mặt với hai hướng đèn hoặc hai độ bóng. Giữ nguyên camera để chỉ ánh sáng thay đổi giữa hai lần quan sát.
6. **File → Save As** vào thư mục có quyền ghi với tên riêng, chẳng hạn `MyBedroom.roomcraft`. Thêm một vật rồi **Ctrl+Z**. Mở lại tệp và tìm tên đèn đã đổi. Kiểm bằng cả giao diện lẫn trường `position` của vật trong JSON. [Chi tiết các panel](../EDITOR_USER_GUIDE.md) · [Đặc tả tệp](../PROJECT_FORMAT.md)

| Phím trong viewport | Thao tác |
|---|---|
| Chuột trái, phải kéo, giữa kéo, con lăn | Chọn, orbit, pan, zoom |
| Q / G / R / S | Chọn công cụ Select / Move / Rotate / Scale |
| X / Y / Z | Giới hạn trục trong thao tác biến đổi |
| 1 / 2 / 3, F, Home | Top / Perspective / Isometric, nhìn vừa vật chọn, nhìn vừa phòng |
| Ctrl+D, Delete, Ctrl+Z, Ctrl+Y | Nhân đôi, xóa, hoàn tác và làm lại |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | Tạo mới, mở, lưu và lưu thành |

Khi đang nhập tên hoặc mở popup, hotkey viewport có thể nhường input cho UI. Tùy chọn cá nhân ưu tiên `%APPDATA%\RoomCraft3D\preferences.json`, gồm bố cục và danh sách gần đây. Cấu hình ánh sáng và camera của phòng nằm trong `.roomcraft`. Dùng **View → Reset Workspace Layout** để khôi phục bố cục panel. [PreferencesManager](../../src/persistence/PreferencesManager.cpp) · [Xử lý input](../../src/editor/ViewportInteraction.cpp)

## Đối chiếu giao diện với dữ liệu lưu

Để tập đọc file trước khi tự sửa phòng, chạy ví dụ sau từ gốc repository. `ConvertFrom-Json` chuyển văn bản thành các trường PowerShell có thể truy cập.

```powershell
$room = Get-Content -Raw -Encoding UTF8 examples/JapandiLivingRoom.roomcraft | ConvertFrom-Json
$room.objects.Count
$room.objects | Where-Object assetId -eq 'blender-modern-sofa' |
    Select-Object objectId, name, position
```

Tệp mẫu cho **13 vật**, trong đó sofa mang ID **41**. Ba số trong `position` là mét theo X, Y, Z. Thử lặp lại với bản Save As của em sau khi di chuyển sofa. So ID và tọa độ trước/sau để kiểm tra rằng mình đã di chuyển đúng instance. [Tệp mẫu](../../examples/JapandiLivingRoom.roomcraft)

**Tóm tắt và tự kiểm tra.** Em đã có hai cách kiểm chứng cùng một lần sửa: nhìn lại trong editor và đọc số trong JSON. Nếu EXE chạy được nhưng chỉ thiếu texture của sofa, em sẽ kiểm tra đường dẫn nào trước? Xem [bảng chẩn đoán](../09-testing/verification.md) để đối chiếu.
