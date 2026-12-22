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
