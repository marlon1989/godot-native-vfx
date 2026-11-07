// Rolagem (VisualShader S_Shader01 do demo do Godot): a textura principal rola em Speed; cor = COLOR, alfa = COLOR.a · main.r · mask.r.
// Sem #version: o runtime acrescenta. COLOR é fragColor (quad) ou colDiffuse (mesh); fragColor é branco nas malhas.
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_time;
uniform vec2 Speed;
uniform sampler2D MainTex;
uniform sampler2D Mask;
uniform vec4 colDiffuse;
uniform vec3 u_hdr; // cor-base do runtime: 8 em srgb; lin(cor) em linear (o vértice leva só a rampa)
// Shader 3D de usuário sem * u_hdr: em srgb sai 8× mais escuro; em linear perde a cor-base (PLANO_VFX.md, "Cor HDR (6F)").

void main()
{
    vec4 color = fragColor * colDiffuse;
    float main_r = texture(MainTex, fragTexCoord + u_time * Speed).r;
    float mask_r = texture(Mask, fragTexCoord).r;
    finalColor = vec4(color.rgb * u_hdr, color.a * main_r * mask_r);
}
