# 4 · Theo dấu chiếc sofa từ Blender đến viewport

**Trước khi đọc** Ôn [đỉnh, mặt, pháp tuyến và ma trận model](../02-fundamentals/coordinates-and-camera.md). Muốn xem mô hình đã xuất chỉ cần trình đọc văn bản. Muốn chỉnh bản nguồn cần Blender.

## Ba việc khác nhau khi dựng mẫu

Trong Blender, **Object Mode** thao tác với cả vật như dịch một đệm ghế. **Edit Mode** thay đổi đỉnh, cạnh và mặt của mesh. **Topology** là cách các đỉnh và cạnh nối nhau, quyết định mặt nào biến dạng hoặc được làm mượt cùng nhau. *Origin* là gốc riêng của object. *Pivot point* là tâm dùng cho thao tác xoay hay scale, có thể chọn khác origin. Khi đưa vào editor, bộ chuẩn hóa lấy tâm đáy của **toàn bộ mẫu** để sofa nhiều bộ phận đứng đúng trên sàn.

UV giống như trải vỏ hộp ra tờ giấy rồi đánh dấu vị trí từng góc trên ảnh. *Unwrap* là phép tạo bản trải đó. Hãy chọn đường cắt (seam) ở cạnh ít thấy, xem ảnh caro để nhận biết ô bị kéo dài. UV khác nhau ở hai phía seam là bình thường. Pháp tuyến hướng ra ngoài giúp chiếu sáng ổn định. Thêm cạnh ở chỗ làm thay đổi đường viền hoặc độ cong nhìn thấy, vì mỗi tam giác xuất thêm cũng làm tăng công khi chọn chính xác bằng chuột. Script có cả ánh xạ UV theo mặt hộp và chiếu từ trên cho bề mặt phẳng. [common.py](../../blender/scripts/common.py)

## Kiểm kê nguồn và kết quả xuất

Đã mở **từng tệp** bằng Blender 5.2.3 LTS ở chế độ background, tắt auto-exec, đếm object kiểu MESH trong scene và số object có ít nhất một lớp UV. Hai cột cuối đếm dòng `v` và `f` trong OBJ hiện có. Đỉnh OBJ là vị trí nguồn. Số bản ghi đỉnh sau import có thể khác do tách pháp tuyến hoặc UV. Có lớp UV chưa chứng minh cách trải ảnh đẹp trên mọi mặt.

| Tệp nguồn | Mesh | Có UV | Vị trí OBJ | Mặt OBJ |
|---|---:|---:|---:|---:|
| [modern_sofa.blend](../../blender/source/modern_sofa.blend) | 16 | 16 | 2350 | 4636 |
| [modern_bed.blend](../../blender/source/modern_bed.blend) | 11 | 11 | 1939 | 3720 |
| [gaming_chair.blend](../../blender/source/gaming_chair.blend) | 25 | 25 | 1788 | 3476 |
| [computer_setup.blend](../../blender/source/computer_setup.blend) | 15 | 14 | 1022 | 1784 |
| [indoor_plant.blend](../../blender/source/indoor_plant.blend) | 52 | 52 | 1284 | 2360 |
| [floor_lamp.blend](../../blender/source/floor_lamp.blend) | 7 | 7 | 840 | 1656 |
| [wardrobe.blend](../../blender/source/wardrobe.blend) | 13 | 13 | 960 | 1868 |
| [minimalist_carpet.blend](../../blender/source/minimalist_carpet.blend) | 1 | 1 | 96 | 188 |

**Thử sinh lại trong thư mục tạm.** Đã chạy `generate_all.py` bằng Blender 5.2.3 với bản sao các script và bảng MTL hiện có. Kết quả gồm 8 BLEND, 8 OBJ, 8 MTL và 11 PNG. Số tam giác từng mẫu khớp bảng trên. Bốn OBJ có cùng SHA-256 với bản trong repo. Khi so theo vật liệu, vị trí, UV và pháp tuyến của từng góc tam giác, cho phép đổi đỉnh bắt đầu nhưng giữ chiều quấn, bảy mẫu khớp. Với Computer Setup, vị trí và UV khớp, còn **6 tam giác thuộc `ComputerMatteDark` khác pháp tuyến**. Mức ảnh hưởng đến hình ảnh vẫn chưa được kiểm chứng.

## Quy trình làm lại hoặc thêm một mẫu

