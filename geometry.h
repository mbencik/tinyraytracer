#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <cmath>
#include <cassert>
#include <iostream>

// Forward declaration of the vector template.
// Specializations for DIM=2,3,4 are defined below.
template <size_t DIM, typename T> struct vec;

// Convenience typedefs for commonly used vector types.
typedef vec<2, float> Vec2f;  ///< 2D float vector
typedef vec<3, float> Vec3f;  ///< 3D float vector (positions, directions, colors)
typedef vec<3, int  > Vec3i;  ///< 3D integer vector
typedef vec<4, float> Vec4f;  ///< 4D float vector (e.g. RGBA albedo weights)

/// @brief 2D vector with named fields x and y.
/// @tparam T Component type (e.g. float, int).
template <typename T> struct vec<2,T> {
    T x, y;

    /// @brief Zero-initialize both components.
    vec() : x(T()), y(T()) {}

    /// @brief Construct from explicit values.
    vec(T X, T Y) : x(X), y(Y) {}

    /// @brief Mutable element access with bounds checking.
    T& operator[](const size_t i) {
        assert(i < 2);
        if (i == 0) return x;
        return y;
    }

    /// @brief Const element access with bounds checking.
    const T& operator[](const size_t i) const {
        assert(i < 2);
        if (i == 0) return x;
        return y;
    }
};

/// @brief 3D vector with named fields x, y, z and norm/normalize helpers.
/// @tparam T Component type (e.g. float, int).
template <typename T> struct vec<3,T> {
    T x, y, z;

    /// @brief Zero-initialize all components.
    vec() : x(T()), y(T()), z(T()) {}

    /// @brief Construct from explicit values.
    vec(T X, T Y, T Z) : x(X), y(Y), z(Z) {}

    /// @brief Mutable element access with bounds checking.
    T& operator[](const size_t i) {
        assert(i < 3);
        if (i == 0) return x;
        if (i == 1) return y;
        return z;
    }

    /// @brief Const element access with bounds checking.
    const T& operator[](const size_t i) const {
        assert(i < 3);
        if (i == 0) return x;
        if (i == 1) return y;
        return z;
    }

    /// @brief Euclidean length of the vector: sqrt(x² + y² + z²).
    float norm() const {
        return std::sqrt(x*x + y*y + z*z);
    }

    /// @brief Scale the vector to the given length (default 1.0), in-place.
    /// @param l Target length. Default is 1.0 (unit vector).
    /// @return Reference to this vector (after normalization).
    /// @note Asserts if the vector has zero length (cannot normalize).
    vec<3,T>& normalize(T l = 1) {
        const float len = norm();
        assert(len > 0 && "Cannot normalize a zero-length vector");
        const float scale = l / len;
        x *= scale;
        y *= scale;
        z *= scale;
        return *this;
    }
};

/// @brief 4D vector with named fields x, y, z, w.
/// @tparam T Component type (e.g. float, int).
template <typename T> struct vec<4,T> {
    T x, y, z, w;

    /// @brief Zero-initialize all components.
    vec() : x(T()), y(T()), z(T()), w(T()) {}

    /// @brief Construct from explicit values.
    vec(T X, T Y, T Z, T W) : x(X), y(Y), z(Z), w(W) {}

    /// @brief Mutable element access with bounds checking.
    T& operator[](const size_t i) {
        assert(i < 4);
        if (i == 0) return x;
        if (i == 1) return y;
        if (i == 2) return z;
        return w;
    }

    /// @brief Const element access with bounds checking.
    const T& operator[](const size_t i) const {
        assert(i < 4);
        if (i == 0) return x;
        if (i == 1) return y;
        if (i == 2) return z;
        return w;
    }
};

/// @brief Dot product of two vectors: lhs · rhs = sum of component-wise products.
template<size_t DIM, typename T>
T operator*(const vec<DIM,T>& lhs, const vec<DIM,T>& rhs) {
    T result = T();
    for (size_t i = 0; i < DIM; i++) {
        result += lhs[i] * rhs[i];
    }
    return result;
}

/// @brief Component-wise vector addition: lhs + rhs.
template<size_t DIM, typename T>
vec<DIM,T> operator+(vec<DIM,T> lhs, const vec<DIM,T>& rhs) {
    for (size_t i = 0; i < DIM; i++) {
        lhs[i] += rhs[i];
    }
    return lhs;
}

/// @brief Component-wise vector subtraction: lhs - rhs.
template<size_t DIM, typename T>
vec<DIM,T> operator-(vec<DIM,T> lhs, const vec<DIM,T>& rhs) {
    for (size_t i = 0; i < DIM; i++) {
        lhs[i] -= rhs[i];
    }
    return lhs;
}

/// @brief Scalar multiplication: each component of lhs is scaled by rhs.
template<size_t DIM, typename T, typename U>
vec<DIM,T> operator*(const vec<DIM,T>& lhs, const U& rhs) {
    vec<DIM,T> result;
    for (size_t i = 0; i < DIM; i++) {
        result[i] = lhs[i] * rhs;
    }
    return result;
}

/// @brief Unary negation: -lhs (each component is negated).
template<size_t DIM, typename T>
vec<DIM,T> operator-(const vec<DIM,T>& lhs) {
    return lhs * T(-1);
}

/// @brief Cross product of two 3D vectors: v1 × v2.
/// @return A vector perpendicular to both v1 and v2.
template <typename T>
vec<3,T> cross(const vec<3,T>& v1, const vec<3,T>& v2) {
    return vec<3,T>(
        v1.y * v2.z - v1.z * v2.y,
        v1.z * v2.x - v1.x * v2.z,
        v1.x * v2.y - v1.y * v2.x
    );
}

/// @brief Stream output operator: prints components space-separated.
template <size_t DIM, typename T>
std::ostream& operator<<(std::ostream& out, const vec<DIM,T>& v) {
    for (size_t i = 0; i < DIM; i++) {
        out << v[i] << " ";
    }
    return out;
}

#endif // GEOMETRY_H
