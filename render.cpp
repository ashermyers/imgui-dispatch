#include "render.h"
#include "config.h"
#include "types.h"
#include "game.h"
#include <imgui.h>
#include <cmath>

// Colors
const ImU32 COL_BG = IM_COL32(0, 0, 0, 255);
const ImU32 COL_GREEN_DIM = IM_COL32(20, 83, 45, 255);
const ImU32 COL_GREEN_BRIGHT = IM_COL32(74, 222, 128, 255);
const ImU32 COL_GREEN_GLOW = IM_COL32(34, 197, 94, 100);
const ImU32 COL_RED = IM_COL32(239, 68, 68, 255);
const ImU32 COL_AMBER = IM_COL32(245, 158, 11, 255);
const ImU32 COL_DECOY = IM_COL32(2, 44, 34, 255);

void DrawHexagon(ImDrawList* drawList, ImVec2 center, float radius, ImU32 color, float thickness, bool filled) {
    ImVec2 points[6];
    for (int i = 0; i < 6; i++) {
        float angle_deg = 60.0f * i;
        float angle_rad = angle_deg * PI / 180.0f;
        points[i] = ImVec2(center.x + radius * cos(angle_rad), center.y + radius * sin(angle_rad));
    }
    if (filled)
        drawList->AddConvexPolyFilled(points, 6, color);
    
    drawList->AddPolyline(points, 6, color, ImDrawFlags_Closed, thickness);
}

void RenderGame(GameContext& ctx, ImDrawList* bgDraw, ImVec2 displaySize, float centerX, float centerY) {
    // Background Fill
    bgDraw->AddRectFilled(ImVec2(0,0), displaySize, IM_COL32(5, 10, 5, 255));

    // Grid Lines
    float gridOffX = fmod(ctx.camera.x + ctx.shakeOffset.x, 50.0f);
    float gridOffY = fmod(ctx.camera.y + ctx.shakeOffset.y, 50.0f);
    for(float x = gridOffX; x < displaySize.x; x+=50) 
        bgDraw->AddLine(ImVec2(x, 0), ImVec2(x, displaySize.y), IM_COL32(34, 197, 94, 20));
    for(float y = gridOffY; y < displaySize.y; y+=50) 
        bgDraw->AddLine(ImVec2(0, y), ImVec2(displaySize.x, y), IM_COL32(34, 197, 94, 20));

    // Coordinate Helper
    auto ToScreen = [&](float wx, float wy) -> ImVec2 {
        return ImVec2(
            wx + ctx.camera.x + centerX + ctx.shakeOffset.x,
            wy + ctx.camera.y + centerY + ctx.shakeOffset.y
        );
    };

    for (const auto& edge : ctx.edges) {
        int fIdx = -1, tIdx = -1;
        // Quick lookup
        for(size_t i=0; i<ctx.nodes.size(); i++) {
            if(ctx.nodes[i].id == edge.from) fIdx = i;
            if(ctx.nodes[i].id == edge.to) tIdx = i;
        }

        if (fIdx != -1 && tIdx != -1) {
            Node& n1 = ctx.nodes[fIdx];
            Node& n2 = ctx.nodes[tIdx];
            ImVec2 p1 = ToScreen(n1.x, n1.y);
            ImVec2 p2 = ToScreen(n2.x, n2.y);
            bool isActive = (n1.status != LOCKED && n2.status != LOCKED);
            bgDraw->AddLine(p1, p2, isActive ? COL_GREEN_BRIGHT : COL_GREEN_DIM, isActive ? 2.0f : 1.0f);
        }
    }

    for (const auto& node : ctx.nodes) {
        ImVec2 pos = ToScreen(node.x, node.y);
        
        if (pos.x < -50 || pos.x > displaySize.x + 50 || pos.y < -50 || pos.y > displaySize.y + 50) continue;

        bool isCurrent = (ctx.nodes[ctx.currentNodeIdx].id == node.id);
        ImU32 stroke = COL_GREEN_DIM;
        ImU32 fill   = IM_COL32(0,0,0,200);

        if (isCurrent) {
            stroke = COL_GREEN_BRIGHT;
            fill = IM_COL32(34, 197, 94, 50);
            bgDraw->AddCircle(pos, HEX_RADIUS * 1.5f, COL_GREEN_GLOW, 32, 2.0f);
        } else if (node.status == UNLOCKED) {
            fill = IM_COL32(6, 78, 59, 255);
        }

        if (node.type == NODE_FIREWALL) stroke = (node.status == UNLOCKED) ? COL_GREEN_BRIGHT : COL_RED;
        if (node.type == NODE_TARGET) { stroke = COL_AMBER; if(node.status==LOCKED) fill = IM_COL32(180, 83, 9, 100); }
        if (node.type == NODE_DECOY) stroke = COL_DECOY;

        DrawHexagon(bgDraw, pos, HEX_RADIUS, stroke, isCurrent ? 3.0f : 2.0f, false);
        DrawHexagon(bgDraw, pos, HEX_RADIUS, fill, 0, true);

        // Node Icons/Text
        const char* lbl = "";
        if(node.type == NODE_START) lbl = "ROOT";
        if(node.type == NODE_TARGET) lbl = "CORE";
        if(node.type == NODE_FIREWALL) lbl = (node.status==UNLOCKED) ? "OK" : "LOCK";
        if(isCurrent) lbl = ">_";
        
        if(lbl[0]) {
            ImVec2 sz = ImGui::CalcTextSize(lbl);
            bgDraw->AddText(ImVec2(pos.x-sz.x/2, pos.y-sz.y/2), stroke, lbl);
        }
    }
}

