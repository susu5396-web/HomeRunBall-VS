#version 330 core
in vec3 eyeNormal;
in vec3 eyePosition;
in vec2 textureUV;
in vec4 color;
uniform vec4 tint;
uniform bool lightingEnabled;
uniform vec3 lightDirection;
uniform bool textured;
uniform sampler2D imageTexture;
out vec4 fragColor;
void main() {
    vec4 surface = color * tint;
    if (textured) surface *= texture(imageTexture, textureUV);
    if (lightingEnabled) {
        // 원본 GL_LIGHT0의 방향광, 주변광, 선형 안개 값을 유지한다.
        float diffuse = max(dot(normalize(eyeNormal), normalize(lightDirection)), 0.0);
        surface.rgb *= vec3(0.68, 0.72, 0.77) + vec3(0.44, 0.42, 0.40) * diffuse;
        float fog = clamp((110.0 - length(eyePosition)) / (110.0 - 22.0), 0.0, 1.0);
        surface.rgb = mix(vec3(0.80, 0.89, 0.96), surface.rgb, fog);
    }
    fragColor = surface;
}
