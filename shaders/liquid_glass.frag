in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uBackdrop;
uniform sampler2D uBlurred;
uniform vec2 uResolution;

uniform vec4 uRect;
uniform float uRadius;

uniform float uRefraction;
uniform float uDispersion;
uniform float uFrost;
uniform float uSpecular;
uniform vec4 uTintColor;
uniform float uShadowAlpha;
uniform float uIsPill;
uniform float uTime;
uniform vec4 uClick; // (clickX, clickY, ageSec, activeFlag >0.5)
uniform float uTranslucentGlass;
uniform float uCustomOpacity;

// Accurate, continuous Signed Distance Field for rounded rectangle
float sdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

// Stable, high-precision SDF normal gradient
vec2 calcSdfNormal(vec2 p, vec2 b, float r) {
    const float eps = 1.0;
    float dx = sdRoundedBox(p + vec2(eps, 0.0), b, r) - sdRoundedBox(p - vec2(eps, 0.0), b, r);
    float dy = sdRoundedBox(p + vec2(0.0, eps), b, r) - sdRoundedBox(p - vec2(0.0, eps), b, r);
    vec2 g = vec2(dx, dy);
    float len = length(g);
    return (len > 1e-4) ? (g / len) : vec2(0.0, -1.0);
}

// Safe border-clamped texture sampling with frost mix
vec3 sampleGlass(vec2 uv, float frostMix) {
    vec2 clamped = clamp(uv, vec2(0.002), vec2(0.998));
    vec3 sharp = texture(uBackdrop, clamped).rgb;
    vec3 blurred = texture(uBlurred, clamped).rgb;
    return mix(sharp, blurred, clamp(frostMix, 0.0, 1.0));
}

