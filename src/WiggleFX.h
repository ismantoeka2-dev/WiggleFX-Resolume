#pragma once

#include <FFGLSDK.h>
#include <array>
#include <chrono>

class WiggleFX final : public CFFGLPlugin
{
public:
    WiggleFX();
    ~WiggleFX() override = default;

    FFResult InitGL(const FFGLViewportStruct* vp) override;
    FFResult ProcessOpenGL(ProcessOpenGLStruct* pGL) override;
    FFResult DeInitGL() override;

    FFResult SetFloatParameter(unsigned int index, float value) override;
    float GetFloatParameter(unsigned int index) override;
    char* GetParameterDisplay(unsigned int index) override;
    FFResult SetTime(double time) override;

    const char* GetShortName() override { return "WIGL"; }

private:
    enum Parameter : unsigned int
    {
        PositionX = 0,
        PositionY,
        Rotation,
        Scale,
        Frequency,
        Smoothness,
        RandomSeed,
        GlobalAmount,
        EnablePosition,
        EnableRotation,
        EnableScale,
        ParameterCount
    };

    static float ClampParameter(unsigned int index, float value);
    void RegisterFloatParameter(unsigned int index, const char* name, float minimum, float maximum);

    ffglex::FFGLShader shader;
    ffglex::FFGLScreenQuad quad;
    std::array<float, ParameterCount> parameters;

    std::chrono::steady_clock::time_point startTime;
    bool hasHostTime = false;
};
