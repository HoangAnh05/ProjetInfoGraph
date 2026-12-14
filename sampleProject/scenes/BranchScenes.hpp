#pragma once

#include <HierarchicalRenderable.hpp>

class Viewer;

constexpr float shootingDuration = 18.2f;

HierarchicalRenderablePtr initializeNeonEncounter(Viewer& viewer);
void updateNeonEncounterCamera(Viewer& viewer, float time);
HierarchicalRenderablePtr initializeShooting(Viewer& viewer);
void updateShootingCamera(Viewer& viewer, float time);
