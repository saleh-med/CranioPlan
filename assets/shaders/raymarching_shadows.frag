#version 450

in vec2 uv;
out vec4 fragColor;

uniform sampler3D uVolume;
uniform mat4 uInvProj;
uniform mat4 uInvView;
uniform vec3 uCameraPos;

// voxel spacing (dx, dy, dz) in world units
uniform vec3 uSpacing;
// volume dimensions (nx, ny, nz)
uniform vec3 uDim;

// Light parameters
uniform vec3 uLightDir = normalize(vec3(1.0, 1.0, 1.0));
uniform float uShadowStep = 0.5;       // step size for soft shadow rays
uniform int uMaxShadowSteps = 10;      // number of steps along light
uniform float uShadowAttenuation = 0.2; // light attenuation per density
uniform float uExposure = 3.0;         // exposure for tone mapping

// Compute central difference gradient for shading
vec3 computeGradient(vec3 texCoord) {
    vec3 offset = vec3(1.0) / uDim;
    float dx = texture(uVolume, texCoord + vec3(offset.x, 0, 0)).r - texture(uVolume, texCoord - vec3(offset.x, 0, 0)).r;
    float dy = texture(uVolume, texCoord + vec3(0, offset.y, 0)).r - texture(uVolume, texCoord - vec3(0, offset.y, 0)).r;
    float dz = texture(uVolume, texCoord + vec3(0, 0, offset.z)).r - texture(uVolume, texCoord - vec3(0, 0, offset.z)).r;
    return normalize(vec3(dx, dy, dz));
}

bool intersectBox(vec3 rayOrigin, vec3 rayDir, out float tEnter, out float tExit) {
    vec3 halfSize = 0.5 * uSpacing * uDim;
    vec3 boxMin = -halfSize;
    vec3 boxMax =  halfSize;

    vec3 invDir = 1.0 / rayDir;
    vec3 t0s = (boxMin - rayOrigin) * invDir;
    vec3 t1s = (boxMax - rayOrigin) * invDir;

    vec3 tsmaller = min(t0s, t1s);
    vec3 tbigger  = max(t0s, t1s);

    tEnter = max(max(tsmaller.x, tsmaller.y), tsmaller.z);
    tExit  = min(min(tbigger.x, tbigger.y), tbigger.z);

    return tEnter <= tExit && tExit >= 0.0;
}

void main() {
    // --- 1. Reconstruct ray in world space ---
    vec4 ndc = vec4(uv * 2.0 - 1.0, 1.0, 1.0);
    vec4 eye = uInvProj * ndc;
    eye = vec4(eye.xy, -1.0, 0.0);
    vec3 rayDir = normalize((uInvView * eye).xyz);
    vec3 rayOrigin = uCameraPos;

    // --- 2. Intersect with volume bounds ---
    float tEnter, tExit;
    if (!intersectBox(rayOrigin, rayDir, tEnter, tExit)) {
        fragColor = vec4(0.0);
        return;
    }

    vec3 halfSize = 0.5 * uSpacing * uDim;
    vec3 boxMin = -halfSize;
    vec3 boxMax =  halfSize;

    vec3 accumColor = vec3(0.0);
    float accumAlpha = 0.0;

    float dt = min(uSpacing.x, min(uSpacing.y, uSpacing.z)) * 0.5;

    // --- 3. Ray march through volume ---
    for (float t = tEnter; t < tExit && accumAlpha < 0.98; t += dt) {
        vec3 posWS = rayOrigin + t * rayDir;
        vec3 texCoord = (posWS - boxMin) / (boxMax - boxMin);

        if (any(lessThan(texCoord, vec3(0.0))) || any(greaterThan(texCoord, vec3(1.0))))
            continue;

        float density = texture(uVolume, texCoord).r;

        // --- 3a. Compute gradient for shading ---
        vec3 normal = computeGradient(texCoord);

        // --- 3b. Directional lighting ---
        float diff = max(dot(normal, normalize(uLightDir)), 0.0);

        // --- 3c. Soft shadows along light direction ---
        float shadow = 1.0;
        vec3 shadowPos = posWS;
        for (int i = 0; i < uMaxShadowSteps; ++i) {
            shadowPos += uLightDir * uShadowStep;
            vec3 shadowTex = (shadowPos - boxMin) / (boxMax - boxMin);
            if (any(lessThan(shadowTex, vec3(0.0))) || any(greaterThan(shadowTex, vec3(1.0)))) break;
            float sd = texture(uVolume, shadowTex).r;
            shadow *= exp(-sd * uShadowAttenuation);
        }

        vec3 sampleColor = vec3(density) * diff * shadow;
        float sampleAlpha = density * 0.1;

        // --- 3d. Accumulate using front-to-back compositing ---
        accumColor += (1.0 - accumAlpha) * sampleColor * sampleAlpha;
        accumAlpha += (1.0 - accumAlpha) * sampleAlpha;
    }

    // --- 4. Tone mapping / exposure ---
    // exponential HDR mapping
    accumColor = vec3(1.0) - exp(-accumColor * uExposure);

    // logarithmic tone mapping
    // accumColor = log(1.0 + accumColor * uExposure) / log(1.0 + uExposure);

    fragColor = vec4(accumColor, accumAlpha);
}
