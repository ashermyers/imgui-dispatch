#include "game.h"
#include "config.h"
#include "types.h"
#include "utils.h"
#include <imgui.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>

void GenerateLevel(GameContext& ctx) {
    ctx.nodes.clear();
    ctx.edges.clear();
    float cx = 0;
    float cy = 0;
    const int pathLength = 30;

    for (int i = 0; i < pathLength; i++) {
        NodeType type = NODE_SERVER;
        NodeStatus status = LOCKED;

        if (i == 0) { type = NODE_START; status = ACTIVE; }
        else if (i == pathLength - 1) { type = NODE_TARGET; }
        else if (i % 6 == 0) { type = NODE_FIREWALL; }

        ctx.nodes.push_back({i, cx, cy, type, status});

        // Zig Zag
        cx += NODE_SPACING;
        if (i % 2 == 0) cy += ((rand() % 100) > 50 ? 70.0f : -70.0f);

        if (i > 0) ctx.edges.push_back({i - 1, i});
    }

    // Decoys
    int mainNodeCount = ctx.nodes.size();
    int extraId = mainNodeCount;
    for (int i = 0; i < mainNodeCount; i++) {
        if (ctx.nodes[i].type == NODE_SERVER && (rand() % 100) > 60) {
            float dx = ctx.nodes[i].x + ((rand() % 200 - 100) / 100.0f * 120.0f);
            float dy = ctx.nodes[i].y + ((rand() % 100) > 50 ? 130.0f : -130.0f);
            
            ctx.nodes.push_back({extraId, dx, dy, NODE_DECOY, LOCKED});
            ctx.edges.push_back({i, extraId});
            extraId++;
        }
    }

    ctx.currentNodeIdx = 0;
    ctx.state = STATE_PLAYING;
    ctx.trace = 0.0f;
}

void TriggerShake(GameContext& ctx, float duration) {
    ctx.shakeTimer = duration;
}

void StartHack(GameContext& ctx, int nodeIdx) {
    ctx.state = STATE_HACKING;
    ctx.hackTargetIdx = nodeIdx;
    ctx.hackProgress = 0;
    ctx.hackSequence.clear();
    
    int len = 6 + (rand() % 3);
    for(int i=0; i<len; i++) {
        ctx.hackSequence.push_back(static_cast<Direction>(rand() % 4));
    }
}

void MoveToNode(GameContext& ctx, int nodeIdx) {
    ctx.currentNodeIdx = nodeIdx;
    
    // Unlock new node
    if (ctx.nodes[nodeIdx].status == LOCKED) 
        ctx.nodes[nodeIdx].status = ACTIVE;
    
    // Previous node becomes unlocked (visited)
    for(auto& n : ctx.nodes) {
        if (n.id != nodeIdx && n.status == ACTIVE) n.status = UNLOCKED;
    }
    
    ctx.nodes[nodeIdx].status = ACTIVE;

    if (ctx.nodes[nodeIdx].type == NODE_TARGET) {
        ctx.state = STATE_WON;
    }
}

void AttemptMove(GameContext& ctx, int targetIdx) {
    Node& target = ctx.nodes[targetIdx];
    
    if (target.type == NODE_FIREWALL && target.status != UNLOCKED) {
        StartHack(ctx, targetIdx);
    } else if (target.type == NODE_DECOY) {
        ctx.trace = std::min(ctx.trace + 10.0f, 100.0f);
        TriggerShake(ctx, 0.2f);
    } else {
        MoveToNode(ctx, targetIdx);
    }
}

