#include "roomcraft/geometry/FurnitureGenerator.hpp"

#include "roomcraft/geometry/BezierCurve.hpp"
#include "roomcraft/geometry/BezierSurface.hpp"
#include "roomcraft/geometry/GeometryUtils.hpp"
#include "roomcraft/geometry/PrimitiveGenerator.hpp"
#include "roomcraft/geometry/RevolutionSurface.hpp"

#include <algorithm>

namespace roomcraft::geometry {

namespace {

bool failWith(std::string* outError, const std::string& message)
{
    if (outError != nullptr) {
        *outError = message;
    }
    return false;
}

} // namespace

void FurnitureModel::recomputeBoundingBox()
{
    boundingBox.reset();
    for (const auto& part : parts) {
        const auto partWorldBox = part.meshData.boundingBox.transformed(part.localTransform.getModelMatrix());
        boundingBox.expand(partWorldBox);
    }
}

std::uint32_t FurnitureModel::getTotalVertexCount() const
{
    std::uint32_t total = 0;
    for (const auto& part : parts) {
        total += part.meshData.getVertexCount();
    }
    return total;
}

std::uint32_t FurnitureModel::getTotalIndexCount() const
{
    std::uint32_t total = 0;
    for (const auto& part : parts) {
        total += part.meshData.getIndexCount();
    }
    return total;
}

std::uint32_t FurnitureModel::getTotalTriangleCount() const
{
    std::uint32_t total = 0;
    for (const auto& part : parts) {
        total += part.meshData.getTriangleCount();
    }
    return total;
}

bool FurnitureModel::validate(std::string* outError) const
{
    if (parts.empty()) {
        return failWith(outError, "FurnitureModel has no geometry parts.");
    }
    for (const auto& part : parts) {
        if (!part.meshData.validate(outError)) {
            return false;
        }
    }
    if (!boundingBox.isValid()) {
        return failWith(outError, "FurnitureModel bounding box is invalid.");
    }
    return true;
}

bool FurnitureGenerator::createDesk(const DeskParams& params, FurnitureModel& outModel, std::string* outError)
{
    if (!GeometryUtils::isPositiveFinite(params.width, 0.4f, 5.0f) ||
        !GeometryUtils::isPositiveFinite(params.depth, 0.3f, 3.0f) ||
        !GeometryUtils::isPositiveFinite(params.height, 0.4f, 1.8f) ||
        !GeometryUtils::isPositiveFinite(params.topThickness, 0.01f, 0.25f) ||
        !GeometryUtils::isPositiveFinite(params.legThickness, 0.015f, 0.20f)) {
        return failWith(outError, "Desk parameters are out of valid bounds.");
    }

    const float legHeight = params.height - params.topThickness;
    if (legHeight < 0.15f) {
        return failWith(outError, "Desk height must exceed topThickness by at least 0.15m.");
    }
    if (params.legThickness * 2.5f >= params.width || params.legThickness * 2.5f >= params.depth) {
        return failWith(outError, "Desk legThickness is too large relative to desk width/depth.");
    }

    FurnitureModel model;
    model.name = "Procedural Desk";
    model.type = FurnitureType::Desk;

    const glm::vec4 oakTop{0.73f, 0.56f, 0.39f, 1.0f};      // Natural Oak (#B58D60+)
    const glm::vec4 oakBevel{0.63f, 0.47f, 0.32f, 1.0f};    // Viền vát dưới mặt bàn
    const glm::vec4 drawerOak{0.68f, 0.52f, 0.36f, 1.0f};
    const glm::vec4 frameColor{0.20f, 0.22f, 0.26f, 1.0f};  // Matte Charcoal (#25282E+)
    const glm::vec4 brassHandle{0.78f, 0.64f, 0.36f, 1.0f}; // Brushed Brass

    // 1. Mặt bàn 2 lớp tạo cạnh vát tinh tế (giữ chính xác chiều cao params.height & kích thước width x depth)
    const float upperTopH = params.topThickness * 0.65f;
    const float lowerTopH = params.topThickness - upperTopH;
    MeshData topMesh;
    if (!PrimitiveGenerator::createRoundedCuboid(params.width, upperTopH, params.depth, 0.012f, 3, topMesh, outError)) {
        return false;
    }
    model.parts.push_back({"Tabletop", std::move(topMesh), scene::Transform({0.0f, legHeight + lowerTopH, 0.0f}), oakTop});

    MeshData bevelMesh;
    if (!PrimitiveGenerator::createCuboid(std::max(0.1f, params.width - 0.016f),
                                          lowerTopH,
                                          std::max(0.1f, params.depth - 0.016f),
                                          bevelMesh,
                                          outError)) {
        return false;
    }
    model.parts.push_back({"TabletopBevel", std::move(bevelMesh), scene::Transform({0.0f, legHeight, 0.0f}), oakBevel});

    // 2. Bốn chân bàn mảnh kèm nút đế chân (đáy đặt chính xác tại y = 0)
    const float capH = std::min(0.018f, legHeight * 0.05f);
    MeshData legProto;
    if (!PrimitiveGenerator::createCuboid(params.legThickness, legHeight, params.legThickness, legProto, outError)) {
        return false;
    }

    const float insetX = (params.width * 0.5f) - (params.legThickness * 0.5f) - 0.035f;
    const float insetZ = (params.depth * 0.5f) - (params.legThickness * 0.5f) - 0.035f;
    const glm::vec3 legPositions[4] = {
        {-insetX, 0.0f,  insetZ},
        { insetX, 0.0f,  insetZ},
        {-insetX, 0.0f, -insetZ},
        { insetX, 0.0f, -insetZ}
    };
    const char* legNames[4] = {"Leg_FrontLeft", "Leg_FrontRight", "Leg_BackLeft", "Leg_BackRight"};

    for (int i = 0; i < 4; ++i) {
        model.parts.push_back({legNames[i], legProto, scene::Transform(legPositions[i]), frameColor});
    }

    // 3. Khung yếm dưới mặt bàn (Apron) & thanh giằng ngang phía sau
    const float beamWidth = insetX * 2.0f - params.legThickness;
    const float sideDepth = insetZ * 2.0f - params.legThickness;
    const float apronH = std::min(0.055f, legHeight * 0.16f);
    if (beamWidth > 0.08f) {
        MeshData rearBeam;
        if (!PrimitiveGenerator::createCuboid(beamWidth, apronH, params.legThickness * 0.55f, rearBeam, outError)) {
            return false;
        }
        model.parts.push_back({"RearSupportBeam",
                               std::move(rearBeam),
                               scene::Transform({0.0f, legHeight - apronH - 0.004f, -insetZ}),
                               frameColor});
    }
    if (sideDepth > 0.08f) {
        MeshData sideApron;
        if (!PrimitiveGenerator::createCuboid(params.legThickness * 0.55f, apronH, sideDepth, sideApron, outError)) {
            return false;
        }
        model.parts.push_back({"Apron_Left", sideApron, scene::Transform({-insetX, legHeight - apronH - 0.004f, 0.0f}), frameColor});
        model.parts.push_back({"Apron_Right", std::move(sideApron), scene::Transform({ insetX, legHeight - apronH - 0.004f, 0.0f}), frameColor});
    }

    // 4. Ngăn kéo mỏng kiểu Scandinavian tích hợp dưới mặt bàn kèm tay nắm đồng thau (nếu bàn đủ rộng)
    if (beamWidth >= 0.65f && sideDepth >= 0.30f && legHeight >= 0.45f) {
        const float drawerW = std::min(0.46f, beamWidth * 0.42f);
        const float drawerH = std::min(0.095f, legHeight * 0.18f);
        const float drawerD = sideDepth * 0.86f;
        const float drawerX = insetX - params.legThickness * 0.5f - drawerW * 0.5f - 0.015f;
        const float drawerY = legHeight - drawerH - 0.005f;
        const float drawerZ = 0.01f;

        MeshData drawerBody;
        if (!PrimitiveGenerator::createRoundedCuboid(drawerW, drawerH, drawerD, 0.005f, 1, drawerBody, outError)) {
            return false;
        }
        model.parts.push_back({"DrawerBody", std::move(drawerBody), scene::Transform({drawerX, drawerY, drawerZ}), drawerOak});

        // Tay nắm đồng thau thanh mảnh phía trước ngăn kéo (+Z)
        MeshData handleMesh;
        if (!PrimitiveGenerator::createCuboid(drawerW * 0.34f, 0.012f, 0.016f, handleMesh, outError)) {
            return false;
        }
        model.parts.push_back({"DrawerHandle_Brass",
                               std::move(handleMesh),
                               scene::Transform({drawerX, drawerY + drawerH * 0.44f, drawerZ + drawerD * 0.5f + 0.008f}),
                               brassHandle});
    }
    (void)capH;

    model.recomputeBoundingBox();
    if (!model.validate(outError)) {
        return false;
    }

    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createChair(const ChairParams& params, FurnitureModel& outModel, std::string* outError)
{
    if (!GeometryUtils::isPositiveFinite(params.width, 0.30f, 1.20f) ||
        !GeometryUtils::isPositiveFinite(params.depth, 0.30f, 1.20f) ||
        !GeometryUtils::isPositiveFinite(params.seatHeight, 0.25f, 0.90f) ||
        !GeometryUtils::isPositiveFinite(params.backrestHeight, 0.20f, 1.00f) ||
        !GeometryUtils::isPositiveFinite(params.legRadius, 0.01f, 0.08f)) {
        return failWith(outError, "Chair parameters are out of valid bounds.");
    }
    if (params.legRadius * 5.0f >= params.width || params.legRadius * 5.0f >= params.depth) {
        return failWith(outError, "Chair legRadius is too large relative to seat dimensions.");
    }

    const float seatWoodThickness = 0.026f;
    const float cushionThickness = 0.030f;
    const float legHeight = params.seatHeight - seatWoodThickness - cushionThickness;
    if (legHeight < 0.15f) {
        return failWith(outError, "Chair seatHeight is too small.");
    }

    FurnitureModel model;
    model.name = "Procedural Chair";
    model.type = FurnitureType::Chair;

    const glm::vec4 woodLight{0.72f, 0.56f, 0.38f, 1.0f};
    const glm::vec4 woodDark{0.48f, 0.35f, 0.23f, 1.0f};
    const glm::vec4 cushionCream{0.89f, 0.86f, 0.80f, 1.0f};

    // 1. Khung mặt ngồi gỗ bo tròn + đệm ngồi vải kem bo mềm phía trên
    MeshData seatMesh, cushionMesh;
    if (!PrimitiveGenerator::createRoundedCuboid(params.width, seatWoodThickness, params.depth, 0.012f, 2, seatMesh, outError) ||
        !PrimitiveGenerator::createRoundedCuboid(params.width - 0.03f, cushionThickness, params.depth - 0.03f, 0.014f, 3, cushionMesh, outError)) {
        return false;
    }
    model.parts.push_back({"Seat", std::move(seatMesh), scene::Transform({0.0f, legHeight, 0.0f}), woodLight});
    model.parts.push_back({"SeatCushion", std::move(cushionMesh), scene::Transform({0.0f, legHeight + seatWoodThickness, 0.0f}), cushionCream});

    // 2. Bốn chân ghế (Cylinder)
    MeshData legProto;
    if (!PrimitiveGenerator::createCylinder(params.legRadius, legHeight, params.radialSegments, true, legProto, outError)) {
        return false;
    }

    const float insetX = params.width * 0.5f - params.legRadius - 0.025f;
    const float insetZ = params.depth * 0.5f - params.legRadius - 0.025f;
    const glm::vec3 legPos[4] = {
        {-insetX, 0.0f,  insetZ},
        { insetX, 0.0f,  insetZ},
        {-insetX, 0.0f, -insetZ},
        { insetX, 0.0f, -insetZ}
    };
    const char* legNames[4] = {"Leg_FL", "Leg_FR", "Leg_BL", "Leg_BR"};
    for (int i = 0; i < 4; ++i) {
        model.parts.push_back({legNames[i], legProto, scene::Transform(legPos[i]), woodDark});
    }

    // 3. Hai trụ tựa lưng phía sau (Cylinder nối từ mặt ngồi lên trên)
    MeshData postProto;
    if (!PrimitiveGenerator::createCylinder(params.legRadius * 0.85f, params.backrestHeight, params.radialSegments, true, postProto, outError)) {
        return false;
    }
    model.parts.push_back({"BackPost_Left", postProto, scene::Transform({-insetX, params.seatHeight, -insetZ}), woodDark});
    model.parts.push_back({"BackPost_Right", postProto, scene::Transform({ insetX, params.seatHeight, -insetZ}), woodDark});

    // 4. Hai thanh tựa ngang bo tròn cạnh
    const float slatWidth = params.width - 0.02f;
    const float slatHeight = params.backrestHeight * 0.26f;
    MeshData slatProto;
    if (!PrimitiveGenerator::createRoundedCuboid(slatWidth, slatHeight, 0.028f, 0.010f, 2, slatProto, outError)) {
        return false;
    }
    model.parts.push_back({"BackSlat_Lower",
                           slatProto,
                           scene::Transform({0.0f, params.seatHeight + params.backrestHeight * 0.28f, -insetZ}),
                           woodLight});
    model.parts.push_back({"BackSlat_Upper",
                           slatProto,
                           scene::Transform({0.0f, params.seatHeight + params.backrestHeight - slatHeight, -insetZ}),
                           woodLight});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) {
        return false;
    }
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createBookshelf(const BookshelfParams& params, FurnitureModel& outModel, std::string* outError)
{
    if (!GeometryUtils::isPositiveFinite(params.width, 0.35f, 4.0f) ||
        !GeometryUtils::isPositiveFinite(params.height, 0.50f, 3.5f) ||
        !GeometryUtils::isPositiveFinite(params.depth, 0.18f, 1.0f) ||
        !GeometryUtils::isPositiveFinite(params.panelThickness, 0.01f, 0.08f)) {
        return failWith(outError, "Bookshelf parameters are out of valid bounds.");
    }
    if (params.shelfCount < 2 || params.shelfCount > 12) {
        return failWith(outError, "Bookshelf shelfCount must be in range [2, 12].");
    }

    const float innerWidth = params.width - 2.0f * params.panelThickness;
    if (innerWidth < 0.15f) {
        return failWith(outError, "Bookshelf panelThickness is too large for the given width.");
    }
    if (static_cast<float>(params.shelfCount) * params.panelThickness >= params.height * 0.8f) {
        return failWith(outError, "Too many shelves for bookshelf height and panelThickness.");
    }

    FurnitureModel model;
    model.name = "Procedural Bookshelf";
    model.type = FurnitureType::Bookshelf;

    // Bảng màu gỗ sồi ấm Scandinavian (Natural Oak + Soft Walnut hậu tủ)
    const glm::vec4 frameWood{0.64f, 0.49f, 0.34f, 1.0f};
    const glm::vec4 shelfWood{0.73f, 0.57f, 0.40f, 1.0f};
    const glm::vec4 backWood{0.50f, 0.38f, 0.26f, 1.0f};

    // 1. Hai vách đứng trái/phải
    MeshData sidePanel;
    if (!PrimitiveGenerator::createRoundedCuboid(params.panelThickness, params.height, params.depth, 0.004f, 2, sidePanel, outError)) {
        return false;
    }
    const float sideX = (params.width - params.panelThickness) * 0.5f;
    model.parts.push_back({"SidePanel_Left", sidePanel, scene::Transform({-sideX, 0.0f, 0.0f}), frameWood});
    model.parts.push_back({"SidePanel_Right", sidePanel, scene::Transform({ sideX, 0.0f, 0.0f}), frameWood});

    // 2. Tấm hậu phía sau (-Z)
    const float backThickness = std::max(0.01f, params.panelThickness * 0.45f);
    MeshData backPanel;
    if (!PrimitiveGenerator::createCuboid(innerWidth, params.height, backThickness, backPanel, outError)) {
        return false;
    }
    model.parts.push_back({"BackPanel",
                           std::move(backPanel),
                           scene::Transform({0.0f, 0.0f, -(params.depth * 0.5f) + (backThickness * 0.5f)}),
                           backWood});

    // 3. Chân đế âm (Plinth) phía dưới tạo dáng đồ mộc thật, nằm hoàn toàn trong hộp bao
    const float plinthH = std::min(0.055f, params.height * 0.05f);
    if (plinthH > 0.015f) {
        MeshData plinthMesh;
        if (!PrimitiveGenerator::createCuboid(innerWidth, plinthH, params.panelThickness * 0.8f, plinthMesh, outError)) {
            return false;
        }
        model.parts.push_back({"PlinthBase",
                               std::move(plinthMesh),
                               scene::Transform({0.0f, 0.0f, params.depth * 0.5f - params.panelThickness * 1.1f}),
                               backWood});
    }

    // 4. Vòng lặp sinh các tầng kệ ngang đều nhau từ chân đế lên đỉnh
    const float shelfDepth = params.depth - backThickness;
    MeshData shelfProto;
    if (!PrimitiveGenerator::createRoundedCuboid(innerWidth, params.panelThickness, shelfDepth, 0.003f, 1, shelfProto, outError)) {
        return false;
    }

    const float firstShelfY = plinthH;
    const float maxShelfY = params.height - params.panelThickness;
    std::vector<float> shelfTopYs;
    shelfTopYs.reserve(static_cast<std::size_t>(params.shelfCount));
    for (int s = 0; s < params.shelfCount; ++s) {
        const float ratio = static_cast<float>(s) / static_cast<float>(params.shelfCount - 1);
        const float shelfY = firstShelfY + ratio * (maxShelfY - firstShelfY);
        model.parts.push_back({"Shelf_" + std::to_string(s + 1),
                               shelfProto,
                               scene::Transform({0.0f, shelfY, backThickness * 0.5f}),
                               shelfWood});
        shelfTopYs.push_back(shelfY + params.panelThickness);
    }

    // 5. Sinh sách & hộp trang trí tối giản bằng thuật toán C++ (giữ nguyên hộp bao ngoài 0.90x1.80x0.32m)
    if (params.shelfCount >= 4 && innerWidth >= 0.45f && shelfDepth >= 0.16f) {
        const glm::vec4 palette[5] = {
            {0.31f, 0.40f, 0.49f, 1.0f}, // Slate Blue (#465A6E)
            {0.46f, 0.55f, 0.44f, 1.0f}, // Sage Green (#70866B)
            {0.84f, 0.81f, 0.75f, 1.0f}, // Warm Linen (#DAD5CA)
            {0.55f, 0.50f, 0.45f, 1.0f}, // Soft Taupe (#827A6E)
            {0.68f, 0.45f, 0.36f, 1.0f}  // Muted Terracotta
        };

        const float gapH = (shelfTopYs[1] - params.panelThickness) - shelfTopYs[0];
        if (gapH >= 0.22f) {
            int bookIdx = 1;
            const float bookD = std::min(0.18f, shelfDepth * 0.72f);
            const float bookZ = backThickness * 0.5f - (shelfDepth - bookD) * 0.12f;

            // Tầng kệ 1 (dưới cùng): 1 hộp lưu trữ vải linen + cụm 3 quyển sách đứng
            {
                const float y0 = shelfTopYs[0];
                const float boxW = std::min(0.28f, innerWidth * 0.36f);
                const float boxH = std::min(0.17f, gapH * 0.62f);
                MeshData boxMesh;
                if (PrimitiveGenerator::createCuboid(boxW, boxH, bookD * 1.06f, boxMesh, outError)) {
                    model.parts.push_back({"DecorBox_1",
                                           std::move(boxMesh),
                                           scene::Transform({-innerWidth * 0.5f + boxW * 0.5f + 0.04f, y0, bookZ}),
                                           palette[2]});
                }
            }

            // Các tầng kệ giữa: nhóm sách đa dạng chiều cao & màu sắc hài hòa (chỉ dùng C++ Cuboid)
            for (int row = 1; row < params.shelfCount - 1; ++row) {
                const float y0 = shelfTopYs[static_cast<std::size_t>(row)];
                const bool alignLeft = (row % 2 == 1);
                float cursorX = alignLeft ? (-innerWidth * 0.5f + 0.05f) : (innerWidth * 0.5f - 0.05f);
                const int booksInRow = (row % 2 == 1) ? 5 : 4;
                for (int b = 0; b < booksInRow; ++b) {
                    const float bw = 0.026f + 0.006f * static_cast<float>((b + row) % 3);
                    const float bh = std::min(gapH * 0.80f, 0.175f + 0.024f * static_cast<float>((b * 2 + row) % 4));
                    const float cx = alignLeft ? (cursorX + bw * 0.5f) : (cursorX - bw * 0.5f);
                    MeshData bookMesh;
                    if (PrimitiveGenerator::createCuboid(bw, bh, bookD, bookMesh, outError)) {
                        model.parts.push_back({"Book_" + std::to_string(bookIdx++),
                                               std::move(bookMesh),
                                               scene::Transform({cx, y0, bookZ}),
                                               palette[(b + row * 2) % 5]});
                    }
                    cursorX += alignLeft ? (bw + 0.005f) : -(bw + 0.005f);
                }

                // Thêm 1 quyển sách nằm ngang bên phía còn lại tạo nhịp điệu tự nhiên
                const float flatW = std::min(0.20f, innerWidth * 0.25f);
                const float flatX = alignLeft ? (innerWidth * 0.5f - flatW * 0.5f - 0.06f)
                                              : (-innerWidth * 0.5f + flatW * 0.5f + 0.06f);
                MeshData flatBook;
                if (PrimitiveGenerator::createCuboid(flatW, 0.032f, bookD * 0.92f, flatBook, outError)) {
                    model.parts.push_back({"Book_" + std::to_string(bookIdx++),
                                           std::move(flatBook),
                                           scene::Transform({flatX, y0, bookZ}),
                                           palette[(row + 3) % 5]});
                }
            }
        }
    }

    model.recomputeBoundingBox();
    if (!model.validate(outError)) {
        return false;
    }
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createDeskLamp(const DeskLampParams& params, FurnitureModel& outModel, std::string* outError)
{
    if (!GeometryUtils::isPositiveFinite(params.baseRadius, 0.04f, 0.40f) ||
        !GeometryUtils::isPositiveFinite(params.baseHeight, 0.01f, 0.15f) ||
        !GeometryUtils::isPositiveFinite(params.stemHeight, 0.10f, 1.50f) ||
        !GeometryUtils::isPositiveFinite(params.stemRadius, 0.005f, 0.06f) ||
        !GeometryUtils::isPositiveFinite(params.shadeBottomRadius, 0.04f, 0.45f) ||
        !GeometryUtils::isPositiveFinite(params.shadeTopRadius, 0.01f, 0.35f) ||
        !GeometryUtils::isPositiveFinite(params.shadeHeight, 0.05f, 0.50f)) {
        return failWith(outError, "DeskLamp parameters are out of valid bounds.");
    }
    if (params.stemRadius >= params.baseRadius) {
        return failWith(outError, "DeskLamp stemRadius must be smaller than baseRadius.");
    }

    FurnitureModel model;
    model.name = "Procedural Desk Lamp";
    model.type = FurnitureType::DeskLamp;

    const glm::vec4 metalDark{0.24f, 0.27f, 0.32f, 1.0f};
    const glm::vec4 brassAccent{0.78f, 0.64f, 0.36f, 1.0f};
    const glm::vec4 shadeCream{0.92f, 0.87f, 0.74f, 1.0f};

    // 1. Đế đèn hình trụ (Cylinder đặt tại y = 0)
    MeshData baseMesh;
    if (!PrimitiveGenerator::createFrustum(params.baseRadius, params.baseRadius * 0.88f, params.baseHeight,
                                           params.radialSegments, true, true, baseMesh, outError)) {
        return false;
    }
    model.parts.push_back({"LampBase", std::move(baseMesh), scene::Transform({0.0f, 0.0f, 0.0f}), metalDark});

    // 2. Thân đèn hình trụ (Cylinder nối trên đế đèn)
    MeshData stemMesh;
    if (!PrimitiveGenerator::createCylinder(params.stemRadius, params.stemHeight, params.radialSegments, true, stemMesh, outError)) {
        return false;
    }
    model.parts.push_back({"LampStem", std::move(stemMesh), scene::Transform({0.0f, params.baseHeight, 0.0f}), brassAccent});

    // 3. Khớp trang trí hình cầu (Sphere) tại đỉnh thân đèn
    const float jointRadius = params.stemRadius * 1.8f;
    MeshData jointMesh;
    if (!PrimitiveGenerator::createSphere(jointRadius, 10, params.radialSegments, jointMesh, outError)) {
        return false;
    }
    const float jointBottomY = params.baseHeight + params.stemHeight - jointRadius;
    model.parts.push_back({"LampJoint", std::move(jointMesh), scene::Transform({0.0f, jointBottomY, 0.0f}), brassAccent});

    // 4. Chụp đèn hình nón cụt (Frustum mở hai đầu để mô phỏng chụp đèn)
    MeshData shadeMesh;
    if (!PrimitiveGenerator::createFrustum(params.shadeBottomRadius,
                                           params.shadeTopRadius,
                                           params.shadeHeight,
                                           params.radialSegments,
                                           false,
                                           false,
                                           shadeMesh,
                                           outError)) {
        return false;
    }
    const float shadeY = params.baseHeight + params.stemHeight - (params.shadeHeight * 0.25f);
    model.parts.push_back({"LampShade", std::move(shadeMesh), scene::Transform({0.0f, shadeY, 0.0f}), shadeCream});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) {
        return false;
    }
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createVase(const VaseParams& params, FurnitureModel& outModel, std::string* outError)
{
    if (!GeometryUtils::isPositiveFinite(params.height, 0.10f, 1.50f) ||
        !GeometryUtils::isPositiveFinite(params.baseRadius, 0.02f, 0.50f) ||
        !GeometryUtils::isPositiveFinite(params.bellyRadius, 0.02f, 0.60f) ||
        !GeometryUtils::isPositiveFinite(params.neckRadius, 0.015f, 0.50f) ||
        !GeometryUtils::isPositiveFinite(params.rimRadius, 0.02f, 0.55f)) {
        return failWith(outError, "Vase parameters are out of valid bounds.");
    }

    // Đường cong biên Bézier bậc 3 (X = bán kính r(t), Y = chiều cao y(t)) tạo dáng bình gốm cổ điển
    const BezierCurve profileCurve(
        glm::vec3(params.baseRadius,  0.0f,                  0.0f),
        glm::vec3(params.bellyRadius, params.height * 0.25f, 0.0f),
        glm::vec3(params.neckRadius,  params.height * 0.88f, 0.0f),
        glm::vec3(params.rimRadius,   params.height,         0.0f)
    );

    MeshData vaseMesh;
    if (!RevolutionSurface::generateFromBezierProfile(profileCurve,
                                                      params.profileSegments,
                                                      params.radialSegments,
                                                      true,  // Đóng nắp đáy phẳng tại y = 0
                                                      false, // Miệng bình mở phía trên
                                                      vaseMesh,
                                                      outError)) {
        return false;
    }

    FurnitureModel model;
    model.name = "Procedural Ceramic Vase";
    model.type = FurnitureType::Vase;
    model.parts.push_back({"VaseBody_Revolution", std::move(vaseMesh), scene::Transform(), {0.42f, 0.65f, 0.78f, 1.0f}});
    model.recomputeBoundingBox();

    if (!model.validate(outError)) {
        return false;
    }
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createCurvedChair(const CurvedChairParams& params, FurnitureModel& outModel, std::string* outError)
{
    if (!GeometryUtils::isPositiveFinite(params.width, 0.35f, 1.20f) ||
        !GeometryUtils::isPositiveFinite(params.depth, 0.35f, 1.20f) ||
        !GeometryUtils::isPositiveFinite(params.seatHeight, 0.25f, 0.90f) ||
        !GeometryUtils::isPositiveFinite(params.backrestHeight, 0.25f, 1.00f) ||
        !GeometryUtils::isPositiveFinite(params.backrestCurvature, 0.01f, 0.35f)) {
        return failWith(outError, "CurvedChair parameters are out of valid bounds.");
    }

    const float seatThickness = 0.05f;
    const float legHeight = params.seatHeight - seatThickness;
    const float legRadius = 0.022f;
    if (legHeight < 0.15f) {
        return failWith(outError, "CurvedChair seatHeight is too small.");
    }

    FurnitureModel model;
    model.name = "Procedural Curved Chair (Bezier Surface)";
    model.type = FurnitureType::CurvedChair;

    const glm::vec4 legColor{0.28f, 0.30f, 0.36f, 1.0f};
    const glm::vec4 cushionColor{0.34f, 0.56f, 0.78f, 1.0f};
    const glm::vec4 backrestColor{0.46f, 0.66f, 0.86f, 1.0f};

    // 1. Bốn chân ghế hình trụ
    MeshData legProto;
    if (!PrimitiveGenerator::createCylinder(legRadius, legHeight, params.legRadialSegments, true, legProto, outError)) {
        return false;
    }

    const float insetX = params.width * 0.5f - legRadius - 0.03f;
    const float insetZ = params.depth * 0.5f - legRadius - 0.03f;
    const glm::vec3 legPos[4] = {
        {-insetX, 0.0f,  insetZ},
        { insetX, 0.0f,  insetZ},
        {-insetX, 0.0f, -insetZ},
        { insetX, 0.0f, -insetZ}
    };
    const char* legNames[4] = {"Leg_FL", "Leg_FR", "Leg_BL", "Leg_BR"};
    for (int i = 0; i < 4; ++i) {
        model.parts.push_back({legNames[i], legProto, scene::Transform(legPos[i]), legColor});
    }

    // 2. Đệm ngồi bo mềm, vẫn đặt vừa trên bốn chân.
    MeshData seatMesh;
    if (!PrimitiveGenerator::createRoundedCuboid(params.width, seatThickness, params.depth, 0.016f, 3, seatMesh, outError)) {
        return false;
    }
    model.parts.push_back({"SeatCushion", std::move(seatMesh), scene::Transform({0.0f, legHeight, 0.0f}), cushionColor});

    // 3. Tựa lưng uốn cong sinh bằng Bicubic Bézier Surface
    const BezierSurface backrestPatch =
        BezierSurface::createCurvedBackrestPatch(params.width, params.backrestHeight, params.backrestCurvature);
    MeshData backrestMesh;
    if (!backrestPatch.generateMesh(params.uSegments, params.vSegments, backrestMesh, outError)) {
        return false;
    }

    model.parts.push_back({"CurvedBackrest_BezierSurface",
                           std::move(backrestMesh),
                           scene::Transform({0.0f, params.seatHeight, -(params.depth * 0.5f) + 0.04f}),
                           backrestColor});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) {
        return false;
    }
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createTvConsole(FurnitureModel& outModel, std::string* outError)
{
    FurnitureModel model;
    model.name = "TV Console & Smart TV";
    model.type = FurnitureType::TvConsole;

    const glm::vec4 walnutDark{0.34f, 0.24f, 0.17f, 1.0f};
    const glm::vec4 walnutMid{0.44f, 0.32f, 0.22f, 1.0f};
    const glm::vec4 walnutFront{0.52f, 0.39f, 0.28f, 1.0f};
    const glm::vec4 tvBezel{0.10f, 0.10f, 0.11f, 1.0f};
    const glm::vec4 tvScreen{0.05f, 0.055f, 0.065f, 1.0f};
    const glm::vec4 orbGlow{1.0f, 0.94f, 0.82f, 1.0f};
    const glm::vec4 bookCream{0.86f, 0.83f, 0.77f, 1.0f};
    const glm::vec4 bookSlate{0.34f, 0.40f, 0.46f, 1.0f};

    constexpr float kW = 1.88f;
    constexpr float kD = 0.44f;
    constexpr float kLegH = 0.08f;
    constexpr float kCabH = 0.34f;
    constexpr float kTopY = kLegH + kCabH; // 0.42 m

    // 1. Chân tủ âm thanh mảnh
    MeshData plinth;
    if (!PrimitiveGenerator::createCuboid(kW - 0.16f, kLegH, kD - 0.10f, plinth, outError)) return false;
    model.parts.push_back({"Plinth", std::move(plinth), scene::Transform({0.0f, 0.0f, 0.0f}), walnutDark});

    // 2. Thân tủ gỗ óc chó bo cạnh nhẹ, chia khoang mở bên trái + 2 ngăn kéo bên phải
    MeshData cabBody;
    if (!PrimitiveGenerator::createRoundedCuboid(kW, kCabH, kD, 0.014f, 2, cabBody, outError)) return false;
    model.parts.push_back({"CabinetBody", std::move(cabBody), scene::Transform({0.0f, kLegH, 0.0f}), walnutMid});

    // Mặt trước 2 ngăn kéo giữa & phải bo cạnh mềm
    MeshData drawerFront;
    if (!PrimitiveGenerator::createRoundedCuboid(0.56f, kCabH - 0.06f, 0.022f, 0.006f, 2, drawerFront, outError)) return false;
    model.parts.push_back({"Drawer_Center", drawerFront, scene::Transform({ 0.02f, kLegH + 0.03f, kD * 0.5f + 0.011f}), walnutFront});
    model.parts.push_back({"Drawer_Right",  drawerFront, scene::Transform({ 0.61f, kLegH + 0.03f, kD * 0.5f + 0.011f}), walnutFront});

    // Khoang mở bên trái có chồng sách decor
    MeshData shelfRecess;
    if (!PrimitiveGenerator::createCuboid(0.54f, kCabH - 0.08f, 0.025f, shelfRecess, outError)) return false;
    model.parts.push_back({"OpenShelf", std::move(shelfRecess), scene::Transform({-0.60f, kLegH + 0.04f, kD * 0.5f + 0.008f}), walnutDark});

    MeshData book1, book2;
    if (!PrimitiveGenerator::createCuboid(0.26f, 0.040f, 0.18f, book1, outError) ||
        !PrimitiveGenerator::createCuboid(0.22f, 0.036f, 0.16f, book2, outError)) return false;
    model.parts.push_back({"Book_1", std::move(book1), scene::Transform({-0.62f, kLegH + 0.05f, kD * 0.5f - 0.04f}), bookCream});
    model.parts.push_back({"Book_2", std::move(book2), scene::Transform({-0.63f, kLegH + 0.09f, kD * 0.5f - 0.04f}), bookSlate});

    // 3. Smart TV viền siêu mỏng đặt giữa mặt tủ
    MeshData tvStandBase, tvStandNeck, tvFrame, tvPanel;
    if (!PrimitiveGenerator::createCuboid(0.42f, 0.018f, 0.18f, tvStandBase, outError) ||
        !PrimitiveGenerator::createCuboid(0.10f, 0.10f, 0.04f, tvStandNeck, outError) ||
        !PrimitiveGenerator::createRoundedCuboid(1.26f, 0.72f, 0.032f, 0.006f, 2, tvFrame, outError) ||
        !PrimitiveGenerator::createCuboid(1.22f, 0.68f, 0.008f, tvPanel, outError)) return false;
    model.parts.push_back({"TvStandBase", std::move(tvStandBase), scene::Transform({0.0f, kTopY, -0.02f}), tvBezel});
    model.parts.push_back({"TvStandNeck", std::move(tvStandNeck), scene::Transform({0.0f, kTopY + 0.018f, -0.04f}), tvBezel});
    model.parts.push_back({"TvFrame",     std::move(tvFrame),     scene::Transform({0.0f, kTopY + 0.10f, -0.04f}), tvBezel});
    model.parts.push_back({"TvScreen",    std::move(tvPanel),     scene::Transform({0.0f, kTopY + 0.12f, -0.020f}), tvScreen});

    // 4. Đèn cầu thủy tinh mờ phát sáng ấm đặt góc phải mặt tủ TV (giống ảnh mẫu Japandi)
    MeshData orbMesh;
    if (!PrimitiveGenerator::createSphere(0.088f, 20, 14, orbMesh, outError)) return false;
    model.parts.push_back({"OrbLamp", std::move(orbMesh), scene::Transform({0.74f, kTopY, 0.04f}), orbGlow});

    // 5. Chậu gốm nhỏ đặt góc trái mặt tủ TV
    MeshData miniPot;
    if (!PrimitiveGenerator::createCylinder(0.068f, 0.12f, 18, true, miniPot, outError)) return false;
    model.parts.push_back({"VaseBody_Revolution", std::move(miniPot), scene::Transform({-0.76f, kTopY, 0.02f}), bookCream});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) return false;
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createCoffeeTable(FurnitureModel& outModel, std::string* outError)
{
    FurnitureModel model;
    model.name = "Japandi Coffee Table";
    model.type = FurnitureType::CoffeeTable;

    const glm::vec4 lightOak{0.78f, 0.65f, 0.50f, 1.0f};
    const glm::vec4 oakEdge{0.70f, 0.57f, 0.42f, 1.0f};
    const glm::vec4 bookWhite{0.91f, 0.89f, 0.85f, 1.0f};
    const glm::vec4 ceramicTone{0.83f, 0.78f, 0.72f, 1.0f};

    constexpr float kW = 1.24f;
    constexpr float kD = 0.68f;
    constexpr float kH = 0.38f;
    constexpr float kTopT = 0.036f;

    // 1. Bốn chân tròn gỗ sồi thanh mảnh
    MeshData legMesh;
    if (!PrimitiveGenerator::createCylinder(0.022f, kH - kTopT, 14, true, legMesh, outError)) return false;
    const float lx = kW * 0.5f - 0.12f;
    const float lz = kD * 0.5f - 0.10f;
    model.parts.push_back({"Leg_FL", legMesh, scene::Transform({-lx, 0.0f,  lz}), oakEdge});
    model.parts.push_back({"Leg_FR", legMesh, scene::Transform({ lx, 0.0f,  lz}), oakEdge});
    model.parts.push_back({"Leg_BL", legMesh, scene::Transform({-lx, 0.0f, -lz}), oakEdge});
    model.parts.push_back({"Leg_BR", legMesh, scene::Transform({ lx, 0.0f, -lz}), oakEdge});

    // 2. Đợt kệ dưới mỏng kiểu Nhật + mặt bàn trên bo tròn mềm mại
    MeshData lowerShelf, topSlab;
    if (!PrimitiveGenerator::createRoundedCuboid(kW - 0.14f, 0.024f, kD - 0.12f, 0.008f, 2, lowerShelf, outError) ||
        !PrimitiveGenerator::createRoundedCuboid(kW, kTopT, kD, 0.014f, 3, topSlab, outError)) return false;
    model.parts.push_back({"LowerShelf", std::move(lowerShelf), scene::Transform({0.0f, 0.12f, 0.0f}), oakEdge});
    model.parts.push_back({"Tabletop",   std::move(topSlab),    scene::Transform({0.0f, kH - kTopT, 0.0f}), lightOak});

    // 3. Sách nghệ thuật & tách gốm nhỏ trang trí mặt bàn
    MeshData artBook, cupMesh;
    if (!PrimitiveGenerator::createCuboid(0.28f, 0.026f, 0.22f, artBook, outError) ||
        !PrimitiveGenerator::createCylinder(0.048f, 0.082f, 16, true, cupMesh, outError)) return false;
    model.parts.push_back({"Book_1", std::move(artBook), scene::Transform({-0.22f, kH, 0.04f}, {0.0f, 12.0f, 0.0f}), bookWhite});
    model.parts.push_back({"VaseBody_Revolution", std::move(cupMesh), scene::Transform({0.24f, kH, -0.05f}), ceramicTone});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) return false;
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createWallArt(FurnitureModel& outModel, std::string* outError)
{
    FurnitureModel model;
    model.name = "Framed Wall Art";
    model.type = FurnitureType::WallArt;

    const glm::vec4 oakFrame{0.62f, 0.49f, 0.36f, 1.0f};
    const glm::vec4 canvasBg{0.89f, 0.87f, 0.82f, 1.0f};
    const glm::vec4 shapeSand{0.76f, 0.70f, 0.62f, 1.0f};
    const glm::vec4 shapeCharcoal{0.20f, 0.20f, 0.21f, 1.0f};
    const glm::vec4 shapeClay{0.68f, 0.50f, 0.40f, 1.0f};

    constexpr float kW = 0.86f;
    constexpr float kH = 1.14f;
    constexpr float kD = 0.036f;
    constexpr float kFt = 0.032f;

    // 1. Khung gỗ sồi 4 cạnh + nền toan canvas
    MeshData fTop, fSide, canvas;
    if (!PrimitiveGenerator::createRoundedCuboid(kW, kFt, kD, 0.005f, 2, fTop, outError) ||
        !PrimitiveGenerator::createRoundedCuboid(kFt, kH - kFt * 2.0f, kD, 0.005f, 2, fSide, outError) ||
        !PrimitiveGenerator::createCuboid(kW - kFt * 2.0f, kH - kFt * 2.0f, 0.014f, canvas, outError)) return false;

    model.parts.push_back({"Frame_Bottom", fTop,  scene::Transform({0.0f, 0.0f, 0.0f}), oakFrame});
    model.parts.push_back({"Frame_Top",    fTop,  scene::Transform({0.0f, kH - kFt, 0.0f}), oakFrame});
    model.parts.push_back({"Frame_Left",   fSide, scene::Transform({-kW * 0.5f + kFt * 0.5f, kFt, 0.0f}), oakFrame});
    model.parts.push_back({"Frame_Right",  fSide, scene::Transform({ kW * 0.5f - kFt * 0.5f, kFt, 0.0f}), oakFrame});
    model.parts.push_back({"Canvas_Base",  std::move(canvas), scene::Transform({0.0f, kFt, -0.004f}), canvasBg});

    // 2. Bố cục hình học trừu tượng Bauhaus/Japandi nổi nhẹ trên mặt toan
    MeshData block1, block2, block3;
    if (!PrimitiveGenerator::createCuboid(0.36f, 0.52f, 0.006f, block1, outError) ||
        !PrimitiveGenerator::createCuboid(0.28f, 0.34f, 0.007f, block2, outError) ||
        !PrimitiveGenerator::createCuboid(0.22f, 0.26f, 0.008f, block3, outError)) return false;
    model.parts.push_back({"Art_Sand",     std::move(block1), scene::Transform({-0.14f, 0.38f, 0.005f}), shapeSand});
    model.parts.push_back({"Art_Clay",     std::move(block2), scene::Transform({ 0.16f, 0.24f, 0.006f}), shapeClay});
    model.parts.push_back({"Art_Charcoal", std::move(block3), scene::Transform({-0.06f, 0.16f, 0.007f}), shapeCharcoal});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) return false;
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createFloatingShelf(FurnitureModel& outModel, std::string* outError)
{
    FurnitureModel model;
    model.name = "Floating Wall Shelf";
    model.type = FurnitureType::FloatingShelf;

    const glm::vec4 walnut{0.44f, 0.32f, 0.22f, 1.0f};
    const glm::vec4 walnutDark{0.34f, 0.24f, 0.17f, 1.0f};
    const glm::vec4 ceramic{0.88f, 0.85f, 0.80f, 1.0f};
    const glm::vec4 sage{0.42f, 0.54f, 0.38f, 1.0f};

    constexpr float kW = 1.28f;
    constexpr float kD = 0.20f;

    // 1. Thanh kệ gỗ óc chó bo cạnh + gờ hậu gắn tường
    MeshData ledge, backLip;
    if (!PrimitiveGenerator::createRoundedCuboid(kW, 0.036f, kD, 0.009f, 2, ledge, outError) ||
        !PrimitiveGenerator::createRoundedCuboid(kW, 0.12f, 0.022f, 0.004f, 2, backLip, outError)) return false;
    model.parts.push_back({"ShelfLedge", std::move(ledge), scene::Transform({0.0f, 0.0f, 0.0f}), walnut});
    model.parts.push_back({"ShelfBack",  std::move(backLip), scene::Transform({0.0f, 0.036f, -kD * 0.5f + 0.011f}), walnutDark});

    // 2. Đồ decor nhỏ: bình gốm + chậu cây mini
    MeshData miniVase, miniPlant;
    if (!PrimitiveGenerator::createCylinder(0.042f, 0.14f, 16, true, miniVase, outError) ||
        !PrimitiveGenerator::createSphere(0.055f, 14, 10, miniPlant, outError)) return false;
    model.parts.push_back({"VaseBody_Revolution", std::move(miniVase), scene::Transform({ 0.34f, 0.036f, 0.01f}), ceramic});
    model.parts.push_back({"DecorPlant",          std::move(miniPlant), scene::Transform({-0.36f, 0.036f, 0.01f}), sage});

    model.recomputeBoundingBox();
    if (!model.validate(outError)) return false;
    outModel = std::move(model);
    return true;
}

bool FurnitureGenerator::createOpeningFixture(FurnitureType type, FurnitureModel& outModel, std::string* outError)
{
    FurnitureModel model;
    model.type = type;
    float width, height;
    switch (type) {
        case FurnitureType::PictureWindow:  model.name = "Picture Window";  width = 1.80f; height = 1.10f; break;
        case FurnitureType::CasementWindow: model.name = "Casement Window"; width = 1.40f; height = 1.10f; break;
        case FurnitureType::SlidingWindow:  model.name = "Sliding Window";  width = 1.55f; height = 0.95f; break;
        case FurnitureType::FlushDoor:      model.name = "Flush Door";      width = 0.92f; height = 2.12f; break;
        case FurnitureType::PanelDoor:      model.name = "Panel Door";      width = 0.96f; height = 2.16f; break;
        case FurnitureType::SlidingDoor:    model.name = "Sliding Door";    width = 1.12f; height = 2.18f; break;
        default: return failWith(outError, "Invalid window or door type.");
    }
    const bool window = isWindowType(type);
    const bool slidingDoor = type == FurnitureType::SlidingDoor;
    const glm::vec4 oak{0.63f, 0.46f, 0.30f, 1.0f};
    const glm::vec4 cream{0.84f, 0.80f, 0.74f, 1.0f};
    const glm::vec4 charcoal{0.16f, 0.19f, 0.21f, 1.0f};
    const glm::vec4 blue{0.51f, 0.69f, 0.79f, 1.0f};
    const glm::vec4 hardware{0.32f, 0.30f, 0.27f, 1.0f};
    const glm::vec4 frame = type == FurnitureType::PanelDoor || type == FurnitureType::CasementWindow ? cream :
                            type == FurnitureType::PictureWindow || slidingDoor ? oak : charcoal;
    constexpr float frameWidth = 0.052f;
    constexpr float frameDepth = 0.12f;
    const float jambX = (width - frameWidth) * 0.5f;
    const auto part = [&](const char* name, glm::vec3 size, glm::vec3 origin, const glm::vec4& color) {
        MeshData mesh;
        const float bevel = std::min(0.004f, 0.25f * std::min({size.x, size.y, size.z}));
        if (!PrimitiveGenerator::createRoundedCuboid(size.x, size.y, size.z, bevel, 2, mesh, outError)) {
            return false;
        }
        model.parts.push_back({name, std::move(mesh), scene::Transform(origin), color});
        return true;
    };

    if (window) {
        const float innerW = width - 2.0f * frameWidth;
        const float innerH = height - 2.0f * frameWidth;
        if (!part("Sill", {width, frameWidth, frameDepth}, {}, frame) ||
            !part("Head", {width, frameWidth, frameDepth}, {0.0f, height - frameWidth, 0.0f}, frame) ||
            !part("LeftJamb", {frameWidth, innerH, frameDepth}, {-jambX, frameWidth, 0.0f}, frame) ||
            !part("RightJamb", {frameWidth, innerH, frameDepth}, {jambX, frameWidth, 0.0f}, frame)) return false;

        if (type == FurnitureType::PictureWindow) {
            if (!part("Glazing", {innerW, innerH, 0.014f}, {0.0f, frameWidth, 0.0f}, blue)) return false;
        } else {
            // Cửa trượt có hai cánh lệch chiều sâu, cửa mở quay có hai cánh trên cùng mặt phẳng.
            const bool sliding = type == FurnitureType::SlidingWindow;
            const float paneOffset = innerW * 0.25f;
            const float trackOffset = sliding ? 0.023f : 0.0f;
            if (!part("GlazingLeft", {innerW * 0.5f, innerH, 0.014f},
                      {-paneOffset, frameWidth, -trackOffset}, blue) ||
                !part("GlazingRight", {innerW * 0.5f, innerH, 0.014f},
                      {paneOffset, frameWidth, trackOffset}, {0.61f, 0.76f, 0.84f, 1.0f}) ||
                !part("MeetingStile", {0.046f, innerH, 0.038f}, {0.0f, frameWidth, trackOffset}, frame) ||
                !part("WindowLatch", {0.022f, 0.10f, 0.018f}, {0.018f, height * 0.48f, 0.049f}, hardware)) return false;
            if (!sliding && !part("Crossbar", {innerW, 0.026f, 0.032f}, {0.0f, height * 0.63f, 0.0f}, frame)) return false;
        }
    } else if (slidingDoor) {
        if (!part("Track", {width, 0.045f, frameDepth}, {0.0f, height - 0.045f, 0.0f}, charcoal) ||
            !part("SlidingLeaf", {width - 0.14f, height - 0.12f, 0.055f}, {0.0f, 0.0f, 0.016f}, oak)) return false;
        for (const float x : {-0.32f, -0.16f, 0.0f, 0.16f, 0.32f}) {
            if (!part("VerticalSlat", {0.025f, height - 0.22f, 0.015f}, {x, 0.05f, 0.046f}, frame)) return false;
        }
        if (!part("Pull", {0.032f, 0.19f, 0.021f}, {0.425f, 0.94f, 0.049f}, hardware)) return false;
    } else {
        const float leafW = width - 2.0f * frameWidth - 0.012f;
        const float leafH = height - frameWidth - 0.014f;
        if (!part("LeftJamb", {frameWidth, height, frameDepth}, {-jambX, 0.0f, 0.0f}, frame) ||
            !part("RightJamb", {frameWidth, height, frameDepth}, {jambX, 0.0f, 0.0f}, frame) ||
            !part("Head", {width - 2.0f * frameWidth, frameWidth, frameDepth},
                  {0.0f, height - frameWidth, 0.0f}, frame) ||
            !part("DoorLeaf", {leafW, leafH, 0.052f}, {0.0f, 0.010f, 0.0f},
                  type == FurnitureType::PanelDoor ? cream : oak) ||
            !part("Escutcheon", {0.039f, 0.105f, 0.012f}, {leafW * 0.39f, 0.95f, 0.030f}, charcoal) ||
            !part("Lever", {0.103f, 0.022f, 0.027f}, {leafW * 0.34f, 1.010f, 0.046f}, hardware)) return false;
        if (type == FurnitureType::PanelDoor) {
            const glm::vec4 inlay{0.71f, 0.66f, 0.58f, 1.0f};
            if (!part("UpperPanel", {leafW - 0.18f, 0.94f, 0.019f}, {0.0f, 1.016f, 0.027f}, inlay) ||
                !part("LowerPanel", {leafW - 0.18f, 0.66f, 0.019f}, {0.0f, 0.15f, 0.027f}, inlay)) return false;
        }
    }

    model.recomputeBoundingBox();
    if (!model.validate(outError)) return false;
    outModel = std::move(model);
    return true;
}

} // namespace roomcraft::geometry
