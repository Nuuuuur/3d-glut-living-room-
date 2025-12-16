#version 120

uniform sampler2D uTex;

uniform vec3 uViewPos;
uniform vec3 uAmbient;

uniform int   uMatMode;     // 0=Lambert, 1=Specular, 2=Glossy
uniform float uShininess;

// Directional
uniform int   uDirEnabled;
uniform vec3  uDirDir;
uniform vec3  uDirColor;
uniform float uDirIntensity;

// Point (lamp)
uniform int   uPointEnabled;
uniform vec3  uPointPos;
uniform vec3  uPointColor;
uniform float uPointIntensity;

// Spot
uniform int   uSpotEnabled;
uniform vec3  uSpotPos;
uniform vec3  uSpotDir;
uniform vec3  uSpotColor;
uniform float uSpotIntensity;
uniform float uSpotCutoff;
uniform float uSpotOuterCutoff;

varying vec3 vPosWorld;
varying vec3 vNormalWorld;
varying vec2 vUV;

vec3 lambert(vec3 L, vec3 N, vec3 lightColor, float intensity){
    float diff = max(dot(N, L), 0.0);
    return lightColor * diff * intensity;
}

vec3 specularPhong(vec3 L, vec3 N, vec3 V, vec3 lightColor, float intensity, float shin){
    vec3 R = reflect(-L, N);
    float s = pow(max(dot(V,R), 0.0), shin);
    return lightColor * s * intensity;
}

void main() {
    vec3 albedo = texture2D(uTex, vUV).rgb;

    vec3 N = normalize(vNormalWorld);
    vec3 V = normalize(uViewPos - vPosWorld);

    vec3 color = uAmbient * albedo;

    // --- Directional ---
    if(uDirEnabled == 1){
        vec3 L = normalize(-uDirDir);
        vec3 diff = lambert(L,N,uDirColor,uDirIntensity) * albedo;

        if(uMatMode == 0) color += diff;
        else {
            vec3 spec = specularPhong(L,N,V,uDirColor,uDirIntensity,uShininess);
            if(uMatMode == 1) color += diff + spec;
            else color += diff + 0.8*spec; // glossy stronger
        }
    }

    // --- Point (lamp) ---
    if(uPointEnabled == 1){
        vec3 Ldir = (uPointPos - vPosWorld);
        float dist = length(Ldir);
        vec3 L = normalize(Ldir);

        // attenuation
        float att = 1.0 / (1.0 + 0.09*dist + 0.032*dist*dist);

        vec3 diff = lambert(L,N,uPointColor,uPointIntensity) * att * albedo;
        vec3 spec = specularPhong(L,N,V,uPointColor,uPointIntensity,uShininess) * att;

        if(uMatMode == 0) color += diff;
        else if(uMatMode == 1) color += diff + spec;
        else color += diff + 0.9*spec;
    }

    // --- Spot ---
    if(uSpotEnabled == 1){
        vec3 Ldir = (uSpotPos - vPosWorld);
        float dist = length(Ldir);
        vec3 L = normalize(Ldir);

        vec3 Sd = normalize(-uSpotDir);
        float theta = dot(L, Sd);

        float epsilon = (uSpotCutoff - uSpotOuterCutoff);
        float spot = clamp((theta - uSpotOuterCutoff) / epsilon, 0.0, 1.0);

        float att = 1.0 / (1.0 + 0.05*dist + 0.02*dist*dist);

        vec3 diff = lambert(L,N,uSpotColor,uSpotIntensity) * att * spot * albedo;
        vec3 spec = specularPhong(L,N,V,uSpotColor,uSpotIntensity,uShininess) * att * spot;

        if(uMatMode == 0) color += diff;
        else if(uMatMode == 1) color += diff + spec;
        else color += diff + 0.9*spec;
    }

    gl_FragColor = vec4(color, 1.0);
}
