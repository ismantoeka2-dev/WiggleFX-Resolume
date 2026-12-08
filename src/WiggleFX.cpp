#include "WiggleFX.h"
#include "WiggleShaders.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace ffglex;

static CFFGLPluginInfo PluginInfo(
    PluginFactory<WiggleFX>,
    "WGFX",                         // Four-character persistent FFGL ID
    "Wiggle FX",
    2,                               // FFGL API major
    1,                               // FFGL API minor
    1,                               // Plugin major
    0,                               // Plugin minor
    FF_EFFECT,
    "Smooth random position, rotation and scale animation.",
    "Wiggle FX - Smooth Random Transform"
);

WiggleFX::WiggleFX()
    : parameters{
        24.0f,  // Position X (pixels)
        24.0f,  // Position Y (pixels)
        8.0f,   // Rotation (degrees)
        8.0f,   // Scale (percent, +/-)
        2.5f,   // Frequency (noise keyframes per second)
        90.0f,  // Smoothness (0-100)
        1.0f,   // Random seed
        100.0f, // Global amount (percent)
        1.0f,   // Enable position
        1.0f,   // Enable rotation
        1.0f    // Enable scale
    },
    startTime(std::chrono::steady_clock::now())
{
    SetMinInputs(1);
    SetMaxInputs(1);

    RegisterFloatParameter(PositionX, "Position X", 0.0f, 500.0f);
    RegisterFloatParameter(PositionY, "Position Y", 0.0f, 500.0f);
    RegisterFloatParameter(Rotation, "Rotation", 0.0f, 45.0f);
    RegisterFloatParameter(Scale, "Scale", 0.0f, 50.0f);
    RegisterFloatParameter(Frequency, "Frequency", 0.1f, 20.0f);
    RegisterFloatParameter(Smoothness, "Smoothness", 0.0f, 100.0f);

    SetParamInfof(RandomSeed, "Random Seed", FF_TYPE_INTEGER);
    SetParamRange(RandomSeed, 0.0f, 9999.0f);

    RegisterFloatParameter(GlobalAmount, "Global Amount", 0.0f, 100.0f);

    SetParamInfo(EnablePosition, "Enable Position", FF_TYPE_BOOLEAN, true);
    SetParamInfo(EnableRotation, "Enable Rotation", FF_TYPE_BOOLEAN, true);
    SetParamInfo(EnableScale, "Enable Scale", FF_TYPE_BOOLEAN, true);
}

void WiggleFX::RegisterFloatParameter(unsigned int index, const char* name, float minimum, float maximum)
{
    // FF_TYPE_STANDARD defaults are clamped to 0..1 by the SDK. The official
    // quickstart range helper restores the raw default after declaring its range;
    // do the same here so pixel/degree/percent defaults remain intact.
    SetParamInfof(index, name, FF_TYPE_STANDARD);
    SetParamRange(index, minimum, maximum);
    if (auto* info = FindParamInfo(index))
        info->defaultFloatVal = parameters[index];
}

float WiggleFX::ClampParameter(unsigned int index, float value)
{
    switch (index)
    {
        case PositionX:
        case PositionY:  return std::clamp(value, 0.0f, 500.0f);
        case Rotation:   return std::clamp(value, 0.0f, 45.0f);
        case Scale:      return std::clamp(value, 0.0f, 50.0f);
        case Frequency:  return std::clamp(value, 0.1f, 20.0f);
        case Smoothness: return std::clamp(value, 0.0f, 100.0f);
        case RandomSeed: return std::round(std::clamp(value, 0.0f, 9999.0f));
        case GlobalAmount:return std::clamp(value, 0.0f, 100.0f);
        case EnablePosition:
        case EnableRotation:
        case EnableScale: return value >= 0.5f ? 1.0f : 0.0f;
        default:          return value;
    }
}

FFResult WiggleFX::SetFloatParameter(unsigned int index, float value)
{
    if (index >= ParameterCount)
        return FF_FAIL;

    parameters[index] = ClampParameter(index, value);
    return FF_SUCCESS;
}

float WiggleFX::GetFloatParameter(unsigned int index)
{
    if (index >= ParameterCount)
        return 0.0f;

    return parameters[index];
}

