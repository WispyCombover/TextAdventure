#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform float time;
uniform vec2 resolution;
uniform int themeMode;          // 0 = Default, 1 = 1983 COBOL Phosphor, 2 = BSOD Blue
uniform float crtCurvature;     // 0.0 = flat, 1.0 = subtle CRT curve
uniform float scanlineStrength; // 0.0 = off, 1.0 = subtle scanlines
uniform float glitchStrength;   // 0.0 = stable, >0.0 = CRT instability / flicker
uniform float powerAmount;      // 1.0 = normal, 0.0 -> 1.0 = CRT warm-up / collapse

out vec4 finalColor;

vec2 curveUV(vec2 uv) {
    if (crtCurvature <= 0.001) return uv;
    uv = uv * 2.0 - 1.0;
    vec2 offset = abs(uv.yx) / vec2(22.0, 18.0);
    uv = uv + uv * offset * offset * crtCurvature;
    uv = uv * 0.5 + 0.5;
    return uv;
}

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    vec2 uv = curveUV(fragTexCoord);

    // CRT Power-On / Power-Off beam collapse
    float pwr = clamp(powerAmount, 0.0, 1.0);
    if (pwr < 0.999) {
        // Første halvdel (0.0 -> 0.5): horisontal strek utvider seg fra midten
        // Andre halvdel (0.5 -> 1.0): vertikal høyde åpner seg til full skjerm
        float expandX = smoothstep(0.0, 0.45, pwr);
        float expandY = smoothstep(0.40, 1.0, pwr);

        vec2 centered = uv - 0.5;
        float halfW = max(0.002, 0.5 * expandX);
        float halfH = max(0.003, 0.5 * expandY);

        if (abs(centered.x) > halfW || abs(centered.y) > halfH) {
            finalColor = vec4(0.03, 0.04, 0.05, 1.0);
            return;
        }

        // Skaler UV til det synlige feltet og legg på ekstra fosforglød mens strålen er komprimert
        uv.x = 0.5 + (centered.x / max(0.02, expandX));
        uv.y = 0.5 + (centered.y / max(0.02, expandY));
    }


    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        finalColor = vec4(0.03, 0.04, 0.05, 1.0);
        return;
    }

    float flickerDip = 1.0;
    vec3 col;

    if (glitchStrength > 0.001) {
        // Intermittent burst envelope so low-level instability pulses naturally instead of shaking constantly
        float pulse = hash12(vec2(floor(time * 14.0), 1.0));
        float activeBurst = (glitchStrength > 0.30) ? 1.0 : smoothstep(0.68, 0.95, pulse);
        float amt = glitchStrength * activeBurst;

        // Horizontal scanline tearing on random bands
        float band = floor(uv.y * 55.0);
        float bandNoise = hash12(vec2(band, floor(time * 24.0))) * 2.0 - 1.0;
        float tear = (abs(bandNoise) > 0.65) ? (bandNoise * 0.012 * amt) : 0.0;

        // Subtle RGB chromatic split during glitch bursts
        float split = 0.0035 * amt;
        float r = texture(texture0, clamp(uv + vec2(tear + split, 0.0), 0.001, 0.999)).r;
        float g = texture(texture0, clamp(uv + vec2(tear, 0.0), 0.001, 0.999)).g;
        float b = texture(texture0, clamp(uv + vec2(tear - split, 0.0), 0.001, 0.999)).b;
        col = vec3(r, g, b);

        // Brief phosphor voltage dip ("flimmer")
        float dipNoise = hash12(vec2(floor(time * 30.0), 7.0));
        flickerDip = 1.0 - (dipNoise * 0.22 * amt);
    } else {
        col = texture(texture0, uv).rgb;
    }

    if (scanlineStrength > 0.001) {
        float scanline = sin(uv.y * resolution.y * 3.14159) * 0.012 * scanlineStrength;
        col -= scanline;
    }

    if (themeMode == 1) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = vec3(lum * 0.22, lum * 1.12 + 0.02, lum * 0.30);
    } else if (themeMode == 2) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = vec3(lum * 0.20, lum * 0.45 + 0.03, lum * 1.15 + 0.08);
    }

    float vig = uv.x * uv.y * (1.0 - uv.x) * (1.0 - uv.y);
    vig = clamp(pow(16.0 * vig, 0.05), 0.90, 1.0);
    col *= vig * flickerDip;

    if (pwr < 0.999) {
        float flashBoost = (1.0 - smoothstep(0.45, 1.0, pwr)) * 0.85;
        col += vec3(0.45, 0.85, 0.95) * flashBoost;
    }


    finalColor = vec4(col, 1.0) * fragColor;
}
