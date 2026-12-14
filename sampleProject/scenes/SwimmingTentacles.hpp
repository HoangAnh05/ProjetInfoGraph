#pragma once

#include <HierarchicalRenderable.hpp>

class Viewer;

constexpr float tau = 6.28318530718f;
constexpr float floatPeriod = 4.0f;
constexpr float travelDuration = 15.0f;
constexpr float strokeCount = 3.0f;
constexpr float powerStrokeEnd = 0.40f;
const glm::vec3 joyGlow(1.0f, 0.14f, 0.53f);

inline float strokeCycles(float time)
{
    return time * strokeCount / travelDuration;
}

inline float joyGlowStrength(float time)
{
    return glm::smoothstep(0.55f * travelDuration, 0.93f * travelDuration, time);
}

enum class TentaclePose { Opening, Seated, Floating };

ShaderProgramPtr addTentacleShader(Viewer& viewer);
void attachSwimmingTentacles(const HierarchicalRenderablePtr& character, const ShaderProgramPtr& shader,
                             bool isRyan, TentaclePose pose);
