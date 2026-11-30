# 6b · Khi thêm vật, kéo vật và mở tệp

**Trước khi đọc** Xem [sơ đồ thành phần](architecture.md). Ba luồng dưới đây làm rõ lúc nào trạng thái trong bộ nhớ thực sự thay đổi.

## Thêm một chiếc sofa

```mermaid
sequenceDiagram
  actor U as Người bố trí
  participant E as RoomEditor
  participant A as AssetManager
  participant C as CollisionSystem
  participant S as Scene
  U->>E: Add Furniture
  E->>A: getOrLoadAsset(assetId)
  A-->>E: GpuAsset hoặc lỗi
  opt Prevent Invalid và asset hợp lệ
    E->>C: validateCandidateObject tại vị trí spawn
    C-->>E: Kết quả biên phòng và giao nhau
  end
  alt Nạp và kiểm tra đạt
    E->>E: recordUndoBeforeEdit
    E->>S: addObject
    S-->>E: ObjectId mới
    E->>E: Chọn vật và cập nhật dirty, báo cáo
  else Nạp lỗi hoặc vị trí bị chặn
    E-->>U: Thông báo
  end
```

Đọc theo thời gian từ trên xuống. Một mẫu cached có thể trả về ngay. `PlacementSystem` tính vị trí gợi ý trước bước kiểm. Riêng cửa/cửa sổ, editor thử cả hai phía dọc tường Bắc. `Scene::addObject` còn kiểm tra catalog và transform trước khi tạo đối tượng. Chỉ khi nhận ID hợp lệ editor mới chọn ID đó. [RoomEditor::addFurnitureToScene](../../src/editor/RoomEditor.cpp#L594) · [PlacementSystem](../../src/systems/PlacementSystem.cpp) · [Scene](../../src/scene/Scene.cpp)

## Kết thúc một lần kéo

```mermaid
flowchart TD
  A["Bắt đầu trên viewport và lưu transform đầu"] --> B["Cập nhật preview theo chuột"]
  B --> C{"Esc?"}
  C -->|Có| X["Phục hồi transform"]
  C -->|Chưa| D{"Nhả chuột?"}
  D -->|Chưa| B
  D -->|Rồi| F{"Thay đổi được chấp nhận?"}
  F -->|Có thay đổi hợp lệ| H["Ghi một snapshot và đồng bộ dirty"]
  F -->|Bị chặn| X
  F -->|Không đổi| N["Kết thúc"]
  H --> N
  X --> N
```

Hình thoi là quyết định trong vòng xử lý input. `TransformController` giữ transform đầu thao tác, `ViewportInteraction` trả kết quả tương tác, `RoomEditor` so trước/sau và xử lý Prevent Invalid khi xác nhận. Nếu vật đã nằm ngoài phòng, luật cho phép bước sửa cải thiện ít nhất một tiêu chí mà không làm tiêu chí kia xấu đi (số vật va chạm và độ vượt biên). Nhờ vậy có đường đưa vật về phòng. Một cú kéo hợp lệ tạo một bước Undo dù chuột đã phát nhiều sự kiện. [ViewportInteraction](../../src/editor/ViewportInteraction.cpp) · [Xác nhận ở RoomEditor](../../src/editor/RoomEditor.cpp#L830) · [CollisionSystem](../../src/systems/CollisionSystem.cpp#L295)

## Từ tệp trên ổ đĩa tới cảnh đang làm việc

1. `ProjectManager::loadAndPrepareProject` kiểm đường dẫn, loại và kích thước file, đọc byte vào chuỗi. JSON là định dạng văn bản chứa object, array, chuỗi, số và giá trị logic. Parser giới hạn 16 MiB đầu vào, độ lồng 64, 250.000 node để giới hạn tài nguyên khi đọc. [JsonParseLimits](../../include/roomcraft/persistence/Json.hpp)
2. `ProjectSerializer::fromJsonString` diễn giải các trường thành `ProjectData`. `ProjectValidator::validate` kiểm format, phiên bản, giới hạn 5.000 vật, ID, asset, transform, camera và ánh sáng. Hai ghế cùng asset ID là bình thường, cùng object ID là lỗi. ID 64-bit được lưu dưới dạng chuỗi thập phân để tránh mất chữ số trong biểu diễn số JSON bằng double. [ProjectValidator](../../src/persistence/ProjectValidator.cpp) · [Định dạng dự án](../PROJECT_FORMAT.md)
3. Dựng Scene và Camera **ứng viên**. Chỉ khi đạt mọi bước, `openTransactional` mới chuyển dữ liệu kết quả và cập nhật đường dẫn/mốc lưu. Nếu mục thứ 20 bị lỗi thì 19 mục trước vẫn chưa được đưa vào phòng đang làm. “Giao dịch” ở đây là chuẩn bị rồi đổi trạng thái trong bộ nhớ. [ProjectManager](../../src/persistence/ProjectManager.cpp)
4. Khi lưu, `writeProjectFileSafe` kiểm dữ liệu, serialize, ghi tệp tạm cùng thư mục rồi kiểm kết quả ghi. Trên Windows, `MoveFileExW` thay đích. Lỗi ghi/thay tệp được trả về trước bước cập nhật mốc đã lưu. Hộp thoại **Unsaved Changes** chỉ tiếp tục hành động chờ sau khi lưu thành công, hoặc khi người dùng chọn Discard. [Xử lý lưu](../../src/persistence/ProjectManager.cpp#L72) · [Hộp thoại](../../src/editor/RoomEditor.cpp#L2175)

**Dirty** nghĩa là trạng thái cần lưu khác mốc đã lưu. `computeComparableStateSignature` chuẩn hóa tên dự án, camera và bộ đếm ID rồi mới so biểu diễn. Camera vẫn có trong tệp đã lưu, việc chỉ xoay góc nhìn không làm bố trí bị đánh dấu sửa. Snapshot Undo chứa room settings, objects, next ID và selection. Khi khôi phục, lịch sử giữ bộ đếm ID đủ lớn để tránh tái sử dụng ID. Các ngăn Undo/Redo là dữ liệu của phiên. [CommandHistory](../../include/roomcraft/systems/CommandHistory.hpp) · [Chữ ký so sánh](../../src/persistence/ProjectManager.cpp#L298)

**Tóm tắt và tự kiểm tra.** Lưu một phòng, thêm ghế và Undo về mốc cũ. Dự đoán dấu sao trên tiêu đề. Vì sao lưu camera vào file vẫn tương thích với việc bỏ camera ra khỏi phép so dirty?
