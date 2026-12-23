#include <doctest/doctest.h>
#include "client/renderer/CameraMatrix.h"
#include "client/renderer/culling/Frustum.h"

TEST_CASE("The camera looks down negative Z and clips at the near and far planes") {
    const CameraMatrix projection = CameraMatrix::perspective(90, 2, 1, 100, 1, 0, 0);
    CameraMatrix view;
    Frustum f(projection.data, view.data);
    CHECK(f.pointInFrustum(0, 0, -2));
    CHECK_FALSE(f.pointInFrustum(0, 0, -0.5f));
    CHECK_FALSE(f.pointInFrustum(0, 0, -101));
    CHECK_FALSE(f.pointInFrustum(0, 0, 2));
    CHECK(f.pointInFrustum(3, 0, -2));
    CHECK_FALSE(f.pointInFrustum(0, 3, -2));

    view.rotateY(90);
    view.translate(-5, 0, 0);
    Frustum turned(projection.data, view.data);
    CHECK(turned.pointInFrustum(8, 0, 0));
    CHECK_FALSE(turned.pointInFrustum(4, 0, 0));
}

TEST_CASE("The extreme corners give the same visibility as all eight corners") {
    const CameraMatrix projection = CameraMatrix::perspective(70, 1.6f, 0.05f, 80, 1.1f, 0.1f, -0.2f);
    CameraMatrix view;
    view.rotateZ(4);
    view.rotateX(25);
    view.rotateY(130);
    const Frustum f(projection.data, view.data);

    for (float x = -96; x <= 96; x += 16)
        for (float y = -64; y <= 64; y += 16)
            for (float z = -96; z <= 96; z += 16) {
                bool visible = true, inside = true;
                for (const auto& plane : f.m_Frustum) {
                    int corners = 0;
                    for (int i = 0; i < 8; ++i) {
                        const float distance = plane[0] * (x + (i & 1 ? 16 : 0)) + plane[1] * (y + (i & 2 ? 16 : 0)) +
                                               plane[2] * (z + (i & 4 ? 16 : 0)) + plane[3];
                        if (distance > 0) ++corners;
                    }
                    visible = visible && corners > 0;
                    inside = inside && corners == 8;
                }
                CHECK(f.cubeInFrustum(x, y, z, x + 16, y + 16, z + 16) == visible);
                CHECK(f.cubeFullyInFrustum(x, y, z, x + 16, y + 16, z + 16) == inside);
            }
}
