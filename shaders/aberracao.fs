// Aberração cromática de pós-processamento: o efeito é radial (cresce com a distância do centro) e aparece nas
// bordas; R e B se afastam e a força cai a zero em 0,4 s. A cena entra em texture0 (a camada screen manda).
// Sem #version: o runtime acrescenta.
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform sampler2D texture0;
uniform float u_time;      // automático: frame / 60
uniform float u_intensity; // @range 0 0.15

void main()
{
    float fade = max(1.0 - u_time / 0.4, 0.0);
    vec2 off = (fragTexCoord - 0.5) * u_intensity * fade;
    float r = texture(texture0, fragTexCoord + off).r;
    vec4 c = texture(texture0, fragTexCoord);
    float b = texture(texture0, fragTexCoord - off).b;
    finalColor = vec4(r, c.g, b, c.a);
}
