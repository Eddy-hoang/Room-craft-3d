# 11 · Trình bày và bảo vệ bằng một ví dụ có thể lặp lại

**Trước khi đọc** Hoàn thành [bài bố trí phòng](../08-user-guide/first-room.md) và biết mở [sơ đồ hệ thống](../06-system-design/architecture.md). Chuẩn bị sẵn một bản sao phòng đã lưu và một góc nhìn dễ thấy sofa.

## Kịch bản khoảng sáu phút

| Thời lượng gợi ý | Trên màn hình | Ý cần trình bày |
|---|---|---|
| 0:00–0:40 | Mở Japandi rồi chuyển Top View | Người dùng cần thử vị trí đồ theo mét và xem cùng bố cục từ nhiều góc. |
| 0:40–1:40 | Thêm, nhân đôi và di chuyển một sofa | Catalog cung cấp mẫu, mỗi lần đặt có object ID và transform riêng. Chỉ ra pivot tâm đáy. |
| 1:40–2:40 | Xem OBJ, MTL và bản nguồn Blender | Giải thích bước đổi Z-up sang Y-up, vai trò UV và lý do dùng ID thay cho đường dẫn khi lưu phòng. |
| 2:40–3:40 | So solid, wireframe, hướng đèn và bóng | Chọn một đỉnh để kể đường từ model/view/projection đến pixel. Giải thích một điểm sáng trên vải theo normal và hướng đèn. |
| 3:40–4:40 | Kéo đồ vượt biên rồi thử Prevent Invalid | Phân biệt phép chọn bằng tia với phép kiểm giao hai hộp. Nêu một trường hợp xấp xỉ hộp chưa sát hình thật. |
| 4:40–5:30 | Save As, Undo sau một sửa đổi và mở lại | Một tệp JSON chứa mô tả cảnh, loader xác thực rồi thay thế cảnh đang làm. |
| 5:30–6:00 | Mở bảng kiểm thử hoặc chạy test chọn lọc | Nói rõ test nào đọc pixel thật, test nào thuần CPU và phần nào cần người dùng quan sát. |

Nếu thời gian ngắn, dùng riêng chiếc sofa để nối cả ba luận điểm: cùng một mẫu có nhiều lần đặt, cùng một bố trí có nhiều ảnh camera, và mỗi lần bấm Save tạo một mô tả có thể dựng lại. [Ví dụ Japandi](../../examples/JapandiLivingRoom.roomcraft)

## Câu hỏi phản biện và câu trả lời tham khảo

**1. Vì sao nhân ma trận theo thứ tự Projection × View × Model?** Ta dùng vector cột. Đỉnh cần được đặt vào phòng trước, sau đó mới mô tả từ mắt người quan sát rồi chiếu lên khung nhìn. Ví dụ ghế quay quanh pivot riêng nếu quay trước khi dời. Dời trước khi quay có thể làm ghế chạy thành một cung quanh gốc phòng. Phép chia cho clip w làm vật phối cảnh xa trông nhỏ. [Transform](../../src/scene/Transform.cpp) · [mesh.vert](../../assets/shaders/mesh.vert)

**2. Nếu chỉ phát ảnh chụp của phòng thì mất điều gì?** Ảnh giữ màu tại pixel của một camera. Nó không giữ khoảng cách thực của hai đồ vật, ID ghế hoặc các mặt bị khuất. Tệp .roomcraft lưu kích thước, transform, camera, ánh sáng và tham chiếu asset. Từ đó có thể thay camera hoặc đặt lại ghế rồi dựng một ảnh khác. [ProjectData](../../include/roomcraft/persistence/ProjectData.hpp)

**3. Vì sao phải giữ dữ liệu CPU sau khi đã upload GPU?** GPU dùng VAO/buffer để vẽ nhanh. CPU cần hộp bao và tam giác để tính điểm chọn, thống kê và kiểm vị trí. GpuAsset giữ cpuData, điều này dùng thêm bộ nhớ nhưng tránh phải đọc ngược dữ liệu GPU mỗi lần click. [GpuAsset](../../include/roomcraft/assets/AssetManager.hpp) · [PickingSystem](../../src/systems/PickingSystem.cpp)

**4. Vì sao chân ghế dựng bằng khối hộp mà bình gốm lại dùng mặt tròn xoay?** Khối hộp mô tả tốt các mặt phẳng. Mặt tròn xoay chỉ cần biên dạng bán kính theo chiều cao để sinh cả thân bình. Với lưng ghế cong theo hai chiều thì patch Bézier cho phép điều chỉnh độ cong bằng lưới điểm điều khiển. Độ chia tăng giúp bề mặt mượt và cũng tăng số mặt phải xử lý. [Bài hình học](../02-fundamentals/procedural-geometry.md)

