in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform float u_time;
uniform vec2 Speed;
uniform sampler2D MainTex;
uniform sampler2D Mask;
uniform vec4 colDiffuse;
uniform vec3 u_hdr;

void main()
{
    vec4 color = fragColor * colDiffuse;
    float main_r = texture(MainTex, fragTexCoord + u_time * Speed).r;
    float mask_r = texture(Mask, fragTexCoord).r;
    finalColor = vec4(color.rgb * u_hdr, color.a * main_r * mask_r);
}
