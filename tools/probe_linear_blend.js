/* C-H1-03: WebGL2 real; o encode vem literalmente de src/vfx_screen.c. */
const BLEND_VS = `#version 300 es
out vec2 fragTexCoord;
out vec4 fragColor;
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
    fragTexCoord = p;
    fragColor = vec4(1.0);
}`;

function blendShader(gl, type, src) {
    const sh = gl.createShader(type);
    gl.shaderSource(sh, src);
    gl.compileShader(sh);
    if (!gl.getShaderParameter(sh, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(sh));
    return sh;
}

function blendProgram(gl, fs) {
    const p = gl.createProgram(), vs = blendShader(gl, gl.VERTEX_SHADER, BLEND_VS);
    const frag = blendShader(gl, gl.FRAGMENT_SHADER, '#version 300 es\n' + fs);
    gl.attachShader(p, vs);
    gl.attachShader(p, frag);
    gl.linkProgram(p);
    gl.deleteShader(vs);
    gl.deleteShader(frag);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(p));
    return p;
}

function blendTarget(gl, format, type) {
    const tex = gl.createTexture(), fbo = gl.createFramebuffer();
    gl.bindTexture(gl.TEXTURE_2D, tex);
    gl.texImage2D(gl.TEXTURE_2D, 0, format, 1, 1, 0, gl.RGBA, type, null);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
    gl.bindFramebuffer(gl.FRAMEBUFFER, fbo);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, tex, 0);
    if (gl.checkFramebufferStatus(gl.FRAMEBUFFER) !== gl.FRAMEBUFFER_COMPLETE) throw Error('FBO incompleto');
    return {tex, fbo};
}

function blendDraw(ctx, program, color) {
    const {gl} = ctx;
    gl.useProgram(program);
    if (color) gl.uniform4fv(gl.getUniformLocation(program, 'c'), color);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    const error = gl.getError();
    if (error) throw Error('GL error: ' + error);
}

function blendPrepare(encode) {
    const gl = document.createElement('canvas').getContext('webgl2');
    if (!gl) throw Error('WebGL2 indisponivel');
    if (!gl.getExtension('EXT_color_buffer_float')) throw Error('EXT_color_buffer_float ausente');
    const solid = blendProgram(gl, 'precision highp float;\nuniform vec4 c;\nout vec4 finalColor;\nvoid main(){finalColor=c;}');
    const inf = blendProgram(gl, `precision highp float;
out vec4 finalColor;
void main(){finalColor=vec4(0.3,uintBitsToFloat(0x7f800000u),0.3,1.0);}`);
    const post = blendProgram(gl, encode);
    const scene = blendTarget(gl, gl.RGBA16F, gl.HALF_FLOAT), out = blendTarget(gl, gl.RGBA8, gl.UNSIGNED_BYTE);
    gl.viewport(0, 0, 1, 1);
    gl.blendEquation(gl.FUNC_ADD);
    gl.useProgram(post);
    gl.uniform4f(gl.getUniformLocation(post, 'colDiffuse'), 1, 1, 1, 1);
    return {gl, solid, inf, post, scene, out};
}

function blendSeed(ctx, mode) {
    const {gl, scene, inf, solid} = ctx;
    gl.bindFramebuffer(gl.FRAMEBUFFER, scene.fbo);
    gl.disable(gl.BLEND);
    if (mode === 'direct-inf') {
        blendDraw(ctx, inf);
        return;
    }
    blendDraw(ctx, solid, [0.3, 0, 0.3, 1]);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.SRC_ALPHA, gl.ONE);
    blendDraw(ctx, solid, [0, 40000, 0, 1]);
    blendDraw(ctx, solid, [0, 40000, 0, 1]);
}

function blendEncoded(ctx) {
    const {gl, scene, out, post} = ctx, encoded = new Uint8Array(4);
    gl.bindFramebuffer(gl.FRAMEBUFFER, out.fbo);
    gl.disable(gl.BLEND);
    gl.bindTexture(gl.TEXTURE_2D, scene.tex);
    blendDraw(ctx, post);
    gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, encoded);
    if (gl.getError()) throw Error('readPixels RGBA8 falhou');
    return Array.from(encoded);
}

function blendSample(ctx, mode, alpha) {
    const {gl, solid} = ctx, before = new Float32Array(4), raw = new Float32Array(4);
    blendSeed(ctx, mode);
    gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.FLOAT, before);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
    blendDraw(ctx, solid, [0.1, 0.2, 0.4, alpha]);
    gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.FLOAT, raw);
    if (gl.getError()) throw Error('readPixels RGBA16F falhou');
    return {mode, alpha, before: Array.from(before, String), raw: Array.from(raw, String), encode: blendEncoded(ctx)};
}

function blendCleanup(ctx) {
    const {gl, solid, inf, post, scene, out} = ctx;
    for (const p of [solid, inf, post]) gl.deleteProgram(p);
    for (const t of [scene, out]) { gl.deleteFramebuffer(t.fbo); gl.deleteTexture(t.tex); }
}

function probeLinearBlend({encode}) {
    const ctx = blendPrepare(encode), {gl} = ctx, rows = [];
    const debug = gl.getExtension('WEBGL_debug_renderer_info');
    try {
        for (const mode of ['direct-inf', 'add-overflow']) {
            for (const a of [1, 0.5, 0]) rows.push(blendSample(ctx, mode, a));
        }
        return {version: gl.getParameter(gl.VERSION), renderer: debug ? gl.getParameter(debug.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER),
            format: 'RGBA16F', blend: 'SRC_ALPHA, ONE_MINUS_SRC_ALPHA / FUNC_ADD', rows};
    } finally {
        blendCleanup(ctx);
    }
}
