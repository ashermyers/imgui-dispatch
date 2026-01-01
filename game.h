#pragma once
#include "types.h"

void GenerateLevel(GameContext& ctx);
void TriggerShake(GameContext& ctx, float duration);
void StartHack(GameContext& ctx, int nodeIdx);
void MoveToNode(GameContext& ctx, int nodeIdx);
void AttemptMove(GameContext& ctx, int targetIdx);
void HandleInput(GameContext& ctx);
void UpdateGame(GameContext& ctx, float dt);