void main() {
    // Window coordinate mapping (top-left origin for consistent UI geometry)
    vec2 px = vec2(gl_FragCoord.x, uResolution.y - gl_FragCoord.y);

    vec2 halfSize = uRect.zw * 0.5;
    vec2 center = uRect.xy + halfSize;
    vec2 local = px - center;
    float minDim = min(halfSize.x, halfSize.y);
    float radius = min(uRadius, minDim);

    float sd = sdRoundedBox(local, halfSize, radius);

    // Soft drop shadow (only evaluated when uShadowAlpha > 0.01)
    float shadow = 0.0;
    if (uShadowAlpha > 0.01) {
        float shadowDist = sdRoundedBox(local - vec2(0.0, 3.5), halfSize + vec2(0.5), radius + 0.5);
        shadow = (1.0 - smoothstep(-2.0, 18.0, shadowDist)) * uShadowAlpha;
    }

    // Geometry discard test
    if (sd > 1.2) {
        if (shadow < 0.003) {
            discard;
        }
        // Shadow premultiplied alpha (darkens background underneath)
        fragColor = vec4(0.0, 0.0, 0.0, shadow);
        return;
    }

    // Antialiased panel boundary mask (smooth 1.4px edge)
    float bodyMask = 1.0 - smoothstep(-0.8, 0.8, sd);
    float depthInside = max(-sd, 0.0);

    // Meniscus perimeter curvature with corner droplet boost
    vec2 n = calcSdfNormal(local, halfSize, radius);
    float cornerWeight = clamp(abs(n.x * n.y) * 2.0, 0.0, 1.0);
    float cornerBoost = 1.0 + 0.35 * cornerWeight;
    float bezelWidth = clamp(minDim * 0.28, 4.0, 12.0);
    float edgeT = clamp(1.0 - depthInside / bezelWidth, 0.0, 1.0);
    float rimCurve = (pow(edgeT, 2.2) * 0.75 + pow(edgeT, 4.0) * 0.35) * cornerBoost;

    vec2 baseUv = vec2(px.x / uResolution.x, 1.0 - px.y / uResolution.y);
    vec2 pxToUv = 1.0 / max(uResolution, vec2(1.0));

    // Meniscus perimeter refraction bend + optical center dome lens
    vec2 rimBend = -n * rimCurve * (14.0 * uRefraction) * pxToUv;
    vec2 centerLens = -local * pxToUv * (0.012 * uRefraction);

    // Subtle click pulse propagation on mouse down
    vec2 clickRefract = vec2(0.0);
    float clickGlint = 0.0;
    if (uClick.w > 0.5 && uClick.z >= 0.0 && uClick.z < 0.30 && sd < 0.0) {
        vec2 clickLocal = uClick.xy - center;
        if (sdRoundedBox(clickLocal, halfSize, radius) <= 2.0) {
            float tClick = uClick.z / 0.30;
            float env = sin(tClick * 3.14159) * (1.0 - tClick);
            float distC = length(px - uClick.xy);
            float ring = exp(-abs(distC - tClick * 120.0) * 0.08) * env;
            vec2 dirC = (distC > 0.5) ? ((px - uClick.xy) / distC) : vec2(0.0);
            clickRefract = dirC * ring * (3.0 * uRefraction) * pxToUv;
            clickGlint = env * 0.08;
        }
    }

    vec2 refractedUv = clamp(baseUv + rimBend + centerLens + clickRefract, vec2(0.002), vec2(0.998));

    // 3-tap spectral dispersion along the curved meniscus rim
    vec2 dispOffset = n * pow(edgeT, 2.0) * (2.8 * uDispersion) * pxToUv;
    float localFrost = clamp(uFrost + rimCurve * 0.12, 0.0, 1.0);

    vec3 colR = sampleGlass(refractedUv + dispOffset, localFrost);
    vec3 colG = sampleGlass(refractedUv, localFrost);
    vec3 colB = sampleGlass(refractedUv - dispOffset, localFrost);
    vec3 refracted = vec3(colR.r, colG.g, colB.b);

    // Vibrancy enhancement (Apple HIG: boost saturation so colors behind glass stay lively)
    float luma = dot(refracted, vec3(0.2126, 0.7152, 0.0722));
    vec3 vibrant = mix(vec3(luma), refracted, 1.22);

    // Vertical ambient sheen gradient
    float vertSheen = smoothstep(halfSize.y, -halfSize.y, local.y);
    vec3 glassColor = mix(vibrant, uTintColor.rgb, uTintColor.a);
    glassColor += vec3(0.035 * vertSheen - 0.015 * (1.0 - vertSheen) + clickGlint);

    // Apple signature dual-diagonal specular lighting (45-degree key light + bounce fill)
    vec2 keyLightDir = normalize(vec2(-0.7071, -0.7071));
    float keyGlint = pow(max(dot(n, keyLightDir), 0.0), 2.5);
    float bounceGlint = pow(max(dot(n, -keyLightDir), 0.0), 3.0) * 0.65;
    float diagShine = (keyGlint + bounceGlint) * (1.0 + 0.3 * cornerWeight);

    // Inner caustic meniscus glow
    float innerKiss = pow(edgeT, 2.6) * smoothstep(0.0, 1.4, depthInside);
    glassColor += vec3(0.95, 0.98, 1.0) * innerKiss * (0.08 + 0.22 * diagShine) * uSpecular;

    // Razor-sharp 1px outer edge highlight (hairline specular rim)
    float razorRim = smoothstep(1.15, 0.0, depthInside);
    float rimAlpha = razorRim * (0.18 + 0.52 * diagShine) * uSpecular;
    glassColor = mix(glassColor, vec3(0.98, 0.99, 1.0), clamp(rimAlpha, 0.0, 0.75));

    // Dynamic opacity & translucent glass blending
    float baseTranslucent = (uCustomOpacity >= 0.0)
        ? uCustomOpacity
        : clamp(0.26 + uFrost * 0.34 + uTintColor.a * 0.60 + rimCurve * 0.28 + razorRim * 0.35, 0.22, 0.88);
    float panelAlpha = mix(1.0, baseTranslucent, clamp(uTranslucentGlass, 0.0, 1.0));

    // Correct premultiplied alpha output for Wayland/GTK layer-shell compositor
    vec3 premultColor = clamp(glassColor, 0.0, 1.0) * (bodyMask * panelAlpha);
    float outAlpha = bodyMask * panelAlpha + shadow * (1.0 - bodyMask);
    fragColor = vec4(premultColor, outAlpha);
}
