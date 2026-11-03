// Aura: brilho em anel ao redor do centro, pulsando uma vez por segundo. Sem #version: o runtime acrescenta.
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_time;      // automático: frame / 60
uniform float u_intensity; // @range 0 3
uniform float u_radius;    // @range 0.05 1
uniform vec3  u_color;     // @color

void main()
{
    vec2 p = (fragTexCoord - 0.5) * vec2(16.0 / 9.0, 1.0); // palco 16:9, círculo redondo
    float r = length(p) / u_radius;                        // 0 no centro, 1 na borda do raio
    float halo = smoothstep(0.0, 0.6, r) * (1.0 - smoothstep(0.6, 1.0, r));
    float pulse = 0.75 + 0.25 * sin(u_time * 6.2831853);   // período de 1 s: fecha em loop de 120 quadros
    finalColor = vec4(u_color, clamp(halo * pulse * u_intensity, 0.0, 1.0));
}
