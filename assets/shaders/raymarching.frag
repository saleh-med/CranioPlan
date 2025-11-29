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

bool intersectBox(vec3 rayOrigin, vec3 rayDir, out float tEnter, out float tExit) {
    // Physical half-size of the volume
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
    // 1. Reconstruct ray in world space
    vec4 ndc = vec4(uv * 2.0 - 1.0, 1.0, 1.0);
    vec4 eye = uInvProj * ndc;
    eye = vec4(eye.xy, -1.0, 0.0);
    vec3 rayDir = normalize((uInvView * eye).xyz);
    vec3 rayOrigin = uCameraPos;

    // 2. Intersect with physical volume bounds
    float tEnter, tExit;
    if (!intersectBox(rayOrigin, rayDir, tEnter, tExit)) {
        fragColor = vec4(0.0);
        return;
    }

    // 3. March through volume
    vec3 halfSize = 0.5 * uSpacing * uDim;
    vec3 boxMin = -halfSize;
    vec3 boxMax =  halfSize;

    vec3 accumColor = vec3(0.0);
    float accumAlpha = 0.0;

    // Step size: pick smallest voxel spacing for stable sampling
    float dt = min(uSpacing.x, min(uSpacing.y, uSpacing.z)) * 0.5;

    for (float t = tEnter; t < tExit && accumAlpha < 0.98; t += dt) {
        vec3 posWS = rayOrigin + t * rayDir;

        // Remap from [boxMin, boxMax] → [0,1]³ for texture sampling
        vec3 texCoord = (posWS - boxMin) / (boxMax - boxMin);

        // Skip if outside [0,1]³ (numerical safety)
        if (any(lessThan(texCoord, vec3(0.0))) || any(greaterThan(texCoord, vec3(1.0))))
            continue;

        float density = texture(uVolume, texCoord).r;

        // Simple transfer function: grayscale
        vec3 sampleColor = vec3(density);
        float sampleAlpha = density * 0.1;

        accumColor += (1.0 - accumAlpha) * sampleColor * sampleAlpha;
        accumAlpha += (1.0 - accumAlpha) * sampleAlpha;
    }

    fragColor = vec4(accumColor, accumAlpha);
}