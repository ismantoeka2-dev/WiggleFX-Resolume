#version 410 core

uniform sampler2D InputTexture;
uniform vec2 MaxUV;
uniform vec2 Resolution;
uniform float Time;

uniform float PositionX;
uniform float PositionY;
uniform float Rotation;
uniform float Scale;
uniform float Frequency;
uniform float Smoothness;
uniform float RandomSeed;
uniform float GlobalAmount;
uniform bool EnablePosition;
uniform bool EnableRotation;
uniform bool EnableScale;

in vec2 uv;
out vec4 fragColor;

float hash11(float value)
{
    return fract(sin(value) * 43758.5453123);
}

// One-dimensional, deterministic value noise. Smoothness blends linear
// interpolation with quintic interpolation while keeping the signal continuous.
float smoothRandom(float x, float seed, float smoothness)
{
    float cell = floor(x);
    float f = fract(x);

    float a = hash11(cell * 127.1 + seed * 311.7);
    float b = hash11((cell + 1.0) * 127.1 + seed * 311.7);

    float quintic = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float blend = mix(f, quintic, clamp(smoothness, 0.0, 1.0));
    return (mix(a, b, blend) * 2.0) - 1.0;
}

void main()
{
    float t = Time * max(Frequency, 0.001);
    float s = clamp(Smoothness, 0.0, 1.0);

    // Separate deterministic streams prevent all transform channels moving together.
    float nX = smoothRandom(t + 0.0,  RandomSeed + 11.0,  s);
    float nY = smoothRandom(t + 7.3,  RandomSeed + 37.0,  s);
    float nR = smoothRandom(t + 19.1, RandomSeed + 71.0,  s);
    float nS = smoothRandom(t + 31.7, RandomSeed + 113.0, s);

    float amount = clamp(GlobalAmount, 0.0, 1.0);
    float positionEnabled = EnablePosition ? 1.0 : 0.0;
    float rotationEnabled = EnableRotation ? 1.0 : 0.0;
    float scaleEnabled = EnableScale ? 1.0 : 0.0;

    vec2 offsetPixels = vec2(nX * PositionX, nY * PositionY)
                     * amount * positionEnabled;
    float angle = radians(nR * Rotation * amount * rotationEnabled);
    float scaleFactor = 1.0 + nS * (Scale * 0.01) * amount * scaleEnabled;
    scaleFactor = max(scaleFactor, 0.05);

    // Work in pixel coordinates so rotation remains circular on non-square frames.
    vec2 p = (uv - vec2(0.5)) * Resolution;
    p -= offsetPixels;

    // Inverse rotation and inverse scale map output pixels back to source pixels.
    float c = cos(angle);
    float sn = sin(angle);
    p = mat2(c, -sn, sn, c) * p;
    p /= scaleFactor;

    vec2 sourceUV = (p / Resolution) + vec2(0.5);

    // Transparent edges avoid smearing/stretching the edge texels when the image moves.
    if (sourceUV.x < 0.0 || sourceUV.x > 1.0 ||
        sourceUV.y < 0.0 || sourceUV.y > 1.0)
    {
        fragColor = vec4(0.0);
        return;
    }

    // Resolume's input/output colors are premultiplied; this transform preserves them.
    fragColor = texture(InputTexture, sourceUV * MaxUV);
}
