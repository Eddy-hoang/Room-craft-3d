# Nguồn đọc và cách đối chiếu

Dùng đặc tả để trả lời “OpenGL quy định gì?”, manual để kiểm thao tác công cụ và mã của checkout để trả lời “RoomCraft thực hiện nhánh nào?”. Các trang hướng dẫn có thể dùng framework hoặc phiên bản khác với dự án.

| Câu hỏi khi tra cứu | Nguồn ngoài | Nơi đối chiếu trong repo |
|---|---|---|
| OpenGL 3.3 Core quy định clipping, rasterization, depth, framebuffer ra sao? | [Khronos OpenGL 3.3 Core Specification](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf) | [Renderer](../src/graphics/Renderer.cpp), [Framebuffer](../src/graphics/Framebuffer.cpp) |
| Tham số count, type và indices của lệnh vẽ có ý nghĩa gì? | [Khronos OpenGL Reference — glDrawElements](https://registry.khronos.org/OpenGL-Refpages/gl4/html/glDrawElements.xhtml) | [Mesh::draw](../src/graphics/Mesh.cpp) |
| Nên hình dung mô hình, camera và phép chiếu như thế nào? | [LearnOpenGL — Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems) | [Bài tính từng điểm](02-fundamentals/coordinates-and-camera.md) |
| Export OBJ có những thiết lập gì? | [Blender Manual — Wavefront OBJ](https://docs.blender.org/manual/en/latest/files/import_export/obj.html) | [save_and_export](../blender/scripts/common.py) |
| Normals, unwrap và UV map nằm ở đâu trong Blender? | [Blender Manual — Meshes](https://docs.blender.org/manual/en/latest/modeling/meshes/index.html) | [Quy trình và bảng kiểm kê](04-blender/asset-workflow.md) |
| Ai nhận sự kiện cửa sổ và ai nạp hàm OpenGL? | [FreeGLUT Project](https://github.com/FreeGLUTProject/freeglut), [GLAD v0.1.36](https://github.com/Dav1dde/glad/tree/v0.1.36) | [Window](../src/core/Window.cpp) |
| GLM triển khai phép toán và Dear ImGui ghép backend ở đâu? | [GLM](https://github.com/g-truc/glm), [Dear ImGui](https://github.com/ocornut/imgui) | [Camera](../src/graphics/Camera.cpp), [Application](../src/core/Application.cpp) |
| Thành phần nào đọc file 3D và giải mã ảnh? | [Assimp](https://github.com/assimp/assimp), [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h) | [ModelLoader](../src/assets/ModelLoader.cpp), [Texture](../src/graphics/Texture.cpp) |
| Tên preset, schema và tùy chọn lọc test hoạt động thế nào? | [CMake Presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html), [CTest](https://cmake.org/cmake/help/latest/manual/ctest.1.html) | [CMakePresets.json](../CMakePresets.json), [CMakeLists.txt](../CMakeLists.txt) |

Bản ghim dependency thực tế nằm trong [CMake](../CMakeLists.txt) và [vcpkg.json](../vcpkg.json). Thông tin xuất xứ và quyền sử dụng đi cùng tài nguyên tại [Asset Licenses](ASSET_LICENSES.md) và [Third-party notices](../licenses/THIRD_PARTY_NOTICES.txt).
