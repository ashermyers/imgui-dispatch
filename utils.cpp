#include "utils.h"
#include <cmath>

float Length(Vec2 v) { 
    return std::sqrt(v.x * v.x + v.y * v.y); 
}

Vec2 Normalize(Vec2 v) {
    float l = Length(v);
    if (l == 0) return {0, 0};
    return {v.x / l, v.y / l};
}

float Dot(Vec2 a, Vec2 b) { 
    return a.x * b.x + a.y * b.y; 
}

