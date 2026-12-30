#ifndef __GEOMETRY_H__
#define __GEOMETRY_H__

#include <cmath>
#include <vector>
#include <cassert>
#include <iostream>

/// @brief Generic N-dimensional vector (primary template, not directly instantiated).
/// @tparam DIM Number of dimensions.
/// @tparam T   Component type (e.g. float, int).
///
/// Provides zero-initialization and bounds-checked element access via operator[].
/// Specializations for DIM=2,3,4 expose named fields (x, y, z, w) instead.
template <size_t DIM, typename T> struct vec {
    vec() { for (size_t i=DIM; i--; data_[i] = T()); }
          T& operator[](const size_t i)       { assert(i<DIM); return data_[i]; }
    const T& operator[](const size_t i) const { assert(i<DIM); return data_[i]; }
private:
    T data_[DIM];
};

// Convenience typedefs for commonly used vector types.
typedef vec<2, float> Vec2f;  ///< 2D float vector
typedef vec<3, float> Vec3f;  ///< 3D float vector (positions, directions, colors)
typedef vec<3, int  > Vec3i;  ///< 3D integer vector
typedef vec<4, float> Vec4f;  ///< 4D float vector (e.g. RGBA albedo weights)

/// @brief 2D vector specialization with named fields x and y.
/// @tparam T Component type.
template <typename T> struct vec<2,T> {
    vec() : x(T()), y(T()) {}                                   ///< Zero-initialize both components.
    vec(T X, T Y) : x(X), y(Y) {}                               ///< Construct from explicit values.
    template <class U> vec<2,T>(const vec<2,U> &v);             ///< Converting constructor (declared, not defined).
          T& operator[](const size_t i)       { assert(i<2); return i<=0 ? x : y; }        ///< Mutable element access.
    const T& operator[](const size_t i) const { assert(i<2); return i<=0 ? x : y; }  ///< Const element access.
    T x,y;  ///< Components
};

/// @brief 3D vector specialization with named fields x, y, z and norm/normalize helpers.
/// @tparam T Component type.
template <typename T> struct vec<3,T> {
    vec() : x(T()), y(T()), z(T()) {}                           ///< Zero-initialize all components.
    vec(T X, T Y, T Z) : x(X), y(Y), z(Z) {}                    ///< Construct from explicit values.
          T& operator[](const size_t i)       { assert(i<3); return i<=0 ? x : (1==i ? y : z); }        ///< Mutable element access.
    const T& operator[](const size_t i) const { assert(i<3); return i<=0 ? x : (1==i ? y : z); }  ///< Const element access.
    float norm() { return std::sqrt(x*x+y*y+z*z); }             ///< Euclidean length of the vector.
    vec<3,T> & normalize(T l=1) { *this = (*this)*(l/norm()); return *this; }  ///< Scale to length l (default 1), in-place.
    T x,y,z;  ///< Components
};

/// @brief 4D vector specialization with named fields x, y, z, w.
/// @tparam T Component type.
template <typename T> struct vec<4,T> {
    vec() : x(T()), y(T()), z(T()), w(T()) {}                   ///< Zero-initialize all components.
    vec(T X, T Y, T Z, T W) : x(X), y(Y), z(Z), w(W) {}         ///< Construct from explicit values.
          T& operator[](const size_t i)       { assert(i<4); return i<=0 ? x : (1==i ? y : (2==i ? z : w)); }        ///< Mutable element access.
    const T& operator[](const size_t i) const { assert(i<4); return i<=0 ? x : (1==i ? y : (2==i ? z : w)); }  ///< Const element access.
    T x,y,z,w;  ///< Components
};

/// @brief Dot product of two vectors: lhs · rhs.
template<size_t DIM,typename T> T operator*(const vec<DIM,T>& lhs, const vec<DIM,T>& rhs) {
    T ret = T();
    for (size_t i=DIM; i--; ret+=lhs[i]*rhs[i]);
    return ret;
}

/// @brief Component-wise vector addition: lhs + rhs.
template<size_t DIM,typename T>vec<DIM,T> operator+(vec<DIM,T> lhs, const vec<DIM,T>& rhs) {
    for (size_t i=DIM; i--; lhs[i]+=rhs[i]);
    return lhs;
}

/// @brief Component-wise vector subtraction: lhs - rhs.
template<size_t DIM,typename T>vec<DIM,T> operator-(vec<DIM,T> lhs, const vec<DIM,T>& rhs) {
    for (size_t i=DIM; i--; lhs[i]-=rhs[i]);
    return lhs;
}

/// @brief Scalar multiplication: lhs * rhs (each component scaled by rhs).
template<size_t DIM,typename T,typename U> vec<DIM,T> operator*(const vec<DIM,T> &lhs, const U& rhs) {
    vec<DIM,T> ret;
    for (size_t i=DIM; i--; ret[i]=lhs[i]*rhs);
    return ret;
}

/// @brief Unary negation: -lhs (each component negated).
template<size_t DIM,typename T> vec<DIM,T> operator-(const vec<DIM,T> &lhs) {
    return lhs*T(-1);
}

/// @brief Cross product of two 3D vectors: v1 × v2.
template <typename T> vec<3,T> cross(vec<3,T> v1, vec<3,T> v2) {
    return vec<3,T>(v1.y*v2.z - v1.z*v2.y, v1.z*v2.x - v1.x*v2.z, v1.x*v2.y - v1.y*v2.x);
}

/// @brief Stream output operator: prints components space-separated.
template <size_t DIM, typename T> std::ostream& operator<<(std::ostream& out, const vec<DIM,T>& v) {
    for(unsigned int i=0; i<DIM; i++) out << v[i] << " " ;
    return out ;
}
#endif //__GEOMETRY_H__
