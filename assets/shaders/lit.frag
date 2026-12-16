#version 330 core

// Must match Renderer.cpp
const int MAX_DIRECTIONAL_LIGHTS = 1;
const int MAX_POINT_LIGHTS = 8;
const int MAX_SPOT_LIGHTS = 4;

struct DirectionalLight {
    vec3 direction;  // the way the light travels, normalized
    vec3 color;      // color × intensity
};

// A point, or a straight strip from position - halfSpan to position + halfSpan
struct PointLight {
    vec3 position;
    vec3 halfSpan;  // zero for a single point
    vec3 color;     // color × intensity
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;  // the cone axis, normalized
    vec3 color;      // color × intensity
    float constant;
    float linear;
    float quadratic;
    float innerCutOff;  // cos of the inner cone angle: full brightness inside
    float outerCutOff;  // cos of the outer cone angle: no light outside
};

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;

uniform vec3 color;
uniform sampler2D diffuseMap;
uniform bool hasDiffuseMap;
uniform sampler2D heightMap;
uniform bool hasHeightMap;
uniform float bumpDepth;  // metres between height 0 and 1
uniform float shininess;
uniform float specularStrength;
uniform float opacity;  // multiplies the diffuse map's alpha (above 1 makes it denser)
uniform int alphaMode;  // Material::AlphaMode: 0 = blend, 1 = mask (cut-out), 2 = opaque
uniform float alphaCutoff;
uniform float translucency;  // share of the light on the far side of the surface that passes through it

uniform vec3 viewPosition;
uniform vec3 ambientColor;
uniform DirectionalLight directionalLights[MAX_DIRECTIONAL_LIGHTS];
uniform int directionalLightCount;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int pointLightCount;
uniform SpotLight spotLights[MAX_SPOT_LIGHTS];
uniform int spotLightCount;

out vec4 fragColor;

// Adds the Blinn–Phong diffuse and specular light of one light; toLight and toViewer are normalized,
// weight = attenuation × spot factor. The sums are kept apart: only the diffuse part is scaled by alpha
void addBlinnPhong(vec3 toLight, vec3 lightColor, float weight, vec3 normal, vec3 toViewer,
                   inout vec3 diffuseSum, inout vec3 specularSum) {
    float facing = dot(normal, toLight);
    float diffuse = max(facing, 0.0);
    float specular = 0.0;
    // No highlight on the side of the surface that the light does not reach
    if (facing > 0.0) {
        vec3 halfway = normalize(toLight + toViewer);
        specular = pow(max(dot(normal, halfway), 0.0), shininess);
    } else {
        // A thin translucent surface (sheer fabric) lets part of the light from its far side through
        diffuse = -facing * translucency;
    }
    diffuseSum += lightColor * weight * diffuse;
    specularSum += lightColor * weight * specular * specularStrength;
}

// Distance falloff of a point or spot light
float attenuation(float constant, float linear, float quadratic, float lightDistance) {
    return 1.0 / (constant + linear * lightDistance + quadratic * lightDistance * lightDistance);
}

// Normal tilted by the slope of the height map (bump mapping, Mikkelsen's surface gradient).
// The surface directions come from the screen-space derivatives of the position,
// so the meshes need no tangents. height is in metres
vec3 bumpedNormal(vec3 normal, float height) {
    vec3 dPositionDx = dFdx(worldPosition);
    vec3 dPositionDy = dFdy(worldPosition);
    vec3 r1 = cross(dPositionDy, normal);
    vec3 r2 = cross(normal, dPositionDx);
    float determinant = dot(dPositionDx, r1);
    vec3 surfaceGradient = sign(determinant) * (dFdx(height) * r1 + dFdy(height) * r2);
    return normalize(abs(determinant) * normal - surfaceGradient);
}

