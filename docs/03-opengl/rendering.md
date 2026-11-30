# 3 · GPU vẽ một khung hình của Room Editor

**Trước khi đọc** Cần biết [mesh và phép chiếu](../02-fundamentals/coordinates-and-camera.md). Theo dõi một chân ghế từ mảng đỉnh đến pixel để hiểu vai trò của từng thành phần.

## Tạo nơi để vẽ

**CPU** chạy C++, xử lý file, input và danh sách đồ. **GPU** thực hiện cùng chương trình trên nhiều đỉnh và nhiều mẫu bề mặt. OpenGL là API giữa chương trình và driver. **Context** là ngữ cảnh chứa trạng thái và các tài nguyên OpenGL. `Window::initialize` yêu cầu 3.3 Core, màu RGBA, bộ đệm sâu và hai buffer hiển thị. Sau `glutCreateWindow`, `initGladAndQueryGpu` nạp hàm, đọc vendor/renderer/phiên bản, bật depth test. Có cửa sổ chưa đủ để kết luận bộ shader đã biên dịch thành công. [Window](../../src/core/Window.cpp) · [Shader](../../src/graphics/Shader.cpp)

OpenGL là **state machine** (máy trạng thái). Lệnh vẽ dùng chương trình, VAO, framebuffer và chế độ depth/culling đang bind hoặc enable tại thời điểm gọi. Một pass (lượt vẽ phục vụ một mục tiêu) quên khôi phục viewport có thể làm cả phòng bị co bằng thumbnail ở pass sau.

## Từ dữ liệu C++ đến draw call

| Thành phần | Nó chứa gì? | Ví dụ từ mesh nội thất |
|---|---|---|
| VBO, Vertex Buffer Object | Dãy byte của các đỉnh | Từng `Vertex` chứa position 3 số, normal 3 số, texCoord 2 số |
| EBO, Element Buffer Object | Thứ tự chỉ số vào dãy đỉnh | Sáu chỉ số có thể dựng hai tam giác chung cạnh |
| VAO, Vertex Array Object | Cấu hình đọc thuộc tính và liên kết với bộ chỉ số | Location 0, 1, 2 lần lượt đọc vị trí, pháp tuyến, UV |
| Attribute | Giá trị lấy theo từng đỉnh | Hai đỉnh có thể có hai UV khác nhau |
| Uniform | Tham số chương trình ổn định trong một lệnh vẽ | `uModel` đổi khi vẽ chiếc ghế thứ hai, `uView` phụ thuộc camera |
| Draw call | Lệnh yêu cầu GPU vẽ | `Mesh::draw` bind VAO rồi gọi `glDrawElements` với kiểu chỉ số `GL_UNSIGNED_INT` |

`Mesh::create` kiểm tra dữ liệu, tạo buffer, upload rồi cấu hình `glVertexAttribPointer` theo khoảng cách giữa các bản ghi (stride) và vị trí trường (offset). Vẽ lại cùng mẫu dùng lại các buffer. Nếu stride sai, GPU vẫn có thể đọc được byte nhưng diễn giải tọa độ như màu hoặc pháp tuyến. [Mesh::create và Mesh::draw](../../src/graphics/Mesh.cpp) · [Vertex](../../include/roomcraft/graphics/Vertex.hpp)

```mermaid
flowchart TD
  A["Mesh và chỉ số"] --> B["Vertex shader"]
  B --> C["Ghép và cắt tam giác"]
  C --> D["Rasterization và nội suy"]
  D --> E["Fragment shader"]
  E --> F["Kiểm tra độ sâu và ghi FBO"]
  F --> G["Resolve nếu dùng MSAA"]
  G --> H["ImGui hiển thị ảnh viewport"]
```

Đọc từ trên xuống. Hai ô shader là chương trình GLSL do dự án viết. Driver xử lý ghép/cắt và rasterization (xác định các mẫu bị tam giác phủ). **Fragment** là ứng viên ghi lên một vị trí trong buffer, một pixel có thể nhận nhiều ứng viên. Sơ đồ biểu diễn kết quả logic, driver có thể thực hiện kiểm tra độ sâu sớm. [mesh.vert](../../assets/shaders/mesh.vert) · [mesh.frag](../../assets/shaders/mesh.frag) · [Framebuffer](../../src/graphics/Framebuffer.cpp)

