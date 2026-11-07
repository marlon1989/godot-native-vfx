// Dissolve (VisualShader S_Fire do demo do Godot): a textura principal se mistura com o produto da textura de ruído em
// DissolveAmount; cor = COLOR · mistura, alfa = o da mistura. Sem #version: o runtime acrescenta.
// COLOR é fragColor (quad) ou colDiffuse (mesh); fragColor é branco nas malhas.
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_time;
uniform sampler2D MainTex;
uniform vec2 DissolveTiling;
uniform vec2 DissolveSpeed;
uniform sampler2D DissolveTex;
uniform float DissolveAmount;
uniform vec4 colDiffuse;
uniform vec3 u_hdr; // cor-base do runtime: 8 em srgb; lin(cor) em linear (o vértice leva só a rampa)
// Shader 3D de usuário sem * u_hdr: em srgb sai 8× mais escuro; em linear perde a cor-base (PLANO_VFX.md, "Cor HDR (6F)").

void main()
{
    vec4 main_tex = texture(MainTex, fragTexCoord);
    vec2 dis_uv = fragTexCoord * DissolveTiling + u_time * DissolveSpeed;
    vec4 dis = texture(DissolveTex, dis_uv);
    vec4 mixed = mix(main_tex, vec4(main_tex.xy * dis.xy, 0.0, 0.0), DissolveAmount);
    vec4 c = fragColor * colDiffuse * mixed;
    finalColor = vec4(c.rgb * u_hdr, c.a);
}
