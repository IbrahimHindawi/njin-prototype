#version 430 core
in vec2 UV;
out vec4 FragColor;

// Scene inputs
uniform sampler2D uColor;   // colorTex (scene color)
uniform sampler2D uNormal;  // normalTex encoded [0..1] (view-space)
uniform sampler2D uDepth;   // depthTex (hardware depth)

// Params
uniform vec2  uInvTexSize;      // (1/W, 1/H)
uniform float uNear;            // camera near
uniform float uFar;             // camera far
uniform float uStrength   = 1.0;
uniform float uThresholdLo = 0.03;   // slightly higher defaults for stability
uniform float uThresholdHi = 0.07;

// Weights
uniform float uLumaWeight   = 0.10;  // downweight luma: causes texture noise
uniform float uNormalWeight = 1.20;  // main geometry edges
uniform float uDepthWeight  = 1.00;  // silhouettes / contacts

// New: controls
uniform float uKernelScale   = 1.0;   // 0.8..1.2 typical; >1 thickens lines
uniform float uNormalDotEps  = 0.03;  // ignore tiny normal diffs (0.02..0.06)
uniform float uDepthEps      = 0.0015;// ignore tiny depth diffs (linearized)

// Ink
uniform vec3  uOutlineColor = vec3(0.0);

// Debug modes: 0=final, 1=mask, 2=luma, 3=normal, 4=depth
uniform int   uDebug = 0;

// -------------------- Utils --------------------
float luma(vec3 c){ return dot(c, vec3(0.299,0.587,0.114)); }

float linearizeDepth(float z){
    float ndc = z*2.0 - 1.0;
    float lin = (2.0*uNear*uFar) / (uFar + uNear - ndc*(uFar - uNear));
    return clamp(lin / uFar, 0.0, 1.0);
}

vec3  colorAt(vec2 uv){ return texture(uColor,  uv).rgb; }
vec3  normAt (vec2 uv){ return texture(uNormal, uv).xyz * 2.0 - 1.0; }
float depthAt(vec2 uv){ return linearizeDepth(texture(uDepth, uv).r); }

// -------------------- Scharr core --------------------
const mat3 KX = mat3( 3,  0, -3,
                     10,  0,-10,
                      3,  0, -3);
const mat3 KY = mat3( 3, 10,  3,
                      0,  0,  0,
                     -3,-10, -3);

float scharrMag(mat3 m){
    float gx = dot(KX[0], m[0]) + dot(KX[1], m[1]) + dot(KX[2], m[2]);
    float gy = dot(KY[0], m[0]) + dot(KY[1], m[1]) + dot(KY[2], m[2]);
    gx *= (1.0/32.0); gy *= (1.0/32.0);
    return sqrt(gx*gx + gy*gy);
}

// -------------------- Edge sources --------------------
float edgeFromLuma(vec2 uv){
    vec2 o = uInvTexSize * uKernelScale;
    mat3 m;
    m[0][0] = luma(colorAt(uv + vec2(-o.x,  o.y)));
    m[0][1] = luma(colorAt(uv + vec2( 0.0 ,  o.y)));
    m[0][2] = luma(colorAt(uv + vec2( o.x ,  o.y)));
    m[1][0] = luma(colorAt(uv + vec2(-o.x,  0.0)));
    m[1][1] = luma(colorAt(uv));
    m[1][2] = luma(colorAt(uv + vec2( o.x ,  0.0)));
    m[2][0] = luma(colorAt(uv + vec2(-o.x, -o.y)));
    m[2][1] = luma(colorAt(uv + vec2( 0.0 , -o.y)));
    m[2][2] = luma(colorAt(uv + vec2( o.x , -o.y)));
    return scharrMag(m);
}

float edgeFromNormals(vec2 uv){
    vec2 o = uInvTexSize * uKernelScale;
    vec3 c = normalize(normAt(uv));
    // Build a scalar map of gated normal differences
    mat3 m;
    vec3 n;
    n = normalize(normAt(uv + vec2(-o.x,  o.y))); m[0][0] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    n = normalize(normAt(uv + vec2( 0.0 ,  o.y))); m[0][1] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    n = normalize(normAt(uv + vec2( o.x ,  o.y))); m[0][2] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    n = normalize(normAt(uv + vec2(-o.x,  0.0))); m[1][0] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
                                               m[1][1] = 0.0;
    n = normalize(normAt(uv + vec2( o.x ,  0.0))); m[1][2] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    n = normalize(normAt(uv + vec2(-o.x, -o.y))); m[2][0] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    n = normalize(normAt(uv + vec2( 0.0 , -o.y))); m[2][1] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    n = normalize(normAt(uv + vec2( o.x , -o.y))); m[2][2] = max(0.0, (1.0 - dot(n, c)) - uNormalDotEps);
    return scharrMag(m);
}

float edgeFromDepth(vec2 uv){
    vec2 o = uInvTexSize * uKernelScale;
    float dc = depthAt(uv);
    mat3 m;
    m[0][0] = max(0.0, abs(depthAt(uv + vec2(-o.x,  o.y)) - dc) - uDepthEps);
    m[0][1] = max(0.0, abs(depthAt(uv + vec2( 0.0 ,  o.y)) - dc) - uDepthEps);
    m[0][2] = max(0.0, abs(depthAt(uv + vec2( o.x ,  o.y)) - dc) - uDepthEps);
    m[1][0] = max(0.0, abs(depthAt(uv + vec2(-o.x,  0.0)) - dc) - uDepthEps);
    m[1][1] = 0.0;
    m[1][2] = max(0.0, abs(depthAt(uv + vec2( o.x ,  0.0)) - dc) - uDepthEps);
    m[2][0] = max(0.0, abs(depthAt(uv + vec2(-o.x, -o.y)) - dc) - uDepthEps);
    m[2][1] = max(0.0, abs(depthAt(uv + vec2( 0.0 , -o.y)) - dc) - uDepthEps);
    m[2][2] = max(0.0, abs(depthAt(uv + vec2( o.x , -o.y)) - dc) - uDepthEps);
    return scharrMag(m);
}

// -------------------- Main --------------------
void main(){
    float eL = edgeFromLuma(UV);
    float eN = edgeFromNormals(UV);
    float eD = edgeFromDepth(UV);

    float e = max(max(eL * uLumaWeight, eN * uNormalWeight), eD * uDepthWeight);

    float edgeMask = smoothstep(uThresholdLo, uThresholdHi, e);

    if (uDebug == 1) { FragColor = vec4(vec3(edgeMask), 1.0); return; }
    if (uDebug == 2) { FragColor = vec4(vec3(eL), 1.0); return; }
    if (uDebug == 3) { FragColor = vec4(vec3(eN), 1.0); return; }
    if (uDebug == 4) { FragColor = vec4(vec3(eD), 1.0); return; }

    vec3 scene = texture(uColor, UV).rgb;
    vec3 outCol = mix(scene, uOutlineColor, edgeMask * uStrength);
    FragColor = vec4(outCol, 1.0);
}
