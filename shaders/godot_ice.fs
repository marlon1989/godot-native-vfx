in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_phase;
uniform vec4 colDiffuse;
uniform vec3 u_hdr;
uniform sampler2D IceTex;
uniform float BreakStart; // @range 0 1
uniform float EdgeGlow; // @range 0 2

vec4 iceFacet(vec2 uv, float phase)
{
    vec4 facet = texture(IceTex, uv);
    float onset = clamp(BreakStart, 0.0, 1.0);
    float t = max(phase - onset, 0.0) / max(1.0 - onset, 0.0001);
    float d = facet.a - mix(-0.12, 1.12, t);
    float coverage = smoothstep(-0.025, 0.025, d);
    float edge = 1.0 - smoothstep(0.01, 0.105, abs(d));
    float glint = 1.0 - smoothstep(0.0, 0.105, abs(uv.y + 2.7*phase - 1.16));
    vec3 light = vec3(0.48, 0.91, 1.0) * clamp(EdgeGlow, 0.0, 2.0);
    return vec4(facet.rgb + light * (edge + 0.24*glint), coverage);
}

void main()
{
    vec4 facet = iceFacet(fragTexCoord, u_phase);
    vec4 tint = fragColor * colDiffuse;
    finalColor = vec4(tint.rgb * u_hdr * facet.rgb, tint.a * facet.a);
}
