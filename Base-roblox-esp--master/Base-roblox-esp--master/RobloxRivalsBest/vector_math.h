#pragma once
#include <cmath>

struct Vector2 {
    float x, y;

    Vector2() : x(0), y(0) {}
    Vector2(float x, float y) : x(x), y(y) {}

    Vector2 operator+(const Vector2& v) const { return Vector2(x + v.x, y + v.y); }
    Vector2 operator-(const Vector2& v) const { return Vector2(x - v.x, y - v.y); }
    Vector2 operator*(float f) const { return Vector2(x * f, y * f); }
    Vector2 operator/(float f) const { return Vector2(x / f, y / f); }

    float Distance(const Vector2& v) const {
        return std::sqrt(std::pow(x - v.x, 2) + std::pow(y - v.y, 2));
    }
};

struct Vector3 {
    float x, y, z;

    Vector3() : x(0), y(0), z(0) {}
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vector3 operator+(const Vector3& v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
    Vector3 operator-(const Vector3& v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
    Vector3 operator*(float f) const { return Vector3(x * f, y * f, z * f); }

    float Distance(const Vector3& v) const {
        return std::sqrt(std::pow(x - v.x, 2) + std::pow(y - v.y, 2) + std::pow(z - v.z, 2));
    }
};

struct Vector4 {
    float x, y, z, w;
};

struct Matrix4 {
    float data[16];

    Vector4 Multiply(const Vector4& v) const {
        return {
            v.x * data[0] + v.y * data[1] + v.z * data[2] + v.w * data[3],
            v.x * data[4] + v.y * data[5] + v.z * data[6] + v.w * data[7],
            v.x * data[8] + v.y * data[9] + v.z * data[10] + v.w * data[11],
            v.x * data[12] + v.y * data[13] + v.z * data[14] + v.w * data[15]
        };
    }
};