void RenderHackingUI(GameContext& ctx, float centerX, float centerY) {
    if (ctx.state != STATE_HACKING) return;

    // Force the window to the center of the screen
    ImGui::SetNextWindowPos(ImVec2(centerX, centerY), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(300, 180));
    
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.8f, 0.2f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);

    if (ImGui::Begin("##HackWindow", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
        
        // Header
        ImGui::Separator();
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "FIREWALL DETECTED");
        ImGui::TextColored(ImVec4(0.5, 0.5, 0.5, 1), "BYPASS SEQUENCE REQUIRED");
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Spacing();

        // Arrows Container
        float totalWidth = ctx.hackSequence.size() * 35.0f;
        ImGui::SetCursorPosX((300 - totalWidth) * 0.5f); // Center contents

        for (size_t i = 0; i < ctx.hackSequence.size(); i++) {
            Direction d = ctx.hackSequence[i];
            bool isDone = i < ctx.hackProgress;
            bool isCurrent = i == ctx.hackProgress;

            // Color Logic
            ImVec4 btnCol = ImVec4(0.1f, 0.1f, 0.1f, 1);
            ImVec4 txtCol = ImVec4(0.5f, 0.5f, 0.5f, 1);
            if (isDone) { btnCol = ImVec4(0, 0.5f, 0, 1); txtCol = ImVec4(0, 1, 0, 1); }
            if (isCurrent) { btnCol = ImVec4(0.2f, 0.8f, 0.2f, 1); txtCol = ImVec4(0, 0, 0, 1); }

            // Determine Arrow Char
            const char* arrow = "?";
            if (d == DIR_UP) arrow = "^";
            if (d == DIR_DOWN) arrow = "v";
            if (d == DIR_LEFT) arrow = "<";
            if (d == DIR_RIGHT) arrow = ">";

            ImGui::PushStyleColor(ImGuiCol_Button, btnCol);
            ImGui::PushStyleColor(ImGuiCol_Text, txtCol);
            
            ImGui::Button(arrow, ImVec2(30, 30));
            
            ImGui::PopStyleColor(2);
            ImGui::SameLine();
        }
        
        ImGui::Dummy(ImVec2(0, 20));
        ImGui::SetCursorPosX(10);
        ImGui::TextColored(ImVec4(0, 1, 0, 1), "INPUT: ARROW KEYS");

    }
    ImGui::End();
    
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void RenderHUD(GameContext& ctx, ImVec2 displaySize) {
    ImGui::SetNextWindowPos(ImVec2(20, 20));
    ImGui::Begin("HUD_L", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);
    ImGui::TextColored(ImVec4(0, 1, 0, 1), "STATUS: CONNECTED");
    ImGui::TextColored(ImVec4(0.5, 0.8, 0.5, 1), "MEM: %s", ctx.randomCode.c_str());
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(displaySize.x - 220, 20));
    ImGui::Begin("HUD_R", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);
    ImGui::TextColored(ImVec4(1, 0.2f, 0.2f, 1), "TRACE: %.1f%%", ctx.trace);
    ImGui::ProgressBar(ctx.trace / 100.0f, ImVec2(200, 15));
    ImGui::End();
}

void RenderEndScreen(GameContext& ctx, ImVec2 displaySize, float centerX, float centerY, ImDrawList* bgDraw) {
    if (ctx.state != STATE_WON && ctx.state != STATE_LOST) return;

    bgDraw->AddRectFilled(ImVec2(0,0), displaySize, IM_COL32(0,0,0, 220));
    ImGui::SetNextWindowPos(ImVec2(centerX, centerY), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::Begin("EndScreen", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);
    
    ImGui::SetWindowFontScale(2.0f);
    if(ctx.state == STATE_WON) ImGui::TextColored(ImVec4(0,1,0,1), "ACCESS GRANTED");
    else ImGui::TextColored(ImVec4(1,0,0,1), "CONNECTION TERMINATED");
    ImGui::SetWindowFontScale(1.0f);
    
    ImGui::Dummy(ImVec2(0,20));
    if(ImGui::Button("REINITIALIZE CONNECTION", ImVec2(250, 40))) {
        GenerateLevel(ctx);
    }
    ImGui::End();
}

