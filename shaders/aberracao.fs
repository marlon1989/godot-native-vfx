in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform sampler2D texture0;
uniform float u_time;
uniform float u_intensity; // @range 0 0.15

void main()
{
    float fade = max(1.0 - u_time / 0.4, 0.0);
    vec2 off = (fragTexCoord - 0.5) * u_intensity * fade;
    vec4 r = texture(texture0, fragTexCoord + off);
    vec4 c = texture(texture0, fragTexCoord);
    vec4 b = texture(texture0, fragTexCoord - off);
    finalColor = vec4(r.r, c.g, b.b, max(c.a, max(r.a, b.a)));
}
