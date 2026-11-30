# 2b · Dựng chân bàn, lưng ghế và bình gốm bằng toán

**Trước khi đọc** Nắm cách mô tả một tam giác bằng đỉnh, chỉ số và pháp tuyến trong [bài tọa độ](coordinates-and-camera.md).

## Hình cơ bản và hình ghép

Một mặt chữ nhật có thể dùng bốn đỉnh và sáu chỉ số `0,1,2,0,2,3` để vẽ hai tam giác. Với khối hộp, mỗi mặt cần pháp tuyến hướng ra riêng nên số đỉnh lưu có thể lớn hơn tám góc hình học. `PrimitiveGenerator` sinh khối cơ bản. `FurnitureGenerator` ghép các phần, gắn transform cục bộ và màu. Đổi vị trí bàn bằng transform của đối tượng sẽ di chuyển cả mặt bàn lẫn chân. Ghép dữ liệu trên CPU giúp kiểm tra chỉ số, kích thước và hộp bao trước khi cấp phát bộ nhớ GPU. [PrimitiveGenerator](../../src/geometry/PrimitiveGenerator.cpp) · [FurnitureGenerator](../../src/geometry/FurnitureGenerator.cpp) · [MeshData](../../src/geometry/MeshData.cpp)

## Đường Bézier bậc ba

Hãy lấy bốn điểm điều khiển $P_0,P_1,P_2,P_3$. Hai đầu của đường nằm ở $P_0,P_3$, hai điểm giữa kéo hướng tiếp tuyến. Vị trí tại tham số $0\le t\le1$ là

$$
B(t)=(1-t)^3P_0+3(1-t)^2tP_1+3(1-t)t^2P_2+t^3P_3.
$$

Lấy các điểm 2D $(0,0),(0,2),(2,2),(2,0)$ với Z bằng 0. Ở $t=0.5$, bốn trọng số là $1/8,3/8,3/8,1/8$, cho $(1,1.5)$. Một cách tính khác là **de Casteljau**. Lấy trung điểm từng cặp kề nhau được $(0,1),(1,2),(2,1)$, lặp lại được $(0.5,1.5),(1.5,1.5)$ rồi $(1,1.5)$. Cách này minh họa trực quan phép nội suy giữa các điểm. `evaluate` và `evaluateDeCasteljau` cho hai đường đối chứng. `sample` lấy mẫu theo tham số, số đoạn càng cao đường gấp khúc càng mịn nhưng nhiều đỉnh hơn. [BezierCurve](../../src/geometry/BezierCurve.cpp) · [Kiểm thử đường cong](../../tests/unit/BezierCurveTests.cpp)

## Tấm tựa cong

Một *patch* Bézier hai chiều có lưới 4 × 4 điểm điều khiển. Đặt $b_i(t)$ là trọng số thứ $i$ trong bốn trọng số ở công thức đường cong, $P_{ij}$ là điểm điều khiển hàng $i$ cột $j$.

$$
S(u,v)=\sum_{i=0}^{3}\sum_{j=0}^{3} b_i(u)b_j(v)P_{ij},\quad 0\le u,v\le1.
$$

Ví dụ lưới phẳng $P_{ij}=(i,0,j)$, tại $(u,v)=(0.5,0.5)$ được $(1.5,0,1.5)$. Nâng các điểm ở giữa để tạo độ cong. Hai đạo hàm riêng cung cấp tiếp tuyến theo hai chiều, tích có hướng của chúng cho hướng pháp tuyến. Hàm `generateMesh` lấy mẫu một lưới rồi nối các ô thành tam giác. Một lưới 4 × 3 **ô** thường cần 5 × 4 **đỉnh** và 24 tam giác, giúp ước lượng chi phí khi tăng độ chia. [BezierSurface::createCurvedBackrestPatch](../../src/geometry/BezierSurface.cpp) · [Kiểm thử mặt](../../tests/unit/BezierSurfaceTests.cpp)

## Mặt tròn xoay

Cắt dọc một chiếc bình ta được đường biên gồm các cặp $(r,y)$, với $r$ là bán kính và $y$ là độ cao. Xoay quanh Y tạo vòng đỉnh

$$
p(\theta)=(r\cos\theta,\ y,\ r\sin\theta).
$$

Với $r=0.2$ m, $y=0.5$ m, góc 0° cho $(0.2,0.5,0)$ và 90° cho $(0,0.5,0.2)$. Nối hai vòng kế tiếp thành dải tam giác. Code lặp lại đỉnh cuối vòng để cùng một vị trí có hai giá trị U bằng 0 và 1 tại đường ráp ảnh. Ở cực bán kính 0, mỗi múi chỉ cần một tam giác. Bán kính âm hoặc số đoạn quay ngoài 3–256 bị từ chối. [RevolutionSurface::generateFromProfile](../../src/geometry/RevolutionSurface.cpp)

**Tóm tắt và tự kiểm tra.** Hình ghép tiết kiệm công dựng bàn ghế vuông, patch điều khiển độ cong hai chiều, mặt tròn xoay tái sử dụng một biên dạng. Mở **Tools → Geometry Lab**, so sánh wireframe khi thay số đoạn. Nếu tăng gấp đôi số đoạn ở cả hai chiều của patch thì số tam giác tăng mấy lần?
