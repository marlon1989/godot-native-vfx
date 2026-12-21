precision highp float;
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_phase;
uniform vec4 colDiffuse;
uniform vec3 u_hdr;

uniform float GridScroll; // @range -4 4
uniform float GridIntensity; // @range 0 1
uniform float CellIntensity; // @range 0 2
uniform float HitX; // @range -1 1
uniform float HitY; // @range -1 1
uniform float WaveWidth; // @range 0 0.06
uniform float WaveSpeed; // @range 0 6
uniform float WaveIntensity; // @range 0 2

float shieldEdge(vec2 p)
{
    vec2 q = vec2(abs(p.x), p.y);
    float d = max((0.38*q.x - q.y - 0.88) / 1.069766, q.x - 0.72);
    d = max(d, (3.8*q.x + q.y - 2.72) / 3.929377);
    d = max(d, (1.55*q.x + q.y - 1.33) / 1.844587);
    return max(d, (0.68*q.x + q.y - 0.91) / 1.209297);
}

float shieldLine(float d, float width, float pixel)
{
    float w = sqrt(width*width + pixel*pixel*0.18);
    float x = d / w;
    return (width / w) * exp(-x*x);
}

vec2 hexOffset(vec2 p)
{
    vec2 tile = vec2(1.0, 1.7320508);
    vec2 a = mod(p + tile * 0.5, tile) - tile * 0.5;
    vec2 b = mod(p, tile) - tile * 0.5;
    return dot(a,a) < dot(b,b) ? a : b;
}

float hexDistance(vec2 delta)
{
    vec2 q = abs(delta);
    return max(q.x, dot(q, vec2(0.5, 0.8660254))) - 0.5;
}

float cellPulse(vec2 center, float phase)
{
    float delay = dot(center, vec2(0.37, 0.23)) + 0.14 * center.x * center.y;
    float blink = 0.5 + 0.5 * cos(6.2831853 * (phase * 2.0 + delay));
    vec2 hit = vec2(HitX, HitY) / 0.16 - center;
    float selectCell = 1.0 - smoothstep(-0.12, 0.0, hexDistance(hit));
    return max(selectCell, pow(clamp(blink, 0.0, 1.0), 12.0));
}

vec3 shieldGrid(vec2 p, float edge, float phase, float pixel)
{
    vec2 scroll = vec2(0.0, 1.7320508 * floor(clamp(GridScroll, -4.0, 4.0) + 0.5) * phase);
    vec2 grid = p / 0.16;
    vec2 delta = hexOffset(grid + scroll);
    float d = hexDistance(delta) * 0.16;
    float line = shieldLine(d, 0.0042, pixel);
    float radius = length(p + vec2(0.0, 0.07));
    float mask = smoothstep(0.067, 0.094, -edge) * smoothstep(0.17, 0.32, radius);
    float sweep = 0.5 + 0.5 * cos(6.2831853 * (radius - phase));
    float cells = clamp(CellIntensity, 0.0, 2.0) * cellPulse(grid - delta, phase);
    float fill = smoothstep(0.004, 0.026, -d);
    float net = clamp(GridIntensity, 0.0, 1.0) * (0.24 + 0.76 * sweep * sweep);
    return mask * (vec3(0.42, 0.94, 0.55) * line * net
         + vec3(0.26, 0.80, 0.45) * cells * (0.39 * shieldLine(d + 0.009, 0.004, pixel) + 0.25 * fill));
}

float shieldWaves(float edge, float phase, float pixel)
{
    float t = fract(phase * floor(clamp(WaveSpeed, 0.0, 6.0) + 0.5));
    float width = clamp(WaveWidth, 0.0, 0.06);
    float d = edge - 0.014 - 0.214 * t;
    float fade = smoothstep(0.0, 0.2, t) * (1.0 - smoothstep(0.26, 1.0, t));
    float line = shieldLine(d, width, pixel);
    float halo = shieldLine(d, min(0.068, width * 2.9), pixel);
    return clamp(WaveIntensity, 0.0, 2.0) * fade * (0.85 * line + 0.15 * halo);
}

vec4 shieldLight(vec2 uv, float phase)
{
    vec2 p = (uv - vec2(0.5)) * 2.64;
    float pixel = max(length(fwidth(p)) * 0.707107, 0.00001);
    float edge = shieldEdge(p);
    float rim = 0.78 * shieldLine(edge, 0.012, pixel) + 0.22 * shieldLine(edge, 0.042, pixel);
    rim += 0.42 * shieldLine(edge + 0.067, 0.007, pixel);
    float face = smoothstep(0.066, 0.09, -edge) * (0.017 + 0.052 * shieldLine(edge, 0.25, pixel));
    float wave = shieldWaves(edge, phase, pixel);
    vec3 light = vec3(rim + face) + vec3(0.31, 0.86, 0.82) * wave + shieldGrid(p, edge, phase, pixel);
    float coverage = min(1.0, max(max(light.r, light.g), light.b));
    return vec4(light / max(coverage, 0.00001), coverage);
}

void main()
{
    vec4 tint = fragColor * colDiffuse;
    finalColor = vec4(tint.rgb * u_hdr, tint.a) * shieldLight(fragTexCoord, u_phase);
}
