#include "Frustum.h"

Frustum::Frustum(const float* projection, const float* modelView) {
    calculateFrustum(projection, modelView);
}
