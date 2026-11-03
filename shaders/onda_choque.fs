// Onda de choque: um anel que cresce até u_radius em 0,8 s e some. Sem #version: o runtime acrescenta.
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_time;                // automático: frame / 60
uniform float u_intensity; // @range 0 5
uniform float u_radius;    // @range 0 1
uniform vec3  u_tint;      // @color

void main()
{
    vec2 p = (fragTexCoord - 0.5) * vec2(16.0 / 9.0, 1.0); // palco 16:9, círculo redondo
    float t = min(u_time / 0.8, 1.0);
    float ring = smoothstep(0.04, 0.0, abs(length(p) - u_radius * t)) * (1.0 - t);
    finalColor = vec4(u_tint, clamp(ring * u_intensity, 0.0, 1.0));
}