void main() {
    vec3 baseColor = color;
    float alpha = opacity;
    if (hasDiffuseMap) {
        vec4 texel = texture(diffuseMap, texCoord);
        baseColor *= texel.rgb;
        alpha *= texel.a;
    }
    // opacity above 1 makes a thin texture denser and keeps its alpha pattern; full cover is the limit
    alpha = min(alpha, 1.0);
    // Mask and opaque parts are drawn without blending, but the output multiplies the diffuse light by alpha,
    // so the alpha they keep must be 1
    if (alphaMode == 1) {
        // Cut-out: drop the transparent texels (leaf outlines), draw the rest fully opaque.
        // discard only in the ALPHA_MASK variant: its presence turns off early depth testing for the whole program
#ifdef ALPHA_MASK
        if (alpha < alphaCutoff) {
            discard;
        }
#endif
        alpha = 1.0;
    } else if (alphaMode == 2) {
        alpha = 1.0;
    }

    // Interpolation shortens the normal, so normalize again
    vec3 normal = normalize(worldNormal);
    // Surfaces are visible from both sides; light the side the camera sees
    if (!gl_FrontFacing) {
        normal = -normal;
    }
    vec3 toViewer = normalize(viewPosition - worldPosition);

    // hasHeightMap is a uniform, so the derivatives inside bumpedNormal are in uniform control flow
    float occlusion = 1.0;
    if (hasHeightMap) {
        float height = texture(heightMap, texCoord).r;
        normal = bumpedNormal(normal, height * bumpDepth);
        // Low places (gaps between boards, between bouclé loops) get less of the light bounced around the room
        occlusion = height;
    }

    // Light reaching the surface; the diffuse sum is multiplied by the base color at the end
    vec3 diffuseSum = ambientColor * occlusion;
    vec3 specularSum = vec3(0.0);
    for (int i = 0; i < directionalLightCount; ++i) {
        addBlinnPhong(-directionalLights[i].direction, directionalLights[i].color, 1.0,
                      normal, toViewer, diffuseSum, specularSum);
    }
    for (int i = 0; i < pointLightCount; ++i) {
        // A strip lights each fragment from its nearest point on the strip
        vec3 lightPoint = pointLights[i].position;
        vec3 halfSpan = pointLights[i].halfSpan;
        float halfSpanSquared = dot(halfSpan, halfSpan);
        if (halfSpanSquared > 0.0) {
            float along = clamp(dot(worldPosition - lightPoint, halfSpan) / halfSpanSquared, -1.0, 1.0);
            lightPoint += along * halfSpan;
        }
        vec3 offset = lightPoint - worldPosition;
        float lightDistance = length(offset);
        vec3 toLight = offset / lightDistance;
        float falloff = attenuation(pointLights[i].constant, pointLights[i].linear, pointLights[i].quadratic,
                                    lightDistance);
        addBlinnPhong(toLight, pointLights[i].color, falloff, normal, toViewer, diffuseSum, specularSum);
    }
    for (int i = 0; i < spotLightCount; ++i) {
        vec3 offset = spotLights[i].position - worldPosition;
        float lightDistance = length(offset);
        vec3 toLight = offset / lightDistance;
        float falloff = attenuation(spotLights[i].constant, spotLights[i].linear, spotLights[i].quadratic,
                                    lightDistance);
        // 1 inside the inner cone, 0 outside the outer one, a smooth edge between them
        float cosAngle = dot(toLight, -spotLights[i].direction);
        float spotFactor = clamp((cosAngle - spotLights[i].outerCutOff)
                                 / (spotLights[i].innerCutOff - spotLights[i].outerCutOff), 0.0, 1.0);
        addBlinnPhong(toLight, spotLights[i].color, falloff * spotFactor, normal, toViewer,
                      diffuseSum, specularSum);
    }
    // Premultiplied alpha (blending GL_ONE, GL_ONE_MINUS_SRC_ALPHA): the highlight is added in full,
    // so it shows on nearly clear glass like a reflection. Opaque parts have alpha 1
    fragColor = vec4(diffuseSum * baseColor * alpha + specularSum, alpha);
}