1. **Dựng thử trong bản sao.** Mở sofa, chọn riêng một đệm, dùng Tab để xem topology. Trong Blender, sàn là XY, trục đứng là Z. Đặt theo mét, kiểm tra kích thước tổng và hướng mặt trước bằng một chi tiết bất đối xứng. Script dựng sofa cho biết phần nào dùng cùng vật liệu. [create_sofa.py](../../blender/scripts/create_sofa.py)
2. **Chuẩn bị màu.** Đặt tên vật liệu ổn định. OBJ lưu hình học và tham chiếu `mtllib`, nhóm `usemtl` chọn vật liệu theo tên. MTL lưu màu khuếch tán `Kd`, màu phản xạ `Ks`, độ bóng `Ns` và tên ảnh `map_Kd`. Ảnh PNG chứa texel. Ví dụ MTL sofa trỏ đến `sofa_fabric_beige.png` và `oak_wood.png`. Các node phức tạp trong Blender cần được quy về những dữ liệu importer đọc được. [OBJ sofa](../../assets/models/sofa/modern_sofa.obj) · [MTL sofa](../../assets/models/sofa/modern_sofa.mtl)
3. **Xuất.** File → Export → Wavefront OBJ. Dùng scale 1, Forward −Z, Up Y, bật UV, normals, materials, apply modifiers và triangulation, dùng đường dẫn tương đối. Phòng đích có sàn XZ và Y hướng lên. Để exporter đổi cơ sở trục một lần. `save_and_export` lưu cả bản .blend lẫn bộ OBJ/MTL. Khi có `preserve_materials` và MTL đã tồn tại, script giữ bảng màu đã hiệu chỉnh. FBX và glTF có khả năng mang cấu trúc cảnh phong phú hơn, nhưng cấu hình Assimp FetchContent của dự án chỉ bật importer OBJ. [Thiết lập export](../../blender/scripts/common.py#L300) · [CMake](../../CMakeLists.txt)
4. **Đăng ký mẫu mới.** Đặt bộ xuất dưới `assets/models/`, đăng ký một `CatalogEntry` với ID riêng, loại Imported, đường dẫn OBJ, đơn vị, kích thước tham khảo, tác giả và giấy phép. Sao chép file đơn thuần chưa tạo mục trong thư viện. Sau khi thay danh mục, build lại. Với mẫu đã đăng ký, đồng bộ bản runtime cạnh EXE trước khi dùng **Tools → Asset Inspector → Reload Asset**. [FurnitureCatalog](../../src/assets/FurnitureCatalog.cpp) · [Giấy phép tài nguyên](../ASSET_LICENSES.md)
5. **Nhập trên CPU.** Assimp triangulate, gộp đỉnh giống nhau, tạo smooth normals khi cần và kiểm tra scene. `processAssimpNode` tích lũy transform cha/con, bake vào đỉnh và normal rồi để transform cục bộ của phần đã bake ở identity. `AssetNormalizer::normalize` áp đơn vị và đáy chung. Thiếu UV thì loader dùng (0,0). Thiếu toàn bộ tam giác hợp lệ là lỗi import. [ModelLoader](../../src/assets/ModelLoader.cpp) · [AssetNormalizer](../../src/assets/AssetNormalizer.cpp)
6. **Vẽ thử.** `AssetManager::uploadCpuAssetToGpu` tạo mesh GPU cho từng phần, nhờ `TextureManager` tìm ảnh. Shader lấy UV và vật liệu để tô màu. Thêm hai bản cùng mẫu, xoay một bản. Cả hai phải có đáy đúng cao độ, vân không lật và kích thước hợp lý so với cửa đi. [AssetManager](../../src/assets/AssetManager.cpp) · [Quá trình vẽ](../03-opengl/rendering.md)

Muốn sinh lại cả bộ từ PowerShell ở gốc **bản sao làm việc**, chạy `blender --background --factory-startup --python blender/scripts/generate_all.py` với Blender trên PATH. Lệnh ghi các tệp nguồn và tệp xuất. Để xem bộ hiện có chỉ cần mở `.blend`. [Script điều phối](../../blender/scripts/generate_all.py) · [Hướng dẫn Blender](../BLENDER_GUIDE.md)

| Triệu chứng | Kiểm tra phân biệt nguyên nhân |
|---|---|
| Sofa nằm nghiêng hoặc cao gấp 100 lần | So kích thước ở Blender, OBJ và Asset Inspector. Kiểm tra export axes, scale và unitScale trong catalog. |
| Hình đúng, hoa văn lộn ngược | Dùng ảnh UV bất đối xứng. Loader giữ UV, stb lật dọc ảnh một lần. Lật cả hai nơi sẽ đảo kết quả. |
| Chỉ hiện màu trơn hoặc caro | Xem `usemtl → newmtl → map_Kd` và file cạnh OBJ. Không khai báo texture có thể dùng màu trơn, đường dẫn texture lỗi có thể kích hoạt ảnh thay thế. |
| Sửa nguồn nhưng ảnh không đổi | Kiểm tra đúng OBJ/PNG trong thư mục assets được EXE tìm thấy và cache liên quan. Đóng mở lại ứng dụng để thử với cache mới. |

**Tóm tắt và tự kiểm tra.** Ba điểm bàn giao có thể kiểm độc lập là bản dựng Blender, bộ tệp xuất và dữ liệu runtime. Vì sao ghế có hình đúng nhưng mất riêng màu của một đệm? Hãy lần đúng tên vật liệu từ OBJ sang MTL trước khi sửa shader.
