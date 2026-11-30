# 7b · Click vào khoảng trống giữa hai chân ghế thì chọn gì?

**Trước khi đọc** Ôn [camera, tích vô hướng và pháp tuyến](../02-fundamentals/coordinates-and-camera.md). Phân biệt hai câu hỏi độc lập: “tia chuột trúng bề mặt nào?” và “vật đặt ở đây có lấn vật khác không?”.

## Từ chuột đến một tia trong phòng

Gọi $(x,y)$ là vị trí chuột ở cửa sổ, $(x_0,y_0)$ là góc trái trên của **ảnh viewport**, $W,H$ là kích thước ảnh. Đổi sang NDC bằng

$$
u=2(x-x_0)/W-1,\qquad v=1-2(y-y_0)/H.
$$

Với ảnh bắt đầu tại (200,100), kích thước 800 × 600 và chuột (600,400), ta được $(u,v)=(0,0)$. Dấu trừ ở trục Y đổi chiều từ tọa độ UI xuống dưới sang NDC hướng lên. Dùng kích thước cả cửa sổ sẽ đưa tia lệch khi có panel bên cạnh. [ViewportRect::mapScreenToNdc](../../include/roomcraft/math/Ray.hpp)

`Ray::screenToWorldRay` lấy hai điểm clip $(u,v,-1,1)$ và $(u,v,1,1)$ rồi nhân nghịch đảo $PV$ và chia cho $w$ để được $a,b$ ở world space. Tia có phương trình

$$
r(t)=a+t\,\frac{b-a}{\|b-a\|},\quad t\ge0.
$$

$a$ là gốc trên mặt phẳng gần, $t$ là khoảng cách từ gốc tia. Với $a=(0,2,0)$, $b=(0,-8,0)$, tại $t=2$ tia chạm gốc thế giới. Cách dựng bằng hai điểm áp dụng cho cả camera trực giao lẫn phối cảnh. Viewport rỗng, ma trận suy biến hoặc $w$ gần 0 làm phép dựng thất bại. [Ray::screenToWorldRay](../../include/roomcraft/math/Ray.hpp)

## Lọc rộng trước khi thử tam giác

1. `PickingSystem::pickObject` tìm ngưỡng che của các tường/trần đang hiện khi bật `respectVisibleWalls`. Bỏ vật ẩn và vật thiếu bounds. Với mỗi vật, thử **AABB** (hộp bao song song trục thế giới). Phép *slab* tìm khoảng $t$ hợp lệ trên mỗi trục rồi lấy phần giao. Ví dụ tia từ X = 0 hướng +X, hộp trải X từ 2 đến 3: tia chỉ ở trong khoảng từ 2 tới 3 nếu Y, Z cũng nằm trong hộp. Tia song song một trục cần xử lý riêng để tránh chia cho 0.
2. Nếu bật `useTriangleRefinement` (mặc định), lọc tiếp bằng AABB của từng phần, biến ba đỉnh ra world space rồi thử **Möller–Trumbore**. Với ba đỉnh $A,B,C$, điểm trúng phải thỏa
$$
r(t)=A+u(B-A)+v(C-A),\quad u,v\ge0,\quad u+v\le1,\quad t\ge0.
$$
   $u,v$ là trọng số trong tam giác, khác UV của texture. Ví dụ $A=(0,0,0), B=(1,0,0), C=(0,0,1)$, điểm $(0.25,0,0.5)$ có $u=0.25,v=0.5$, nên nằm trong mặt. Hàm dùng tích có hướng và vô hướng để giải, bỏ trường hợp định thức gần 0.
3. Giữ điểm trúng gần nhất, loại ứng viên phía sau tường đang chắn. Tia xuyên khoảng trống giữa hai chân ghế có thể trúng AABB nhưng trượt hết tam giác của ghế; lúc đó vẫn có thể chọn vật thấy ở phía sau. [PickingSystem](../../src/systems/PickingSystem.cpp) · [Intersection](../../src/math/Intersection.cpp) · [PickingTests](../../tests/unit/PickingTests.cpp)

## Kéo theo sàn, giữ vật nằm trên bàn

Kéo tự do dùng mặt phẳng ngang tại cao độ ban đầu. Với tia gốc $o$, hướng $d$, điểm $q$ trên mặt phẳng và pháp tuyến $n$, khoảng cách đến giao điểm là

$$
t=\frac{(q-o)\cdot n}{d\cdot n}.
$$