## Đọc hai dòng GLSL trong ngữ cảnh

```glsl
vec4 world = uModel * vec4(aPos, 1.0);
// Các đầu ra dùng cho chiếu sáng được tính giữa hai dòng này.
gl_Position = uProjection * uView * world;
```

`world` còn có đơn vị mét. Fragment shader cần vị trí này để tính hướng và khoảng cách tới đèn. `gl_Position` là kết quả trong clip space mà bộ cắt hình cần. Hai góc camera khác nhau thay đổi `gl_Position` của cùng đỉnh, trong khi vị trí của chân ghế trong phòng vẫn giữ nguyên. [Đoạn shader gốc](../../assets/shaders/mesh.vert)

Khi build EXE, CMake chép file GLSL như tài nguyên. **Lúc chạy**, `Shader::loadFromFiles` đọc nguồn rồi `loadFromSource` biên dịch riêng vertex/fragment và link thành một program. Lỗi cú pháp được báo ở compile stage. Hai stage hợp lệ nhưng khai báo đầu vào/ra mâu thuẫn có thể lỗi ở link. Code đọc log driver và chỉ thay program cũ sau khi bản mới link thành công. Nó gán texture diffuse và shadow vào hai texture unit khác nhau vì chúng dùng hai kiểu sampler khác nhau. [Shader::loadFromSource](../../src/graphics/Shader.cpp#L52)

Ví dụ nội suy: giả sử ba đỉnh có màu đỏ, lục và lam, cùng giá trị clip $w$. Với các trọng số diện tích $\lambda_i$ của điểm đang xét, màu $C$ là

$$
C=\lambda_0 C_0+\lambda_1 C_1+\lambda_2 C_2,\quad \lambda_0+\lambda_1+\lambda_2=1.
$$

Ở tâm tam giác, ba trọng số đều bằng $1/3$ nên mỗi kênh RGB nhận $1/3$. Khi các đỉnh có $w$ khác nhau, GPU mặc định nội suy có hiệu chỉnh phối cảnh cho các đầu ra `smooth`, cần thiết để UV không trượt trên mặt nghiêng. Cặp shader `basic` minh họa nội suy màu. [basic.vert](../../assets/shaders/basic.vert) · [basic.frag](../../assets/shaders/basic.frag)

## Từ vật liệu đến màu

**Texture** là ảnh dùng làm dữ liệu bề mặt. UV là cặp tọa độ trên ảnh. *Sampling* lấy mẫu ảnh theo UV, bộ lọc có thể trộn nhiều texel (phần tử ảnh) gần nhau. Ví dụ một mặt bàn chia sẻ ảnh vân gỗ nhưng mỗi đỉnh có UV khác nhau. Mipmap là chuỗi ảnh thu nhỏ giúp lấy mẫu khi vật ở xa. `Texture` lật hàng ảnh khi giải mã, tạo mipmap cho ảnh nạp từ file. `ModelLoader` giữ UV nhập vào. Vật liệu mang màu nền, đường dẫn ảnh diffuse, màu phản xạ và độ bóng. Mesh không có ảnh vẫn có thể dùng màu vật liệu. [Texture](../../src/graphics/Texture.cpp) · [ModelLoader](../../src/assets/ModelLoader.cpp)

**Ambient** gợi ánh sáng môi trường, giữ vùng khuất có độ sáng nền. **Diffuse** mô tả ánh sáng tán xạ theo góc tới. **Specular** tạo điểm lóe phụ thuộc hướng mắt. Với các vector đơn vị $n,l,v$ là pháp tuyến, hướng tới đèn và hướng tới mắt, Blinn–Phong dùng hướng nửa góc $h$:

$$
h=\frac{l+v}{\|l+v\|},\quad D=\max(n\cdot l,0),\quad S=\max(n\cdot h,0)^s.
$$

$s$ là số mũ độ bóng. Nếu cả đèn và mắt thẳng theo pháp tuyến thì $D=S=1$. Khi $n\cdot h=0.5$ và $s=4$, $S=0.0625$. Tăng $s$ thu hẹp vùng lóe. Phong cổ điển so hướng phản xạ với hướng mắt. Hàm `illuminate` của dự án dùng $h$, bỏ đóng góp trực tiếp khi mặt quay khỏi đèn. Nhánh editor còn hiệu chỉnh phản xạ, ánh môi trường và nén dải sáng trước khi chuyển sang màu hiển thị. Đèn điểm dùng khoảng cách $d$ với hệ số hằng, tuyến tính, bậc hai $(a,b,c)$:

$$
I(d)=I_0/\max(a+bd+cd^2,0.001).
$$

Với cường độ $I_0=1$, $d=2$ m và $(1,0.5,0.25)$ còn $1/3$. Mặt trời dùng hướng chung cho cả phòng. [Hàm main và illuminate](../../assets/shaders/mesh.frag) · [Renderer::applyLighting](../../src/graphics/Renderer.cpp)

## Các lượt vẽ và những trạng thái dễ nhầm

1. **Bóng từ mặt trời.** Khi có shader, bật sun và shadows, đồng thời đang xem solid, editor vẽ chiều sâu từ hướng đèn. `shadow_depth.vert` đưa đỉnh vào hệ tọa độ của đèn. Pass màu so độ sâu của điểm với bản đồ này. Shader dùng năm lần lấy mẫu so sánh có trọng số (PCF, lọc kết quả so sánh), cộng bias để giảm tự che bóng. Bias quá lớn làm bóng tách chân. [ShadowMap](../../src/graphics/ShadowMap.cpp) · [shadow_depth.vert](../../assets/shaders/shadow_depth.vert)
2. **Phòng và đồ.** `SceneRenderer` đồng bộ mesh phòng, vẽ nền studio, sàn, tường nhìn thấy, các phần của vật và lớp đánh dấu. Lưới sàn trong `mesh.frag` được tính theo tọa độ thế giới. Shader `grid` vẽ các đường, còn `studio_bg` dùng tam giác phủ màn hình. Độ tối tiếp xúc dưới đồ và góc tường là xấp xỉ tính riêng trong shader. [SceneRenderer](../../src/graphics/SceneRenderer.cpp) · [grid.vert](../../assets/shaders/grid.vert) · [studio_bg.vert](../../assets/shaders/studio_bg.vert)
3. **Depth test** giữ mặt gần hơn tại mỗi mẫu. `Renderer::beginFrame` xóa depth cũ, dùng `GL_LESS` khi bật. **Face culling** loại mặt theo chiều quấn đỉnh. Pass bóng có thay đổi `GL_CULL_FACE` và phục hồi chế độ cũ. **Blending** trộn màu nguồn/đích, thường cần cho giao diện bán trong suốt. Chỉ ghi alpha qua `FragColor` chưa tạo được vật liệu kính trong suốt với thứ tự hiển thị đúng. [Renderer](../../src/graphics/Renderer.cpp) · [SceneRenderer](../../src/graphics/SceneRenderer.cpp)
4. **Framebuffer object (FBO)** cho phép vẽ ngoài màn hình vào texture màu RGBA8 và bộ đệm depth/stencil. **MSAA** là khử răng cưa nhiều mẫu: khi bật, nhiều mẫu tại mép tam giác được resolve về texture một mẫu. ImGui dùng texture này trong panel rồi backend OpenGL3 vẽ giao diện lên đích cuối. Đổi kích thước panel cần cập nhật FBO và aspect của camera. [RoomEditor::renderSceneToFramebuffer](../../src/editor/RoomEditor.cpp#L673) · [Application::renderInteractiveFrame](../../src/core/Application.cpp#L1369)

**Tóm tắt và tự kiểm tra.** Một model có thể cần nhiều draw call vì có nhiều phần và nhiều pass. Bật wireframe rồi trở về solid. Nếu giao diện vẫn hiện nhưng viewport đen, hãy chỉ ra ba nơi có thể quan sát riêng: kết quả compile/link shader, tính hoàn chỉnh của FBO và dữ liệu đỉnh/ma trận của draw call.
