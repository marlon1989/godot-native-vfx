in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_phase;
uniform vec4 colDiffuse;
uniform vec3 u_hdr;
uniform sampler2D PhaseMask;
uniform float Turns; // @range -2 2
uniform float Reveal; // @range 0 1

float phaseMaskAlpha(vec2 uv, float phase)
{
    float angle = 6.2831853 * clamp(Turns, -2.0, 2.0) * phase;
    float c = cos(angle), s = sin(angle);
    vec2 p = uv - vec2(0.5);
    vec2 q = vec2(c*p.x + s*p.y, c*p.y - s*p.x) + vec2(0.5);
    float alpha = texture(PhaseMask, clamp(q, vec2(0.0), vec2(1.0))).a;
    float t = min(phase / max(Reveal, 0.0001), 1.0);
    float head = mix(-0.06, 1.06, t);
    float visiblePart = 1.0 - smoothstep(head - 0.06, head + 0.06, q.x);
    return alpha * (Reveal > 0.0 ? visiblePart : 1.0);
}

void main()
{
    vec4 tint = fragColor * colDiffuse;
    finalColor = vec4(tint.rgb * u_hdr, tint.a * phaseMaskAlpha(fragTexCoord, u_phase));
}
