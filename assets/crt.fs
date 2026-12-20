#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform float time;
uniform vec2 resolution;
uniform int themeMode;          // 0 = Default, 1 = 1983 COBOL Phosphor, 2 = BSOD Blue
uniform float crtCurvature;     // 0.0 = flat, 1.0 = subtle CRT curve
uniform float scanlineStrength; // 0.0 = off, 1.0 = subtle scanlines

out vec4 finalColor;

vec2 curveUV(vec2 uv) {
    if (crtCurvature <= 0.001) return uv;
    uv = uv * 2.0 - 1.0;
    vec2 offset = abs(uv.yx) / vec2(22.0, 18.0); // Very subtle CRT glass curve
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

    vec3 col = texture(texture0, uv).rgb;

    // Ultra-clean scanlines that never blur small sidebar text
    if (scanlineStrength > 0.001) {
        float scanline = sin(uv.y * resolution.y * 3.14159) * 0.012 * scanlineStrength;
        col -= scanline;
    }

    // Theme tinting
    if (themeMode == 1) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = vec3(lum * 0.22, lum * 1.12 + 0.02, lum * 0.30);
    } else if (themeMode == 2) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = vec3(lum * 0.20, lum * 0.45 + 0.03, lum * 1.15 + 0.08);
    }

    // Gentle corner vignette
    float vig = uv.x * uv.y * (1.0 - uv.x) * (1.0 - uv.y);
    vig = clamp(pow(16.0 * vig, 0.05), 0.90, 1.0);
    col *= vig;

    finalColor = vec4(col, 1.0) * fragColor;
}
