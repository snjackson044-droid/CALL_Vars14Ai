// FoxSpatial — the fox's 3D-7D spatial engine, ported from the C++
// console program (call_vars.cpp). Pure C++17, no Qt dependency,
// so it can be unit-tested standalone. The fox has a real position
// in 3D-7D space: VectorND holds the seven axes (X Y Z W V U T);
// DimensionEngine switches the active dimension count (3-7), rotates
// the fox through any two axes, and projects the 7D position down
// to 3D for display.

#pragma once

#include <array>
#include <cmath>

namespace FoxSpatial {

constexpr int kMaxDimensions = 7;
constexpr double kPi = 3.14159265358979323846;

struct VectorND {
    std::array<double, kMaxDimensions> c{};

    double& operator[](int i) { return c[i]; }
    double operator[](int i) const { return c[i]; }

    double magnitude() const {
        double sum = 0;
        for (double v : c) sum += v * v;
        return std::sqrt(sum);
    }

    double distance(const VectorND& other, int dimensions) const {
        double sum = 0;
        for (int i = 0; i < dimensions; ++i) {
            double d = c[i] - other.c[i];
            sum += d * d;
        }
        return std::sqrt(sum);
    }
};

class DimensionEngine {
public:
    bool setDimensions(int d) {
        if (d < 3 || d > 7) return false;
        dimensions_ = d;
        return true;
    }

    int getDimensions() const { return dimensions_; }

    void rotatePlane(VectorND& p, int axisA, int axisB, double degrees) const {
        if (axisA < 0 || axisB < 0 || axisA >= dimensions_ ||
            axisB >= dimensions_ || axisA == axisB) return;
        double angle = degrees * kPi / 180.0;
        double cosine = std::cos(angle);
        double sine = std::sin(angle);
        double a = p[axisA];
        double b = p[axisB];
        p[axisA] = a * cosine - b * sine;
        p[axisB] = a * sine + b * cosine;
    }

    // Project an N-dimensional point into 3D. Higher dimensions
    // influence the perspective.
    std::array<double, 3> project(const VectorND& p) const {
        std::array<double, 3> result = {p[0], p[1], p[2]};
        double perspective = 1.0;
        for (int i = 3; i < dimensions_; ++i) {
            perspective += p[i] * p[i] * 0.02;
        }
        for (double& v : result) v /= perspective;
        return result;
    }

private:
    int dimensions_ = 7;
};

} // namespace FoxSpatial
