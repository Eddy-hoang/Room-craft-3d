# 2 · Từ một đỉnh của ghế đến một điểm trên màn hình

**Trước khi đọc** Xem ví dụ chiếc sofa ở [chương 1](../01-overview/introduction.md). Chuẩn bị giấy kẻ ô để tính thử một điểm.

## Điểm, hướng và bề mặt

Đồ họa máy tính tạo ảnh từ dữ liệu. Ảnh 2D là lưới các **pixel** (điểm ảnh). Cảnh 3D mô tả thêm chiều sâu nên có thể tạo nhiều ảnh 2D từ các camera khác nhau. **Vertex** là đỉnh, **edge** là cạnh nối hai đỉnh, **face** là mặt. **Polygon** là đa giác, **triangle** là trường hợp có ba cạnh. Một **mesh** (lưới hình học) chứa đỉnh và cách chúng nối thành các mặt. GPU có thể tô một tam giác ngay cả khi ba đỉnh của nó nằm ngoài các pixel đang được tô.

Một vector biểu diễn độ dời hoặc hướng. Với hai điểm $A=(1,0,1)$ và $B=(4,0,5)$ trong phòng, vector từ A đến B và độ dài là

$$
d=B-A=(3,0,4),\qquad \|d\|=\sqrt{d_x^2+d_y^2+d_z^2}=5.
$$

Ba thành phần là số mét theo X, Y, Z. Chia $d$ cho độ dài thu được hướng đơn vị $(0.6,0,0.8)$ dùng để bước đúng một mét. Hướng của vector độ dài bằng 0 không xác định. Đây là một lý do camera kiểm tra vị trí mắt và điểm nhìn. [Camera::lookAt](../../src/graphics/Camera.cpp)

**Tích vô hướng** (dot product) đo hai hướng cùng chiều đến đâu. Với hai hướng đơn vị $n$ (pháp tuyến, hướng vuông góc bề mặt) và $l$ (hướng đến đèn),

$$
n\cdot l=n_xl_x+n_yl_y+n_zl_z=\cos\theta.
$$

$\theta$ là góc giữa hai hướng. Mặt sàn có $n=(0,1,0)$, đèn ở hướng $l=(0,0.6,0.8)$ cho kết quả $0.6$. Đây là hệ số khuếch tán trước khi nhân màu và cường độ. Hướng vuông góc cho 0. [Hàm illuminate](../../assets/shaders/mesh.frag)

**Tích có hướng** (cross product) tạo vector vuông góc với hai cạnh. Với ba đỉnh $A=(0,0,0), B=(0,0,1), C=(1,0,0)$,

$$
n=\frac{(B-A)\times(C-A)}{\|(B-A)\times(C-A)\|}=(0,1,0).
$$

Đổi B và C làm pháp tuyến hướng xuống. Ba đỉnh thẳng hàng cho diện tích bằng 0. Khi hai tam giác cần pháp tuyến hoặc tọa độ ảnh khác nhau ở cạnh chung, chúng có thể cần hai bản ghi đỉnh ở cùng vị trí. [Vertex](../../include/roomcraft/graphics/Vertex.hpp) · [GeometryUtils](../../src/geometry/GeometryUtils.cpp)

## Vì sao cần đến ma trận 4 × 4?

*Local space* dùng gốc riêng của mẫu, trong dự án thường ở tâm đáy. *World space* dùng một gốc chung tại tâm sàn. Hệ tay phải có Y hướng lên và sàn trên XZ. Tọa độ thuần nhất thêm thành phần $w$. Điểm có $w=1$ để chịu tịnh tiến, hướng có $w=0$ để chỉ chịu phần tuyến tính. Ví dụ ma trận tịnh tiến $T$ theo $(2,0,3)$ cho

$$
T=\begin{pmatrix}1&0&0&2\\0&1&0&0\\0&0&1&3\\0&0&0&1\end{pmatrix},\quad
T(1,0,0,1)^T=(3,0,3,1)^T,\quad T(1,0,0,0)^T=(1,0,0,0)^T.
$$

Ký hiệu mũ $T$ bên cạnh vector ở đây chỉ phép chuyển vị để viết vector cột. Khi đặt đồ, ma trận model của dự án là

$$
p_w=T R_y R_x R_z S p_l .
$$

