# Thuật ngữ Anh – Việt

Tra theo việc đang làm. Ví dụ ở cột cuối là cách nhận ra khái niệm trong RoomCraft.

| Thuật ngữ | Nghĩa và công dụng | Dấu hiệu trong dự án |
|---|---|---|
| Asset / instance | Mẫu dùng lại / một lần đặt mẫu | Hai sofa có thể cùng `assetId` và khác `objectId` |
| Scene / preset | Cảnh đang chỉnh / cấu hình phòng mẫu | Japandi Living Room |
| Transform / pivot | Bộ biến đổi / điểm làm tâm xoay hoặc co giãn | Vị trí, góc độ, tỷ lệ của ghế quanh tâm đáy |
| Vertex / edge / face | Đỉnh / cạnh / mặt | Ba đỉnh và ba cạnh bao một mặt tam giác |
| Mesh / submesh | Lưới hình / phần lưới xử lý riêng | Đệm và chân sofa có thể có vật liệu khác nhau |
| Topology / winding | Quan hệ nối đỉnh / thứ tự quấn đỉnh | Đổi hai chỉ số đảo chiều mặt |
| Normal / tangent | Pháp tuyến / tiếp tuyến | Hướng vuông góc / dọc theo bề mặt cong |
| UV / texel | Tọa độ lấy ảnh / phần tử ảnh texture | UV của vải dẫn tới vị trí lấy mẫu |
| Material / albedo | Thuộc tính bề mặt / màu phản xạ nền | Màu gỗ trước khi tính ánh sáng |
| Diffuse / specular / emissive | Tán xạ / phản xạ bóng / tự phát sáng | Bề mặt tường, điểm lóe, phần đèn sáng |
| Local / world / view space | Hệ riêng của vật / của phòng / của mắt | Một đỉnh có ba bộ tọa độ ở ba bước |
| Clip space / NDC | Không gian trước phép chia phối cảnh / tọa độ thiết bị chuẩn hóa | `gl_Position`, rồi chia XYZ cho w |
| Viewport / frustum | Vùng hiển thị / thể tích nhìn | Panel 3D và vùng không gian camera nhìn thấy |
| FOV (field of view) | Góc mở camera | Góc mở dọc trong phép chiếu phối cảnh |
| Context / state | Ngữ cảnh đồ họa / trạng thái lệnh vẽ | Context do FreeGLUT tạo, depth test bật/tắt trong đó |
| Shader / GLSL | Chương trình trên GPU / ngôn ngữ viết shader OpenGL | `mesh.vert` biến đổi đỉnh, `mesh.frag` tính màu |
| Attribute / uniform | Dữ liệu theo đỉnh / tham số dùng chung cho lệnh vẽ | Normal của đỉnh / ma trận camera |
| VBO / EBO / VAO | Vertex Buffer / Element Buffer / Vertex Array Object | Dữ liệu đỉnh / chỉ số / cấu hình đọc và liên kết |
| Rasterization / fragment | Phủ tam giác lên lưới mẫu / ứng viên ghi pixel | Nhiều mặt có thể tạo fragment cho cùng pixel |
| Depth test / face culling | So chiều sâu / loại mặt theo hướng | Phân xử vật trước/sau và xử lý mặt trước/sau |
| Blending | Trộn màu nguồn với đích | Dùng khi ghép lớp hiển thị có alpha |
| FBO (framebuffer object) | Đích vẽ có attachment gắn vào | Texture màu viewport và bộ đệm chiều sâu |
| MSAA / resolve | Multisample anti-aliasing / gộp mẫu | Khử răng cưa ở mép rồi lấy texture để hiện trong UI |
| PCF (percentage-closer filtering) | Lọc kết quả so chiều sâu ở các vị trí lân cận | Làm mềm biên bóng mặt trời |
| sRGB / linear | Mã hóa màu hiển thị / giá trị tuyến tính theo ánh sáng | Tính chiếu sáng trước khi chuyển ra giá trị hiển thị |
| Picking / gizmo | Chọn đối tượng / tay nắm biến đổi | Click chọn và kéo mũi tên trục |
| AABB / OBB | Axis-aligned / oriented bounding box | Hộp theo trục thế giới / hộp quay theo vật |
| SAT (separating axis theorem) | Định lý trục phân cách | Thử xem khoảng chiếu hai hộp có tách không |
| Snapshot / dirty | Ảnh chụp trạng thái / có thay đổi so với mốc lưu | Undo và dấu sao tiêu đề |
| Cache / fallback | Vùng giữ kết quả dùng lại / phương án thay khi thiếu | Cache mesh dùng chung và texture caro |
| RAII | Resource Acquisition Is Initialization, quản lý tài nguyên theo vòng đời đối tượng | Destructor giải phóng handle, move chuyển quyền sở hữu |
| Fixture / smoke test | Dữ liệu kiểm thử có chủ đích / phép thử nhanh đường chạy chính | OBJ thiếu normal và chế độ `--m3-smoke-test` |
| Frame time / FPS | Thời gian một khung / số khung mỗi giây | Dùng cùng cấu hình khi so hiệu năng |

[Bài toán tọa độ](02-fundamentals/coordinates-and-camera.md) · [Pipeline OpenGL](03-opengl/rendering.md) · [Bảng tra nguồn chính thống](references.md)
