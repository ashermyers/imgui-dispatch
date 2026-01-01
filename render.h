#pragma once
#include "types.h"
#include <imgui.h>

void DrawHexagon(ImDrawList* drawList, ImVec2 center, float radius, ImU32 color, float thickness, bool filled);
void RenderGame(GameContext& ctx, ImDrawList* bgDraw, ImVec2 displaySize, float centerX, float centerY);
void RenderHackingUI(GameContext& ctx, float centerX, float centerY);
void RenderHUD(GameContext& ctx, ImVec2 displaySize);
void RenderEndScreen(GameContext& ctx, ImVec2 displaySize, float centerX, float centerY, ImDrawList* bgDraw);