char* WiggleFX::GetParameterDisplay(unsigned int index)
{
    static char display[32] = {};
    if (index >= ParameterCount)
        return nullptr;

    switch (index)
    {
        case PositionX:
        case PositionY:
            std::snprintf(display, sizeof(display), "%.0f px", parameters[index]);
            break;
        case Rotation:
            std::snprintf(display, sizeof(display), "%.1f deg", parameters[index]);
            break;
        case Scale:
        case Smoothness:
        case GlobalAmount:
            std::snprintf(display, sizeof(display), "%.0f%%", parameters[index]);
            break;
        case Frequency:
            std::snprintf(display, sizeof(display), "%.1f Hz", parameters[index]);
            break;
        case RandomSeed:
            std::snprintf(display, sizeof(display), "%.0f", parameters[index]);
            break;
        case EnablePosition:
        case EnableRotation:
        case EnableScale:
            std::snprintf(display, sizeof(display), "%s", parameters[index] >= 0.5f ? "ON" : "OFF");
            break;
        default:
            display[0] = '\0';
            break;
    }

    return display;
}

FFResult WiggleFX::SetTime(double time)
{
    hasHostTime = true;
    return CFFGLPlugin::SetTime(time);
}

FFResult WiggleFX::InitGL(const FFGLViewportStruct* vp)
{
    if (!shader.Compile(kWiggleVertexShader, kWiggleFragmentShader))
    {
        DeInitGL();
        FFGLLog::LogToHost("Wiggle FX: shader compilation failed.");
        return FF_FAIL;
    }

    if (!quad.Initialise())
    {
        DeInitGL();
        FFGLLog::LogToHost("Wiggle FX: screen quad initialization failed.");
        return FF_FAIL;
    }

    FFGLLog::LogToHost("Wiggle FX initialized.");
    return CFFGLPlugin::InitGL(vp);
}

FFResult WiggleFX::ProcessOpenGL(ProcessOpenGLStruct* pGL)
{
    if (pGL == nullptr || pGL->numInputTextures < 1 || pGL->inputTextures[0] == nullptr)
        return FF_FAIL;

    // Scoped bindings restore the OpenGL state expected by Resolume after this call.
    ScopedShaderBinding shaderBinding(shader.GetGLID());
    ScopedSamplerActivation activateSampler(0);
    Scoped2DTextureBinding textureBinding(pGL->inputTextures[0]->Handle);

    shader.Set("InputTexture", 0);

    const FFGLTexCoords maxCoords = GetMaxGLTexCoords(*pGL->inputTextures[0]);
    shader.Set("MaxUV", maxCoords.s, maxCoords.t);

    const float width = static_cast<float>(std::max(1, static_cast<int>(currentViewport.width)));
    const float height = static_cast<float>(std::max(1, static_cast<int>(currentViewport.height)));
    shader.Set("Resolution", width, height);

    float elapsed = 0.0f;
    if (hasHostTime)
        elapsed = static_cast<float>(hostTime);
    else
        elapsed = std::chrono::duration<float>(std::chrono::steady_clock::now() - startTime).count();
    shader.Set("Time", elapsed);

    shader.Set("PositionX", parameters[PositionX]);
    shader.Set("PositionY", parameters[PositionY]);
    shader.Set("Rotation", parameters[Rotation]);
    shader.Set("Scale", parameters[Scale]);
    shader.Set("Frequency", parameters[Frequency]);
    shader.Set("Smoothness", parameters[Smoothness] * 0.01f);
    shader.Set("RandomSeed", parameters[RandomSeed]);
    shader.Set("GlobalAmount", parameters[GlobalAmount] * 0.01f);
    shader.Set("EnablePosition", parameters[EnablePosition] >= 0.5f);
    shader.Set("EnableRotation", parameters[EnableRotation] >= 0.5f);
    shader.Set("EnableScale", parameters[EnableScale] >= 0.5f);

    quad.Draw();
    return FF_SUCCESS;
}

FFResult WiggleFX::DeInitGL()
{
    shader.FreeGLResources();
    quad.Release();
    return FF_SUCCESS;
}