void HandleInput(GameContext& ctx) {
    if (ctx.state == STATE_WON || ctx.state == STATE_LOST) {
        if (ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            GenerateLevel(ctx);
        }
        return;
    }

    Direction inputDir;
    bool hasInput = false;

    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) { inputDir = DIR_UP; hasInput = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) { inputDir = DIR_DOWN; hasInput = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) { inputDir = DIR_LEFT; hasInput = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) { inputDir = DIR_RIGHT; hasInput = true; }

    if (!hasInput) return;

    if (ctx.state == STATE_PLAYING) {
        // Navigation Logic
        Vec2 dirVec = {0,0};
        if (inputDir == DIR_UP) dirVec = {0, -1};
        if (inputDir == DIR_DOWN) dirVec = {0, 1};
        if (inputDir == DIR_LEFT) dirVec = {-1, 0};
        if (inputDir == DIR_RIGHT) dirVec = {1, 0};

        Node& current = ctx.nodes[ctx.currentNodeIdx];
        int bestMatch = -1;
        float bestScore = -1.0f;

        for (const auto& edge : ctx.edges) {
            int neighborIdx = -1;
            if (edge.from == current.id) neighborIdx = edge.to;
            else if (edge.to == current.id) neighborIdx = edge.from;

            if (neighborIdx != -1) {
                // Find actual index in vector (assuming id matches index mostly, but doing search to be safe)
                int vecIdx = -1;
                for(int i=0; i<ctx.nodes.size(); i++) if(ctx.nodes[i].id == neighborIdx) vecIdx = i;

                if (vecIdx != -1) {
                    Node& neighbor = ctx.nodes[vecIdx];
                    Vec2 toNeighbor = {neighbor.x - current.x, neighbor.y - current.y};
                    Vec2 nNorm = Normalize(toNeighbor);
                    float d = Dot(nNorm, dirVec);
                    
                    if (d > 0.5f && d > bestScore) {
                        bestScore = d;
                        bestMatch = vecIdx;
                    }
                }
            }
        }

        if (bestMatch != -1) {
            AttemptMove(ctx, bestMatch);
        } else {
            TriggerShake(ctx, 0.2f);
        }
    } 
    else if (ctx.state == STATE_HACKING) {
        if (inputDir == ctx.hackSequence[ctx.hackProgress]) {
            ctx.hackProgress++;
            if (ctx.hackProgress >= ctx.hackSequence.size()) {
                // Hack Success
                ctx.nodes[ctx.hackTargetIdx].status = UNLOCKED;
                ctx.state = STATE_PLAYING;
                MoveToNode(ctx, ctx.hackTargetIdx);
                ctx.trace = std::max(ctx.trace - 15.0f, 0.0f);
            }
        } else {
            // Hack Fail
            TriggerShake(ctx, 0.3f);
            ctx.trace = std::min(ctx.trace + 8.0f, 100.0f);
            ctx.hackProgress = 0;
        }
    }
}

void UpdateGame(GameContext& ctx, float dt) {
    if (ctx.state == STATE_PLAYING || ctx.state == STATE_HACKING) {
        ctx.trace += 1.0f * dt; 
        if (ctx.trace >= 100.0f) ctx.state = STATE_LOST;

        // Fluff code update
        ctx.fluffTimer += dt;
        if (ctx.fluffTimer > 0.15f) {
            char buff[10];
            snprintf(buff, 10, "0x%X", rand() % 0xFFFFFF);
            ctx.randomCode = std::string(buff);
            ctx.fluffTimer = 0;
        }
    }

    // Camera Update (Smooth Follow)
    Node& currentNode = ctx.nodes[ctx.currentNodeIdx];
    float targetCamX = -currentNode.x;
    float targetCamY = -currentNode.y;
    ctx.camera.x += (targetCamX - ctx.camera.x) * 5.0f * dt;
    ctx.camera.y += (targetCamY - ctx.camera.y) * 5.0f * dt;

    // Shake logic
    if (ctx.shakeTimer > 0) {
        ctx.shakeTimer -= dt;
        ctx.shakeOffset.x = (rand() % 10 - 5.0f);
        ctx.shakeOffset.y = (rand() % 10 - 5.0f);
    } else {
        ctx.shakeOffset = {0,0};
    }
}

