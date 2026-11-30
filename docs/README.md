# RoomCraft 3D · Học, vận hành và phát triển

**Bắt đầu bằng một chiếc ghế.** Trong thư viện nó là một mẫu. Khi đặt vào phòng nó có ID và vị trí. Khi vẽ nó trở thành các tam giác trên GPU. Khi lưu, tệp dự án ghi mã mẫu và transform để dựng lại lần đặt ấy. Bộ tài liệu lần theo bốn biểu diễn này trên mã nguồn `c25c3c3`.

## Chọn lộ trình

- **Muốn chạy được ngay:** làm [bài bố trí đầu tiên](08-user-guide/first-room.md), đối chiếu [sổ tay thao tác](EDITOR_USER_GUIDE.md), rồi thử mở lại tệp vừa lưu.
- **Mới học đồ họa:** đọc chương 1 → 2 → 3 → 4. Sau đó tự giải thích vì sao sofa có thể nằm đúng vị trí nhưng bị lộn vân vải.
- **Muốn đọc và sửa C++:** đọc chương 5 → 6 → 7. Theo một click từ cửa sổ đến object ID, rồi dùng chương 9–10 để kiểm thay đổi.
- **Chuẩn bị bảo vệ:** tập theo [kịch bản sáu phút](11-presentation/defense.md). Với mỗi khẳng định, chuẩn bị một file nguồn hoặc một phép thử có thể mở ngay.

## Mục lục theo chương

| Chương | Bài đọc | Sau chương em có thể |
|---|---|---|
| 1. Tổng quan | [Bài toán, chức năng và lựa chọn công nghệ](01-overview/introduction.md) | Phân biệt mẫu thư viện, vật trong phòng và cảnh lưu trên đĩa |
| 2. Nền tảng | [Tọa độ, ma trận và camera](02-fundamentals/coordinates-and-camera.md) · [Hình học procedural](02-fundamentals/procedural-geometry.md) | Tính vị trí một đỉnh, dựng mặt cong và giải thích hướng pháp tuyến |
| 3. OpenGL | [Một khung hình từ CPU đến viewport](03-opengl/rendering.md) | Theo dõi shader, buffer, ánh sáng, bóng và MSAA |
| 4. Blender | [Dựng, xuất và nạp mô hình](04-blender/asset-workflow.md) | Kiểm UV, vật liệu, trục, kích thước và tệp xuất của tám mẫu |
| 5. Phân tích hệ thống | [Ranh giới, yêu cầu và mười use case](05-system-analysis/requirements-and-use-cases.md) | Viết tiêu chí nghiệm thu cho luồng thành công, hủy và lỗi |
| 6. Thiết kế | [Kiến trúc, thành phần, lớp và dữ liệu](06-system-design/architecture.md) · [Trình tự, hoạt động và lưu/mở](06-system-design/event-and-file-flows.md) | Xác định chủ sở hữu trạng thái và điểm được phép thay cảnh |
| 7. Triển khai | [Vòng đời và bản đồ đọc mã](07-implementation/source-walkthrough.md) · [Picking, kéo và va chạm](07-implementation/interaction-algorithms.md) | Đặt breakpoint đúng hàm và giải thích các bước hình học |
| 8. Sử dụng | [Cài đặt, build và bố trí căn phòng đầu tiên](08-user-guide/first-room.md) | Tạo, di chuyển, lưu và kiểm tra một vật mới |
| 9. Kiểm thử | [19 mục CTest, ma trận kiểm tra, gỡ lỗi và đo hiệu năng](09-testing/verification.md) | Phân biệt lỗi dữ liệu, GPU và giao diện bằng phép thử nhỏ |
| 10. Bảo trì | [Thêm asset, texture, shader và đánh giá giới hạn](10-development/extension-guide.md) | Thay một thuộc tính xuyên suốt đường vẽ và đường lưu |
| 11. Bảo vệ | [Kịch bản demo và câu hỏi có lời giải](11-presentation/defense.md) | Minh họa quyết định thiết kế, bằng chứng và giới hạn |

[Bảng thuật ngữ Anh – Việt](glossary.md) · [Nguồn chính thống và bài đọc thêm](references.md)

## Sổ tay chuyên biệt đi kèm dự án

| Khi cần tra | Mở tài liệu |
|---|---|
| Toolchain Windows, dependency được ghim, luồng build | [Build guide](BUILD_GUIDE.md) |
| Menu, phím tắt và panel | [Editor user guide](EDITOR_USER_GUIDE.md) |
| Thông số export hoặc chạy script Blender | [Blender guide](BLENDER_GUIDE.md) |
| Trường dữ liệu, schema và tương thích tệp | [Project format](PROJECT_FORMAT.md) |
| Cấu trúc portable và kết quả kiểm tra bản phát hành trước | [Packaging guide](PACKAGING_GUIDE.md) |
| Nguồn và giấy phép mô hình, ảnh, font và thư viện | [Asset licenses](ASSET_LICENSES.md) |

Kết quả tái kiểm của đợt biên soạn nằm ở [chương 9](09-testing/verification.md). Bảng kiểm kê Blender mô tả bộ tệp hiện có. Các kết quả lịch sử của từng milestone và số liệu gói portable cũ giữ nguyên ngữ cảnh phiên bản của chúng.
