#pragma once

struct Vec2 { 
    float x, y; 
    
    Vec2() : x(0), y(0) {}
    Vec2(float x, float y) : x(x), y(y) {}
};

float Length(Vec2 v);
Vec2 Normalize(Vec2 v);
float Dot(Vec2 a, Vec2 b);

