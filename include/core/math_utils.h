#pragma once
// Math utilities — Vec3, Quaternion, helpers

#include <cmath>
#include <cstdlib>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Vec3 {
    float x, y, z;
    Vec3(float x_=0, float y_=0, float z_=0) : x(x_), y(y_), z(z_) {}
    Vec3 operator+(const Vec3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(const Vec3& o) { x+=o.x; y+=o.y; z+=o.z; return *this; }
    float length() const { return sqrtf(x*x + y*y + z*z); }
    Vec3 normalized() const { float l=length(); return l>0 ? Vec3{x/l,y/l,z/l} : Vec3{}; }
    float dot(const Vec3& o) const { return x*o.x + y*o.y + z*o.z; }
    Vec3 cross(const Vec3& o) const { return {y*o.z-z*o.y, z*o.x-x*o.z, x*o.y-y*o.x}; }
};

struct Quat {
    float w, x, y, z;
    Quat(float w_=1, float x_=0, float y_=0, float z_=0) : w(w_), x(x_), y(y_), z(z_) {}

    Quat operator*(const Quat& q) const {
        return {
            w*q.w - x*q.x - y*q.y - z*q.z,
            w*q.x + x*q.w + y*q.z - z*q.y,
            w*q.y - x*q.z + y*q.w + z*q.x,
            w*q.z + x*q.y - y*q.x + z*q.w
        };
    }

    Quat conjugate() const { return {w, -x, -y, -z}; }

    void normalize() {
        float len = sqrtf(w*w + x*x + y*y + z*z);
        if (len > 0) { w/=len; x/=len; y/=len; z/=len; }
    }

    static Quat fromAxisAngle(Vec3 axis, float angleRad) {
        float half = angleRad * 0.5f;
        float s = sinf(half);
        return {cosf(half), axis.x*s, axis.y*s, axis.z*s};
    }

    // Build quaternion from orthonormal axes (right, up, forward)
    static Quat fromAxes(Vec3 right, Vec3 up, Vec3 fwd) {
        // Rotation matrix columns: right=X, up=Y, forward=-Z (we use -Z forward)
        // m00=right.x  m01=up.x  m02=-fwd.x
        // m10=right.y  m11=up.y  m12=-fwd.y
        // m20=right.z  m21=up.z  m22=-fwd.z
        float m00 = right.x, m11 = up.y, m22 = -fwd.z;
        float m01 = up.x, m02 = -fwd.x;
        float m10 = right.y, m12 = -fwd.y;
        float m20 = right.z, m21 = up.z;
        float trace = m00 + m11 + m22;
        Quat q;
        if (trace > 0) {
            float s = sqrtf(trace + 1.0f) * 2.0f;
            q.w = 0.25f * s;
            q.x = (m21 - m12) / s;
            q.y = (m02 - m20) / s;
            q.z = (m10 - m01) / s;
        } else if (m00 > m11 && m00 > m22) {
            float s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
            q.w = (m21 - m12) / s;
            q.x = 0.25f * s;
            q.y = (m01 + m10) / s;
            q.z = (m02 + m20) / s;
        } else if (m11 > m22) {
            float s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
            q.w = (m02 - m20) / s;
            q.x = (m01 + m10) / s;
            q.y = 0.25f * s;
            q.z = (m12 + m21) / s;
        } else {
            float s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
            q.w = (m10 - m01) / s;
            q.x = (m02 + m20) / s;
            q.y = (m12 + m21) / s;
            q.z = 0.25f * s;
        }
        q.normalize();
        return q;
    }

    Vec3 rotate(const Vec3& v) const {
        Quat qv(0, v.x, v.y, v.z);
        Quat result = (*this) * qv * conjugate();
        return {result.x, result.y, result.z};
    }

    Vec3 forward() const { return rotate(Vec3(0, 0, -1)); }
    Vec3 right()   const { return rotate(Vec3(1, 0, 0)); }
    Vec3 up()      const { return rotate(Vec3(0, 1, 0)); }

    void toMatrix(float m[16]) const {
        float xx=x*x, yy=y*y, zz=z*z;
        float xy=x*y, xz=x*z, yz=y*z;
        float wx=w*x, wy=w*y, wz=w*z;
        m[0]=1-2*(yy+zz); m[1]=2*(xy+wz);   m[2]=2*(xz-wy);   m[3]=0;
        m[4]=2*(xy-wz);   m[5]=1-2*(xx+zz); m[6]=2*(yz+wx);   m[7]=0;
        m[8]=2*(xz+wy);   m[9]=2*(yz-wx);   m[10]=1-2*(xx+yy); m[11]=0;
        m[12]=0;           m[13]=0;           m[14]=0;            m[15]=1;
    }
};

inline float randf(float lo, float hi) {
    return lo + (hi - lo) * ((float)rand() / RAND_MAX);
}

inline float deg2rad(float d) { return d * (float)M_PI / 180.0f; }
inline float rad2deg(float r) { return r * 180.0f / (float)M_PI; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

inline float applyDeadzone(float val, float dz) {
    if (fabsf(val) < dz) return 0.0f;
    float sign = val > 0 ? 1.0f : -1.0f;
    return sign * (fabsf(val) - dz) / (1.0f - dz);
}
