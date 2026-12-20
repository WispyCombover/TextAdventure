#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform float time;
uniform vec2 resolution;
uniform int themeMode;       // 0 = DefaultAnsi, 1 = CobolPhosphor (green), 2 = BlueScreen (BSOD)
uniform float crtCurvature;  // 0.0 = flat, 1.0 = full CRT bulge
uniform float scanlineStrength; // 0.0..1.0

out vec4 finalColor;

vec2 curveUV(vec2 uv) {
    if (crtCurvature <= 0.001) return uv;
    uv = uv * 2.0 - 1.0;
    vec2 offset = abs(uv.yx) / vec2(7.5, 6.0);
    uv = uv + uv * offset * offset * crtCurvature;
    uv = uv * 0.5 + 0.5;
    return uv;
}

void main() {
    vec2 uv = curveUV(fragTexCoord);

    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        finalColor = vec4(0.03, 0.04, 0.05, 1.0);
        return;
    }

    float aberration = 0.0009 * crtCurvature;
    float r = texture(texture0, uv + vec2(aberration, 0.0)).r;
    float g = texture(texture0, uv).g;
    float b = texture(texture0, uv - vec2(aberration, 0.0)).b;
    vec3 col = vec3(r, g, b);

    // Theme tinting: COBOL green phosphor or BSOD blue phosphor
    if (themeMode == 1) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = vec3(lum * 0.22, lum * 1.15 + 0.015, lum * 0.35);
    } else if (themeMode == 2) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = vec3(lum * 0.28 + 0.02, lum * 0.48 + 0.05, lum * 1.25 + 0.14);
    }

    // Horizontal scanlines + subtle rolling refresh bar
    float scanline = sin(uv.y * resolution.y * 1.5) * (0.055 * scanlineStrength);
    float roll = sin(uv.y * 6.0 - time * 1.8) * (0.014 * scanlineStrength);
    col -= scanline;
    col += roll;

    // Soft CRT corner vignette
    float vig = uv.x * uv.y * (1.0 - uv.x) * (1.0 - uv.y);
    vig = clamp(pow(16.0 * vig, 0.14), 0.72, 1.0);
    col *= mix(1.0, vig, crtCurvature);

    finalColor = vec4(col, 1.0) * fragColor;
}
