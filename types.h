#pragma once
#include <vector>
#include <string>
#include "utils.h"

enum NodeType { NODE_START, NODE_SERVER, NODE_FIREWALL, NODE_DECOY, NODE_TARGET };
enum NodeStatus { LOCKED, ACTIVE, UNLOCKED };
enum GameState { STATE_LOADING, STATE_PLAYING, STATE_HACKING, STATE_WON, STATE_LOST };
enum Direction { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

struct Node {
    int id;
    float x, y;
    NodeType type;
    NodeStatus status;
};

struct Edge {
    int from;
    int to;
};

struct GameContext {
    std::vector<Node> nodes;
    std::vector<Edge> edges;
    int currentNodeIdx = 0;
    
    Vec2 camera = {0, 0};
    Vec2 shakeOffset = {0, 0};
    float shakeTimer = 0.0f;

    GameState state = STATE_LOADING;
    float trace = 0.0f;

    // Hacking State
    int hackTargetIdx = -1;
    std::vector<Direction> hackSequence;
    int hackProgress = 0;
    
    // Fluff
    std::string randomCode = "0x00";
    float fluffTimer = 0.0f;
};

