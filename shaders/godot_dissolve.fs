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
uniform vec3 u_hdr;

void main()
{
    vec4 main_tex = texture(MainTex, fragTexCoord);
    vec2 dis_uv = fragTexCoord * DissolveTiling + u_time * DissolveSpeed;
    vec4 dis = texture(DissolveTex, dis_uv);
    vec4 mixed = mix(main_tex, vec4(main_tex.xy * dis.xy, 0.0, 0.0), DissolveAmount);
    vec4 c = fragColor * colDiffuse * mixed;
    finalColor = vec4(c.rgb * u_hdr, c.a);
}