**5. Vì sao ảnh gỗ đúng trong Blender nhưng ngược trong editor?** Tách hai bước: kiểm UV trong OBJ bằng ảnh bất đối xứng, sau đó kiểm thứ tự hàng ảnh khi giải mã. Dự án giữ UV nhập và lật dọc ảnh ở stb. Đổi quy ước ở cả hai nơi có thể làm kết quả trái dự kiến. Một ảnh gỗ đối xứng dễ che giấu lỗi này. [Texture](../../src/graphics/Texture.cpp) · [Fixture](../../tests/fixtures/asymmetric_uv.png)

**6. VAO, VBO và EBO có thể thay thế nhau không?** Chúng cung cấp thông tin khác nhau cho một draw call. VBO giữ các byte mô tả đỉnh, EBO giữ chỉ số và VAO ghi cách lấy các trường ấy. Nếu EBO hợp lệ nhưng stride sai, driver vẫn có thể vẽ hình méo vì nó lấy nhầm vị trí hoặc normal. [Mesh](../../src/graphics/Mesh.cpp)

**7. Vì sao phòng có chiều sâu cần cả depth buffer lẫn shadow map?** Depth buffer của camera chọn bề mặt gần người xem. Shadow map ghi chiều sâu từ phía đèn, trả lời ánh sáng có đến được điểm đang thấy hay bị vật khác chắn. Một mặt có thể hiện rõ trước camera nhưng nằm trong bóng. [ShadowMap](../../src/graphics/ShadowMap.cpp) · [mesh.frag](../../assets/shaders/mesh.frag)

**8. Bóng dưới chân ghế có phải tất cả đều do shadow map?** Pass bóng chính phục vụ mặt trời. Shader còn có hệ số làm tối môi trường gần chân tường và một phép xấp xỉ tiếp xúc theo footprint cho một số vật ở sàn. Tắt một nhánh rồi so cùng camera sẽ phân biệt các đóng góp. Hệ này không mô phỏng toàn bộ đường truyền ánh sáng như một renderer dò tia. [computeFloorContactShadow và computeSunVisibility](../../assets/shaders/mesh.frag)

**9. Làm sao chọn đúng chiếc bàn nhìn qua một khoảng trống của ghế?** Dựng tia từ near/far bằng ma trận camera nghịch đảo. AABB giúp loại nhanh vật ở xa tia. Với ứng viên còn lại, kiểm tam giác từng phần rồi chọn giao điểm gần nhất, có xét tường đang hiện. Tia lọt giữa hai chân có thể chạm vật phía sau. [Thuật toán tương tác](../07-implementation/interaction-algorithms.md)

**10. Hai hộp AABB chạm nhau có đủ để kết luận hai mẫu xuyên nhau không?** Khi vật xoay chéo, hộp bám trục thế giới chứa cả khoảng trống. Code lọc AABB rồi thử OBB bằng SAT và dung sai. OBB vẫn chỉ là hộp xấp xỉ, nên em sẽ giới thiệu tính năng là kiểm bố trí bằng hộp bao với ngoại lệ cho thảm. [CollisionSystem](../../src/systems/CollisionSystem.cpp)

**11. Mở file lỗi ở vật cuối có làm mất 19 vật cũ đang thiết kế không?** Loader parse và validate một bản ứng viên toàn phần trước. Chỉ sau khi dựng được scene lẫn camera, ProjectManager mới nhận kết quả. Chứng minh bằng tệp sai ID hoặc schema và so trạng thái dự án trước/sau. [ProjectManager](../../src/persistence/ProjectManager.cpp) · [PersistenceTests](../../tests/unit/PersistenceTests.cpp)

**12. Vì sao Undo không lưu riêng mỗi chuyển động một pixel?** Ý định người dùng là một lần kéo. Transform đầu được giữ để Esc hoặc phục hồi khi bố trí bị chặn. Sau khi xác nhận thay đổi, editor ghi một snapshot đại diện cho cả thao tác. Nếu ghi từng frame, người dùng phải Undo nhiều lần và tốn RAM sao chép scene. [Xác nhận kéo](../../src/editor/RoomEditor.cpp#L830)

**13. Có thể khẳng định hỗ trợ 5.000 vật với FPS ổn định không?** Giới hạn dung lượng tệp và số vật phục vụ xác thực dữ liệu. Để đưa ra kết luận hiệu năng, cần ghi cấu hình, độ phức tạp mẫu, viewport, MSAA và bóng cùng số đo CPU, GPU, wall-clock theo phân vị. Đọc benchmark trong code giúp trình bày phương pháp; chỉ công bố số khi đã chạy trên cấu hình xác định. [Phương pháp kiểm thử](../09-testing/verification.md)

**Tóm tắt và tự kiểm tra.** Tập trả lời trong 30 giây câu “Em biết điều đó bằng cách nào?”. Với một câu trên, nêu đúng một thao tác minh họa, một hàm triển khai và một giới hạn của bằng chứng.