Lấy $o=(1,3,2)$, $d=(0,-1,0)$, $q=(0,1,0)$, $n=(0,1,0)$, ta được $t=2$ và điểm $(1,1,2)$. `grabOffset` giữ khoảng cách từ chỗ bấm đến pivot để vật không nhảy về ngay dưới con trỏ. Tia gần song song thì giữ kết quả hợp lệ trước đó. Nhánh kéo Y dùng độ dịch pixel dọc và giới hạn theo chiều cao phòng. Snap theo bước lưới $g$ dùng $x'=\operatorname{round}(x/g)g$, chẳng hạn 1.26 m với lưới 0.5 m thành 1.5 m. Tính từ vị trí chưa snap tránh tích lũy sai số mỗi frame. [TransformController](../../src/systems/TransformController.cpp) · [PlacementSystem](../../src/systems/PlacementSystem.cpp)

## Chọn tay nắm, xoay và co giãn

Ở chế độ Move, `TransformGizmo::pickAxis` thử tia trên ba hộp bao của các mũi tên rồi lấy hộp trúng gần nhất. Mỗi hộp rộng hơn đường trục để thao tác dễ hơn. `computeHandleLength` dựa vào khoảng cách camera trong phối cảnh hoặc nửa chiều cao khung chiếu trong trực giao, nên tay nắm vẫn dễ chọn khi zoom. Khi Y được khóa làm trục kéo, mỗi pixel kéo lên tương ứng tăng 0,01 m trước khi áp snap và giới hạn phòng. [TransformGizmo](../../src/systems/TransformGizmo.cpp) · [TransformController](../../src/systems/TransformController.cpp#L79)

Gọi $\Delta x$ là số pixel chuột dịch ngang kể từ khi bắt đầu thao tác. Trước khi snap và giới hạn, góc ứng viên $\theta$ và hệ số co giãn $k$ được tính theo

$$
\theta=\theta_0+0.60^\circ\Delta x,\qquad k=e^{0.005\Delta x}.
$$

$\theta_0$ là góc ban đầu của trục đang chỉnh. Kéo sang phải 20 pixel từ 30° cho 42°, hoặc 45° khi bật bước góc 15°. Kéo co giãn sang phải 20 pixel cho hệ số xấp xỉ 1,105. Nếu scale X ban đầu là 2 và giới hạn theo X thì X thành khoảng 2,21, Y và Z giữ giá trị đầu thao tác. Kéo sang trái 20 pixel cho hệ số nghịch đảo và luôn dương. Code giới hạn từng thành phần scale trong khoảng 0,10–10. Tính từ transform đầu giúp hai đường kéo có cùng điểm đầu/cuối cho cùng kết quả. [Xoay và scale](../../src/systems/TransformController.cpp#L177)

## Kiểm tra đặt đồ bằng hai loại hộp

**OBB** là hộp có hướng theo vật. Một bàn dài quay chéo có AABB rộng hơn nhiều so với thân bàn. `validateScene` dựng OBB từ local bounds và transform, lấy world AABB để kiểm nhanh từng cặp và biên phòng. Với cặp còn nghi ngờ, **SAT** (Separating Axis Theorem, định lý trục phân cách) chiếu hai hộp lên tối đa 15 hướng: ba trục của mỗi hộp và chín tích có hướng giữa từng cặp trục. Hướng suy biến do hai trục song song cần được bỏ qua. [CollisionSystem](../../src/systems/CollisionSystem.cpp) · [SATIntersection](../../src/math/SATIntersection.cpp)

Cách hình dung phép chiếu: hộp có tâm $c$, ba trục đơn vị $e_i$, nửa kích thước $h_i$. Trên trục thử đơn vị $a$, khoảng chiếu là

$$
[c\cdot a-r,c\cdot a+r],\qquad r=\sum_{i=1}^{3} h_i |e_i\cdot a|.
$$

Ví dụ hai hộp thẳng trục có tâm X là 0 và 3, mỗi hộp có nửa chiều rộng 1. Các khoảng trên X là $[-1,1]$ và $[2,4]$. Chỉ một khe hở đã đủ kết luận hai hộp rời. Code còn xét dung sai xuyên lấn, biên phòng và ngoại lệ tùy chọn cho thảm mỏng đặt ở sàn. Hai hộp ghế giao nhau vẫn có thể có bề mặt thật rời nhau ở khoảng trống dưới chỗ ngồi. Đây là giới hạn có thể giải thích khi bảo vệ. [OBB](../../src/math/OBB.cpp) · [CollisionTests](../../tests/unit/CollisionTests.cpp)

**Tóm tắt và tự kiểm tra.** Picking cần điểm trúng của tia. Collision cần quyết định xem một thể tích ứng viên có bị lấn hay vượt phòng. Xoay hai bàn dài trong Top View, vẽ AABB và OBB lên giấy. Tìm một cấu hình mà chỉ dùng AABB sẽ cảnh báo nhầm.