$p_l,p_w$ là điểm local và world. $S$ nhân tỷ lệ theo từng trục, $R_i$ quay quanh trục $i$, $T$ dời gốc. Tác dụng lên điểm từ phải sang trái. Với $p_l=(1,0,0,1)$, scale X gấp đôi, quay Y dương 90° và tịnh tiến $(2,0,3)$, lần lượt nhận $(2,0,0)$, $(0,0,-2)$ và $(2,0,1)$ mét. Đổi thứ tự sẽ làm vị trí tịnh tiến cũng bị quay hoặc co giãn. UI lưu góc theo độ, GLM nhận radian khi tạo ma trận quay. [Transform::getModelMatrix](../../src/scene/Transform.cpp)

Pháp tuyến cần tiếp tục vuông góc với bề mặt sau khi scale lệch trục. Gọi $A$ là phần tuyến tính 3 × 3 của model, phép biến đổi hướng pháp tuyến là

$$
n'=\operatorname{normalize}\big((A^{-1})^T n\big).
$$

Ví dụ $A=\operatorname{diag}(2,1,1)$, pháp tuyến ban đầu cùng hướng $(1,1,0)$ trở thành hướng $(0.5,1,0)$, vuông góc với tiếp tuyến đã biến đổi $(2,-1,0)$. Scale bằng 0 làm ma trận mất nghịch đảo. [AssetNormalizer](../../src/assets/AssetNormalizer.cpp) · [Renderer](../../src/graphics/Renderer.cpp)

## Camera biến 3D thành 2D như thế nào?

| Không gian | Câu hỏi mà tọa độ trả lời |
|---|---|
| Local → World | Đỉnh ở đâu so với ghế, rồi so với cả phòng? |
| World → View | Nếu mắt là gốc, đỉnh nằm bên trái, bên trên hay phía trước mắt? |
| View → Clip | Đỉnh nằm đâu so với thể tích có thể nhìn thấy? GPU cắt hình ở biên trong không gian này. |
| Clip → NDC | Sau khi chia cho $w$, vùng nhìn có tọa độ chuẩn hóa từ −1 đến 1 trên ba trục. |
| NDC → Screen | Pixel nào trong hình chữ nhật viewport (vùng hiển thị cảnh) tương ứng vị trí này? |

$$
c=PVMp_l,\qquad p_{ndc}=c_{xyz}/c_w.
$$

$M$ đặt vật, $V$ biểu diễn thế giới từ camera, $P$ là phép chiếu, $c$ là tọa độ clip. Ví dụ clip $(1,0,1,2)$ cho NDC $(0.5,0,0.5)$. Trong viewport rộng 800, cao 600, điểm ấy cách mép trái 600 pixel, cách mép trên 300 pixel. Khi viewport chỉ là một panel, cộng thêm vị trí panel để ra tọa độ chuột toàn cửa sổ. [Vertex shader](../../assets/shaders/mesh.vert) · [ViewportRect](../../include/roomcraft/math/Ray.hpp)

Với camera nhìn dọc −Z và $y_v$ là độ cao trong view space, khoảng cách trước mắt $d=-z_v>0$, góc mở dọc $\phi$, phép **phối cảnh** cho

$$
y_{ndc}=\frac{y_v}{d\tan(\phi/2)}.
$$

Ví dụ $\phi=90^\circ$, $y_v=1$, khi $d=2$ kết quả là 0.5, khi $d=4$ chỉ còn 0.25. Dùng khi muốn cảm nhận chiều sâu. Với **trực giao**, $y_{ndc}=y_v/h$ trong khung đối xứng có nửa chiều cao $h$. Lấy $h=2$ m, cùng độ cao 1 m luôn ở 0.5, tiện so mặt bằng. Tỷ lệ rộng/cao cần theo đúng viewport để hình tròn giữ dáng. Hai mặt phẳng near/far giới hạn chiều sâu. Đặt near quá sát mắt khi far rất xa làm giảm độ phân giải chiều sâu hữu ích. Top View đặt vector up theo −Z để hướng nhìn thẳng xuống sàn vẫn tạo được hệ cơ sở camera. [Camera](../../src/graphics/Camera.cpp)

**Thực hành và tự kiểm tra.** Chọn sofa, chuyển giữa phím `1` và `2`, rồi zoom. Giải thích vì sao trong phối cảnh hai ghế giống nhau có thể hiện lớn nhỏ khác nhau. Tự tính lại ví dụ model khi bỏ bước quay Y. Kết quả mong đợi là $(4,0,3)$ trong world space.
