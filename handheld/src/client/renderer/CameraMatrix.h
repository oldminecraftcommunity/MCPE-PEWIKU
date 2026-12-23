#pragma once

#include <cmath>

// Column-major and post-multiplied, like OpenGL. Drawing, culling and picking share it: OpenGL ES cannot
// give a matrix back
struct CameraMatrix {
    float data[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    void translate(float x, float y, float z) {
        for (int i = 0; i < 4; ++i)
            data[12 + i] += x * data[i] + y * data[4 + i] + z * data[8 + i];
    }

    void rotateX(float degrees) { rotate(4, 8, degrees); }
    void rotateY(float degrees) { rotate(8, 0, degrees); }
    void rotateZ(float degrees) { rotate(0, 4, degrees); }

    static CameraMatrix perspective(float fov, float aspect, float zNear, float zFar, float zoom, float x, float y) {
        CameraMatrix matrix;
        const float scale = zoom / std::tan(fov * Radians * 0.5f);
        matrix.data[0] = scale / aspect;
        matrix.data[5] = scale;
        matrix.data[8] = -x;
        matrix.data[9] = -y;
        matrix.data[10] = -(zFar + zNear) / (zFar - zNear);
        matrix.data[11] = -1;
        matrix.data[14] = -2 * zNear * zFar / (zFar - zNear);
        matrix.data[15] = 0;
        return matrix;
    }

private:
    static constexpr float Radians = 0.017453292519943295f;

    void rotate(int first, int second, float degrees) {
        const float c = std::cos(degrees * Radians);
        const float s = std::sin(degrees * Radians);
        for (int i = 0; i < 4; ++i) {
            const float a = data[first + i], b = data[second + i];
            data[first + i] = c * a + s * b;
            data[second + i] = c * b - s * a;
        }
    }
};
