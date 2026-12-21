"""Generate original particle masks from analytic shapes, without source artwork."""
from pathlib import Path

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / "sprites" / "presets"


def save(name, alpha):
    rgba = np.full((*alpha.shape, 4), 255, dtype=np.uint8)
    rgba[:, :, 3] = np.rint(255 * np.clip(alpha, 0, 1))
    Image.fromarray(rgba).save(OUT / f"{name}.png")


def grid(size):
    axis = (np.arange(size) + 0.5) * 2 / size - 1
    return np.meshgrid(axis, axis)


def stroke(distance, width):
    return np.exp(-(distance / width) ** 2)


def save_hdr(name, power, alpha_weight=0.5):
    """Split additive intensity between linear RGB and alpha to retain faint HDR gradients."""
    power = np.clip(power, 0, 1)
    alpha = power**alpha_weight
    light = power**(1 - alpha_weight)
    srgb = np.where(light < 0.0031308, 12.92*light, 1.055*light**(1/2.4) - 0.055)
    rgba = np.stack((srgb, srgb, srgb, alpha), axis=-1)
    Image.fromarray(np.rint(255*rgba).astype(np.uint8)).save(OUT / f"{name}.png")


def flare_hdr():
    x, y = grid(256)
    radius = np.hypot(x, y)
    rays = stroke(y, 0.037)*stroke(x, 0.48) + stroke(x, 0.037)*stroke(y, 0.48)
    fade = np.clip((0.98 - radius) / 0.26, 0, 1)
    power = (stroke(radius, 0.27) + 0.7*rays) * fade**2 * (3 - 2*fade)
    save_hdr("flare_hdr", power)


def spark_hdr():
    x, y = grid(128)
    r = np.hypot(x, y)
    power = 0.77*stroke(r, 0.135) + 0.18*stroke(r, 0.28) + 0.05*stroke(r, 0.48)
    fade = np.clip((0.96 - r) / 0.26, 0, 1)
    save_hdr("spark_hdr", power * fade**2 * (3 - 2*fade))


def shield_distance(x, y):
    """Signed distance to the original convex outline, mirrored about x = 0."""
    # Intersections of consecutive lines a*x + b*y = c on the right half.
    lines = np.array([[1, 0, 0], [0.38, -1, 0.88], [1, 0, 0.72],
                      [3.8, 1, 2.72], [1.55, 1, 1.33], [0.68, 1, 0.91], [1, 0, 0]])
    points = []
    for i in range(len(lines) - 1):
        pair = lines[i:i+2]
        points.append(np.linalg.solve(pair[:, :2], pair[:, 2]))
    inside = np.ones_like(x, dtype=bool)
    distance = np.full_like(x, np.inf)
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        dx, dy = bx - ax, by - ay
        u, v = x - ax, y - ay
        inside &= dx*v >= dy*u
        h = np.clip((u*dx + v*dy) / (dx*dx + dy*dy), 0, 1)
        distance = np.minimum(distance, np.hypot(u - h*dx, v - h*dy))
    return np.where(inside, -distance, distance)


def downsample(power):
    return power.reshape(512, 2, 512, 2).mean(axis=(1, 3))


def firework_comet():
    # The tip stays at the emitter position as the tail stretches down the quad.
    x, y = grid(256)
    head = stroke(x, 0.19)*stroke(y, 0.047)
    halo = stroke(x, 0.44)*stroke(y, 0.14)
    tail = np.clip(1 - y, 0, 1)**2 * stroke(np.minimum(y, 0), 0.022)
    core = stroke(x, 0.052 + 0.08*tail) + 0.12*stroke(x, 0.35)
    edge = np.clip((0.99 - abs(x))*6, 0, 1)
    save_hdr("firework_comet", (head + 0.22*halo + 0.68*tail*core)*edge)


def firework_streak():
    # Match the long quads so mip selection across the width preserves the bright tip.
    x, y = np.meshgrid((np.arange(32) + 0.5)/16 - 1, (np.arange(128) + 0.5)/64 - 1)
    r = np.hypot(x, (y + 0.09)*np.where(y < -0.09, 1.8, 0.66))
    power = 0.85*stroke(r, 0.135) + 0.15*stroke(r, 0.29)
    save_hdr("firework_streak", power*np.clip((0.98 - abs(y))*6, 0, 1), alpha_weight=0.75)


def firework_burst(name, count, bend, seed):
    # Bend each radial trail down in texture space. The emitter adds gravity in 3D.
    x, y = grid(1024)
    edge = np.clip((0.98 - np.maximum(abs(x), abs(y)))*16, 0, 1)
    y -= bend*x*x
    r, a = np.hypot(x, y), np.arctan2(y, x)
    step = 2*np.pi / count
    sector = np.rint(a / step).astype(int)
    edge *= np.clip((0.5 - abs(a / step - sector))*6, 0, 1)
    offset, reach, width, phase = np.random.default_rng(seed).uniform(size=(4, count))[:, sector % count]
    angle = a - sector*step + (offset - 0.5)*step*0.68
    length = 0.42 + 0.46*reach
    t = r / length
    d = angle*r
    w = 0.002 + 0.002*width
    # Uneven beads of light along the filament and a hot leading spark.
    beads = (0.5 + 0.5*np.cos(105*t + 16*phase))**6
    body = np.clip(t, 0, 1)**2.6 * stroke(np.maximum(t - 1, 0), 0.01)
    trail = body*(0.12 + 0.8*beads)*stroke(d, w)
    tip = stroke(t - 1, 0.017)*stroke(d, 1.8*w)
    halo = stroke(t - 1, 0.043)*stroke(d, 4*w)
    power = (trail + tip + 0.065*halo)*(0.36 + 0.64*width)
    save_hdr(name, downsample(power*edge), alpha_weight=0.75)


def impact_rays(r, a):
    # Alternate long blades and short splinters. Leave space between the rays.
    lengths = np.array([0.61, 0.39, 0.83, 0.51, 0.68, 0.44, 0.99, 0.35,
                        0.72, 0.52, 0.64, 0.34, 0.87, 0.48, 0.99, 0.41])
    step = 2*np.pi / len(lengths)
    sector = np.rint(a / step).astype(int)
    index = sector % len(lengths)
    angle = a - sector*step + 0.078*np.sin(5*index + 1.3)
    t = r / lengths[index]
    taper = np.clip(1 - t, 0, 1)
    d = r*np.sin(angle)
    width = 0.001 + 0.032*taper**2
    blade = stroke(d, width) + 0.17*stroke(d, 3*width)
    sliver = stroke(d - 0.075*r, 0.0035)*stroke(t - 0.53, 0.14)
    edge = np.clip((step/2 - abs(a - sector*step))*22, 0, 1)
    save_hdr("impact_rays", downsample((blade*taper**1.38 + 0.51*sliver)*edge))


def impact_streaks(r, a):
    # Each sector carries a detached spark with a longer inward tail.
    count = 57
    step = 2*np.pi / count
    sector = np.rint(a / step).astype(int)
    angle, radius, length, width = np.random.default_rng(4201).uniform(size=(4, count))[:, sector % count]
    d = a - sector*step + (angle - 0.5)*step*0.64
    along = r - (0.45 + 0.45*radius)
    tail = stroke(along, np.where(along > 0, 0.012, 0.018 + 0.11*length**3))
    cross = stroke(r*d, 0.002 + 0.004*width**2)
    save_hdr("impact_streaks", downsample(tail*cross*(0.23 + 0.77*length)))


def impact_wave(r, a):
    # A narrow front, a softer wake and intermittent arcs on either side.
    d = r - 0.79
    band = 0.5 + 0.5*np.sin(5*a + 1.3*np.sin(3*a) + 0.4*np.sin(11*a))
    front = stroke(d, 0.008 + 0.009*band)*(0.21 + 0.79*band)
    wake = stroke(d, np.where(d > 0, 0.021, 0.094))*(0.034 + 0.16*band**2)
    arcs = stroke(d + 0.074 - 0.03*band, 0.008)*(1 - band)**3
    arcs += stroke(d - 0.041, 0.005)*band**4
    save_hdr("impact_wave", downsample(front + wake + 0.56*arcs))


def impact():
    x, y = grid(1024)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    impact_rays(r, a)
    impact_streaks(r, a)
    impact_wave(r, a)

    # The same torn edge bounds both the hot mark and its dark backing.
    warp = 0.065*np.sin(15*x + 9*y) + 0.052*np.cos(18*y - 6*x)
    for k in (24, 49, 103):
        warp += 1.55/k*np.sin(k*x - 13*warp)*np.cos(k*y + 23*warp)
    tip = (0.5 + 0.5*np.cos(11*a + 1.4*np.sin(5*a) + 1.8*warp))**6
    d = r - 0.36 - warp - 0.2*tip - 0.05*np.cos(7*a)
    ash = np.clip((0.21 - d)*3, 0, 1)
    save("impact_ash", downsample(ash**2*(3 - 2*ash)))
    core = stroke(r, 0.18) + 0.54*tip*stroke(r, 0.46)
    rim = 0.55*stroke(d, 0.016) + 0.17*stroke(d, 0.065)
    save_hdr("impact_mark", downsample(core*np.clip(-d*7, 0, 1) + rim*stroke(r, 0.51)))


def shield_grid(x, y, edge):
    u, v = x / 0.16, y / 0.16
    lattice = np.full_like(x, 2)
    for shift in (0, 0.5):
        a = abs((u + shift + 0.5) % 1 - 0.5)
        b = abs((v + (shift + 0.5)*np.sqrt(3)) % np.sqrt(3) - np.sqrt(3)/2)
        lattice = np.minimum(lattice, np.maximum(a, 0.5*a + np.sqrt(3)/2*b))
    cells = stroke(lattice - 0.5, 0.029)
    inset = np.clip((-edge - 0.066) / 0.024, 0, 1)
    radius = np.hypot(x, y + 0.07)
    field = cells * inset**2 * (3 - 2*inset) * np.clip((radius - 0.19)/0.20, 0, 1)
    # Three overlapping bands carry a pulse from the crest to the perimeter.
    for i in range(3):
        weight = np.clip(1 - abs(radius / 0.36 - i - 0.35), 0, 1)
        save_hdr(f"shield_grid_{i}", downsample(field * weight))


def shield_crest(x, y):
    v = abs(y + 0.07)
    diamond = x + 0.60*v
    outline = 0.78*stroke(diamond - 0.18, 0.012) + 0.18*stroke(diamond - 0.18, 0.035)
    core = 0.95*np.clip((0.086 - x - 0.42*v) / 0.025, 0, 1)
    light = 0.35*stroke(x, 0.012)*stroke(v, 0.25)
    wings = stroke(diamond - 0.23, 0.007)*stroke(v, 0.095)
    save_hdr("shield_crest", downsample(outline + core + light + 0.56*wings))


def shield():
    # Match the padded quad size in escudo_energia_3d.json. Integrate 2x2 in linear light.
    x, y = grid(1024)
    x, y = abs(x)*1.10, y*1.10
    edge = shield_distance(x, y)
    rim = 0.78*stroke(edge, 0.012) + 0.22*stroke(edge, 0.042)
    rim += 0.42*stroke(edge + 0.067, 0.007)
    face = 0.017 + 0.052*stroke(edge, 0.25)
    body = rim + np.clip((-edge - 0.066) / 0.024, 0, 1)*face
    pulse = 0.9*stroke(edge, 0.014) + 0.1*stroke(edge, 0.052)
    backing = np.clip((0.039 - edge)/0.018, 0, 1) * (0.83 + 0.15*stroke(edge, 0.12))
    save("shield_back", downsample(backing))
    save_hdr("shield", downsample(body))
    save_hdr("rim", downsample(pulse))
    shield_grid(x, y, edge)
    shield_crest(x, y)


def heal_ground():
    x, y = grid(1024)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    # A translucent bed and eight overlapping petals in the pool of light.
    shade = np.clip((1 - r)*7, 0, 1)*(0.78 + 0.17*stroke(r - 0.76, 0.14))
    save("heal_pool", downsample(shade))
    sector = (a + np.pi/8) % (np.pi/4) - np.pi/8
    u, v = r*np.cos(sector), abs(r*np.sin(sector))
    petal = np.hypot(u - 0.32, v + 0.135) - 0.216
    base = 0.48*stroke(r, 0.12) + 0.06*stroke(r - 0.35, 0.26)
    base += 0.52*stroke(petal, 0.009) + 0.07*np.clip(-petal*36, 0, 1)
    base += 0.6*stroke(r - 0.104, 0.008)
    base += 0.68*stroke(r - 0.765, 0.009) + 0.14*stroke(r - 0.765, 0.047)
    save_hdr("heal_bloom", downsample(base))

    # Four tapered crescents. One quarter turn gives the same silhouette.
    t = (a / (np.pi/2)) % 1
    sweep = np.clip(np.sin(np.pi*t)*1.3, 0, 1)
    d = r - (0.72 + 0.17*t)
    arc = stroke(d, 0.005 + 0.024*t)*sweep
    arc += 0.55*stroke(d - 0.047, 0.006)*sweep**3
    arc += 0.34*stroke(d + 0.048, 0.009)*sweep**3
    sector = (a + np.pi/4) % (np.pi/2) - np.pi/4
    diamond = abs(r*np.sin(sector)) + 0.52*abs(r*np.cos(sector) - 0.83)
    gem = stroke(diamond - 0.053, 0.007) + np.clip((0.031 - diamond)*140, 0, 1)
    save("heal_arcs", downsample(arc + gem))


def heal_sprites():
    x, y = grid(512)
    # Beveled arms with a hollow diamond surrounding the luminous center.
    u, v = np.maximum(abs(x), abs(y)), np.minimum(abs(x), abs(y))
    edge = np.maximum.reduce([u - 0.71, v - 0.225, u + v - 0.84])
    core = np.clip(-edge*100, 0, 1)*(0.65 - 0.38*y + 0.36*stroke(edge + 0.035, 0.024))
    core *= 1 - 0.99*stroke(u + v - 0.2, 0.036)
    trim = stroke(edge - 0.068, 0.012)
    save("heal_cross_back", np.clip((0.107 - edge)*70, 0, 1))
    save_hdr("heal_cross", core + 0.74*trim + 0.09*stroke(edge, 0.11))

    # A curved blade with two faces and a bright midrib.
    x, y = grid(128)
    t = np.clip((0.89 - y)/1.78, 0, 1)
    vein = x - 0.21*np.sin(np.pi*t)
    width = 0.36*np.sin(np.pi*t)**0.85
    blade = np.clip((width - abs(vein))*55, 0, 1)
    face = 0.24 + 0.38*(vein > 0) + 0.43*stroke(vein, 0.036)
    save_hdr("heal_leaf", blade*(face + 0.33*stroke(width - abs(vein), 0.024)))

    # Soft rising columns, brightest at the foot and transparent at both ends.
    x, y = grid(256)
    h = np.clip((0.92 - y)/1.82, 0, 1)
    fade = np.clip(h*15, 0, 1)*(1 - h)**2
    light = 0.44*stroke(x, 0.36) + 0.56*stroke(x + 0.18, 0.041)
    light += 0.25*stroke(x - 0.26, 0.078)
    save_hdr("heal_ray", light*fade)


def fire_warp(x, y):
    # Fold progressively smaller eddies into the previous flow field.
    u, v = x, y
    for k in (5, 11, 23, 47, 97):
        dx = np.sin(k*v + 1.2)*np.cos(k*u*0.71)
        dy = np.cos(k*u - 0.4)*np.sin(k*v*0.81 + 1.6)
        u, v = u + dy/k, v - dx/k
    return u - x, v - y


def fire_wake():
    # Keep the nose at the emitter. Wrap the front around it and open the back.
    x, y = grid(1024)
    x *= 2.5
    dx, dy = fire_warp(0.67*x, y)
    tail = np.clip(-x/2.4, 0, 1)
    v = y + (0.12 + 0.91*tail)*dy
    d = np.hypot(np.maximum(x, 0), v) - 0.56 + 0.42*tail**1.38
    wave = 0.5 + 0.5*np.cos(7*x + 2*y + 8*dx)
    thickness = 0.009 + 0.019*wave
    front = stroke(d, thickness)*wave + 0.26*stroke(d, 0.11)
    threads = stroke(d - 0.12 + 0.25*dx, 0.009)*wave**2
    threads += stroke(d + 0.087 + 0.37*dx, 0.016)*(1 - wave)**2
    plume = stroke(v + 0.25*dy, 0.26)*stroke(x + 0.85, 0.83)
    fade = np.clip((0.98 - abs(y))*8, 0, 1)*(1 - tail)**1.42
    save_hdr("fire_wake", downsample((0.66*front + 0.78*threads + 0.18*plume)*fade))


def fire_core():
    x, y = grid(1024)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    twist = a + 3.8*r
    dx, dy = fire_warp(r*np.cos(twist), r*np.sin(twist))
    d = r - 0.47 + 0.38*dx + 0.042*np.sin(4*twist + 4*dy)
    fade = np.clip((0.96 - r)*6, 0, 1)
    core = np.clip(-d*11, 0, 1)*(0.18 + 0.82*stroke(r, 0.29))
    arcs = stroke(d, 0.021) + 0.29*stroke(d, 0.077)
    arcs += 0.5*stroke(d + 0.13, 0.012)*np.sin(3*twist)**4
    save("fire_core", downsample((core + 0.73*arcs)*fade))
    save("fire_back", downsample(np.clip((0.2 - d)*12, 0, 1)*fade))

    # Detached filaments rotate independently around the hot core.
    wave = 0.5 + 0.5*np.cos(5*twist + 0.9*np.sin(3*twist) + 5*dx)
    edge = r - 0.64 + 0.36*dy + 0.12*wave
    sheet = stroke(edge, 0.025 + 0.09*wave)*(0.12 + 0.46*wave)
    curls = stroke(edge - 0.065, 0.012) + 0.54*stroke(edge - 0.136, 0.008)
    save("fire_corona", downsample((sheet + curls*wave**2)*fade))


def fire_trail():
    # Stretch the eddies along the wake and split the tip into fading tongues.
    x, y = grid(512)
    dx, dy = fire_warp(x, 1.45*y)
    t = np.clip((x + 0.92 + 0.65*dx)/1.59, 0, 1)
    width = 0.58*np.sqrt(1 - t*t)*t
    d = y + 1.1*dy + 0.15*np.sin(6*t + 2*dx)
    edge = abs(d) - width
    body = 0.67*stroke(d, 0.028 + 0.6*width) + 0.68*stroke(edge, 0.024)
    flare = body*t**0.48*np.clip((1 - t)*2.3, 0, 1)
    save_hdr("flame", flare*np.clip((0.97 - np.maximum(abs(x), abs(y)))*6, 0, 1))
    smoke = np.clip((0.83 - np.hypot(x + dx, y + dy))*2, 0, 1)
    save("fire_smoke", smoke**1.5*np.clip((0.97 - np.hypot(x, y))*4, 0, 1))


def sword_taper(a, start, end):
    t = np.clip((a - start)/(end - start), 0, 1)
    return 4*t*(1 - t)


def sword():
    """Clockwise degrees from the top of the quad, stretched into an ellipse by draw.size."""
    x, y = grid(1024)
    r = np.hypot(x, y)
    a = np.degrees(np.arctan2(x, -y))
    t = sword_taper(a, -98, 53)
    d = r - 0.865
    w = t*(0.045 + 0.00021*a)
    edge = stroke(d + w*0.5, 0.0009 + w*0.37)
    edge += 0.25*stroke(d + w*0.5, 0.0018 + w*0.71)
    save("slash", downsample(edge*t**0.45))
    shade = np.clip(0.5 + np.minimum(0.01*t - d, d + 0.26*t)*210, 0, 1)
    save("slash_back", downsample(shade*t**0.33))
    rim = 0.74*stroke(d, 0.017*t + 0.001) + 0.095*stroke(d, 0.062*t + 0.001)
    fill = stroke(d, np.where(d > 0, 0.018, 0.107)*t + 0.001)
    light = (rim + 0.46*fill)*t**0.5
    band = sword_taper(a, -90, 51)
    light += 0.63*stroke(d + 0.106*band, 0.008*band + 0.001)*band
    light += 0.43*stroke(d + 0.236*t, 0.005*t + 0.002)*t
    save("slash_echo", downsample(light*np.clip((0.982 - r)*30, 0, 1)))
    sword_lines(d, a)
    sword_glint(x, y, r)
    sword_chip()


def sword_lines(d, a):
    """Short arcs drift radially as they taper toward each tip."""
    traces = np.zeros_like(d)
    for start, end, offset, tilt, width, power in [
        (-99, 28, 0.056, 0.025, 0.005, 0.85), (-71, -27, 0.091, 0.012, 0.003, 0.51),
        (-58, 52, -0.137, 0.118, 0.014, 0.94), (-97, -16, -0.123, -0.098, 0.007, 0.75),
        (-54, 41, -0.275, 0.183, 0.009, 0.69), (-37, 28, -0.31, 0.148, 0.004, 0.55),
        (-31, 49, 0.039, -0.032, 0.003, 0.9), (-84, -30, -0.188, -0.132, 0.004, 0.56),
        (-75, -26, -0.227, -0.114, 0.012, 0.63), (-44, 18, -0.165, -0.043, 0.004, 0.61),
        (-62, 42, -0.07, 0.069, 0.006, 0.48)]:
        f = sword_taper(a, start, end)
        delta = (2*a - end - start)/(end - start)
        traces += power*stroke(d - offset - tilt*delta, 0.0015 + width*f)*f**0.68
    save("slash_lines", downsample(traces))


def sword_glint(x, y, r):
    # Share the blade pivot so Turns moves the glint along the cutting edge.
    phi = np.radians(-33)
    u = x*np.cos(phi) + y*np.sin(phi)
    v = y*np.cos(phi) - x*np.sin(phi) + 0.86
    p, q = 1.55*u - 0.37*v, v + 0.57*u
    rays = stroke(q, 0.006 + 0.012*stroke(p, 0.043))*stroke(p, 0.168)
    rays += stroke(p, 0.007 + 0.016*stroke(q, 0.03))*stroke(q, 0.124)
    radius = np.hypot(1.6*u, v)
    spot = stroke(radius, 0.03) + 0.125*stroke(radius, 0.077)
    save("slash_glint", downsample((spot + rays)*np.clip((0.994 - r)*25, 0, 1)))


def sword_chip():
    x, y = np.meshgrid((np.arange(32) + 0.5)/16 - 1, (np.arange(128) + 0.5)/64 - 1)
    tip = abs(y + 0.22)*np.where(y < -0.22, 1.95, 1.0)
    chip = np.clip((1 - abs(x)*1.45 - tip)*9, 0, 1)
    halo = 0.12*stroke(x, 0.43)*stroke(y, 0.43)
    save_hdr("slash_chip", (chip + halo)*np.clip((0.96 - np.maximum(abs(x), abs(y)))*8, 0, 1))


def ice_mesh():
    """A ring of skewed, double-ended crystals and two shorter sprays off its plane."""
    obj = ["o Ice"]
    for tile in range(4):
        for u, v in [(0.5, 0.04), (0.08, 0.7), (0.92, 0.7), (0.5, 0.96)]:
            obj.append(f"vt {(tile + u)/4:.4f} {v:.2f}")
    # Azimuth clockwise from +Y, tilt toward the viewer, length and shoulder radius.
    axes = [(7, -8, 1, 0.124), (37, 19, 0.68, 0.076), (63, -17, 1.13, 0.115),
            (91, 7, 0.7, 0.074), (115, 16, 0.98, 0.15), (139, -11, 0.65, 0.08),
            (164, -15, 0.93, 0.117), (203, 10, 0.73, 0.106), (231, -20, 1.04, 0.153),
            (258, 6, 0.72, 0.08), (286, 12, 1.04, 0.126), (312, -2, 0.62, 0.097),
            (332, 16, 0.83, 0.115)]
    for i in range(14):
        axes.append((i*137 + 19, (-1)**i*(41 + (i*7 % 34)), 0.72 + 0.16*np.sin(i*5), 0.108))
    for i, axis in enumerate(sorted(axes, key=lambda a: a[1])):
        ice_spike(obj, i, axis)
    (OUT / "ice_burst.obj").write_text("\n".join(obj) + "\n", encoding="ascii", newline="\n")


def ice_spike(obj, index, axis):
    azimuth, tilt, length, width = axis
    a, b = np.radians([azimuth, tilt])
    direction = np.array([np.sin(a)*np.cos(b), np.cos(a)*np.cos(b), np.sin(b)])
    side = np.array([np.cos(a), -np.sin(a), 0])
    up = np.cross(direction, side)
    vertices = [np.zeros(3), length*direction]
    for j in range(4):
        t = index*2.4 + j*np.pi/2
        rim = side*np.cos(t) + up*np.sin(t)
        vertices.append(length*(0.6 + 0.135*np.cos(t))*direction + width*rim)
    for x, y, z in vertices:
        obj.append(f"v {x:.6f} {y:.6f} {z:.6f}")
    base = 6*index + 1
    for j in range(4):
        uv = 4*((j + index) % 4) + 1
        left, right = base + 2 + j, base + 2 + (j + 1) % 4
        obj.append(f"f {base}/{uv} {right}/{uv+2} {left}/{uv+1}")
        obj.append(f"f {base+1}/{uv+3} {left}/{uv+1} {right}/{uv+2}")


def ice_faces():
    """Four facets in linear RGB. The UV diamond follows the root, shoulders and tip of each spike."""
    x, y = grid(512)
    u, v = (x + 1)*2, (1 - y)/2
    tile = u.astype(int)
    x = (u % 1 - 0.5)/0.42
    width = np.minimum((v - 0.04)/0.66, (0.96 - v)/0.26)
    d = width - abs(x)
    shades = np.array([[15, 49, 158], [38, 165, 241], [30, 77, 210], [67, 226, 244]])
    caps = np.array([[82, 207, 248], [156, 240, 246], [96, 151, 248], [36, 113, 210]])
    rgb = np.where((v > 0.7)[..., None], caps[tile], shades[tile])
    refraction = v + 0.26*x
    light = 0.62 + 0.35*v + 0.23*x + 0.1*(refraction > 0.56)
    light += 0.15*stroke(refraction - 0.48, 0.015)
    rim = stroke(d, 0.035) + 0.19*stroke(d, 0.15)
    rim += 0.55*stroke(v - 0.7, 0.008) + 0.32*stroke(v - 0.94, 0.1)
    rgb = rgb*light[..., None] + rim[..., None]*[156, 185, 245]
    # The two oblique cuts give each chip its own release time in the alpha channel.
    a = np.floor(9*v + 1.8*x)
    b = np.floor(12*v - 1.5*x)
    release = 0.13 + 0.74*v + 0.125*np.sin(a*13 + b*7 + tile*4)
    linear = np.clip(rgb/255, 0, 1)**2.2
    data = np.dstack([linear, np.clip(release, 0, 1)])
    Image.fromarray(np.rint(255*data).astype(np.uint8)).save(OUT / "ice_burst.png")


def ice_wave():
    x, y = grid(1024)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    # A broken front with smaller parallel arcs of varying length.
    t = a*5/np.pi + 0.14*np.sin(3*a + 0.7) + 0.18*np.cos(5*a)
    offset, reach, width = np.random.default_rng(3257).uniform(size=(3, 10))[:, np.floor(t).astype(int) % 10]
    s = t % 1
    taper = np.sin(np.pi*s)**(0.67 + 1.5*offset)
    d = r - 0.81 - (offset - 0.5)*0.096 + s*0.042
    crest = stroke(d, 0.002 + 0.009*taper*width)
    wake = 0.23*stroke(d + 0.047 + s*0.047, 0.003) + 0.085*stroke(d, 0.033)
    sliver = stroke(d - 0.026 - 0.026*s, 0.004)*taper**4
    save_hdr("ice_wave", downsample(taper*((crest + wake)*reach + sliver*0.22)))


def ice_mist():
    x, y = grid(512)
    r = np.hypot(x, y)
    # Warp each octave using the preceding one to break up the grid.
    u, v = x, y
    w = np.zeros_like(x)
    for k in (5, 11, 23, 47, 97):
        u, v = u + 1.65/k*np.cos(k*v + 1.2), v - 1.3/k*np.sin(k*u + 0.7)
        w += 5/k*np.sin(k*u + 3*k*v/5)*np.cos(k*v - k*u/3)
    dust = np.clip(0.73 - r + 0.18*w, 0, 1)
    save_hdr("ice_mist", dust**1.36*np.clip((0.96 - r)*7, 0, 1)**2)


def ice_fragments():
    x, y = np.meshgrid((np.arange(64) + 0.5)/32 - 1, (np.arange(128) + 0.5)/64 - 1)
    edge = np.minimum((0.86 + y)*1.76, (0.91 - y)*0.58) - abs(x - 0.15*y)
    face = 0.1 + 0.48*(x < 0.15*y) + 0.32*(y < -0.46 - 0.43*x)
    power = face + 0.64*stroke(edge, 0.08) + 0.34*stroke(x - 0.15*y, 0.046)
    save_hdr("ice_shard", power*np.clip(0.5 + edge*25, 0, 1))
    x, y = grid(128)
    cross = stroke(x, 0.032)*stroke(y, 0.4) + stroke(x, 0.35)*stroke(y, 0.032)
    core = np.clip(1 - 6*abs(x) - 4*abs(y), 0, 1)
    halo = 0.23*stroke(np.hypot(x, y), 0.26)
    save_hdr("ice_glint", (cross + core + halo)*np.clip((0.97 - np.hypot(x, y))*6, 0, 1))


def frost():
    ice_mesh()
    ice_faces()
    ice_wave()
    ice_mist()
    ice_fragments()


def portal_mesh():
    """Bend the aperture back along -Z while keeping planar UVs and a flat rim."""
    obj = ["o Portal", "v 0 0 -0.2", "vt 0.5 0.5"]
    sides = 48
    for j, r in enumerate((0.12, 0.24, 0.36, 0.48, 0.56, 0.61, 0.65, 1)):
        z = -0.2*max(0, 1 - (r/0.65)**2)**2
        for a in np.arange(sides)*(2*np.pi/sides):
            x, y = r*np.cos(a)/2, r*np.sin(a)/2
            obj.append(f"v {x:.6f} {y:.6f} {z:.6f}")
            obj.append(f"vt {0.5+x:.6f} {0.5+y:.6f}")
        for i in range(sides):
            u = 2 + j*sides + i
            v = 2 + j*sides + (i+1) % sides
            inner = u - sides if j else 1
            obj.append(f"f {inner}/{inner} {u}/{u} {v}/{v}")
            if j:
                obj.append(f"f {inner}/{inner} {v}/{v} {v-sides}/{v-sides}")
    (OUT / "portal.obj").write_text("\n".join(obj) + "\n", encoding="ascii", newline="\n")


def portal_runes(r, a):
    """Connect points numbered 1 to 9 on a 3x3 grid for each glyph."""
    band = (r > 0.70) & (r < 0.80)
    sector = a[band] % (np.pi/4)
    radius = r[band]
    runes = np.zeros_like(r)
    points = {str(i+1): ((i%3 - 1)*0.022, (i//3 - 1)*0.028) for i in range(9)}
    for i, paths in enumerate((
        ("173", "485", "258"), ("24862", "28"), ("17", "75", "39"),
        ("184", "286", "63"), ("159", "73", "48")
    )):
        angle = sector - np.pi/8 + (i-2)*0.118
        x, y = radius*np.sin(angle), radius*np.cos(angle) - 0.75
        glyph = np.zeros_like(x)
        for path in paths:
            for p, q in zip(path, path[1:]):
                u, v = points[p]
                dx, dy = points[q][0] - u, points[q][1] - v
                xx, yy = x - u, y - v
                h = np.clip((xx*dx + yy*dy)/(dx*dx + dy*dy), 0, 1)
                glyph = np.maximum(glyph, stroke(np.hypot(xx - dx*h, yy - dy*h), 0.005))
        runes[band] += glyph
    return runes


def portal_seal(r, a):
    sector = (a + np.pi/8) % (np.pi/4) - np.pi/8
    u, v = abs(r*np.sin(sector)), r*np.cos(sector) - 0.756
    diamond = u + abs(v)*np.where(v > 0, 0.35, 0.58)
    shadow = np.minimum(r - 0.822, diamond - 0.071)
    save("portal_depth", downsample(np.clip(0.5 - shadow*90, 0, 1)))

    rim = stroke(r - 0.692, 0.005) + 0.37*stroke(r - 0.706, 0.003)
    rim += 0.75*stroke(r - 0.805, 0.005) + 0.28*stroke(r - 0.819, 0.003)
    rim *= u > 0.078 - abs(v)*0.33
    frame = stroke(diamond - 0.056, 0.0055) + 0.42*stroke(diamond - 0.038, 0.003)
    wings = stroke(v - 0.15 + 0.95*u - 1.4*u**2, 0.005)*(u < 0.099)*(u > 0.035)
    ticks = stroke(np.sin(64*a), 0.32)*stroke(r - 0.845, 0.01)*(u > 0.105)
    arc = stroke(r - 0.865, 0.0035)*(u > 0.14)*(u < 0.287)
    star = stroke(abs(sector) - np.pi/8, 0.007)*stroke(r - 0.863, 0.032)
    star += stroke(abs(sector) - np.pi/8, 0.032)*stroke(r - 0.863, 0.007)
    gold = rim + frame + wings + ticks*0.28 + arc*0.34 + 0.56*portal_runes(r, a)
    save("portal_seal", downsample(gold + star))

    cut = u + abs(v)*np.where(v > 0, 0.41, 0.62)
    facets = np.clip((0.029 - cut)*330, 0, 1)*(0.18 + 0.82*(u < abs(v)*0.41))
    halo = stroke(cut, 0.046)*0.25
    rays = stroke(u, 0.004)*stroke(v, 0.155) + stroke(v, 0.004)*stroke(u, 0.044)
    gems = (facets + halo + rays)*np.clip((0.988 - r)*25, 0, 1)
    save("portal_gems", downsample(gems))


def portal_stars():
    """Short tangential streaks and points of light, drawn before the inward flight."""
    rng = np.random.default_rng(8761)
    x, y = grid(1024)
    stars = np.zeros_like(x)
    for i in range(128):
        radius, angle = np.sqrt(rng.uniform(0.025, 0.77)), rng.uniform(0, 2*np.pi)
        s, c = np.sin(angle), np.cos(angle)
        u, v = radius*c, radius*s
        left, top = int((u+1)*512)-48, int((v+1)*512)-48
        box = np.s_[top:top+96, left:left+96]
        dx, dy = x[box] - u, y[box] - v
        p, q = dx*c + dy*s, dy*c - dx*s
        w = rng.uniform(0.0028, 0.008)
        if i < 7:
            light = stroke(p, 0.003)*stroke(q, 0.035) + stroke(q, 0.003)*stroke(p, 0.038)
            light += stroke(np.hypot(p, q), 0.011) + 0.17*stroke(np.hypot(p, q), 0.032)
        else:
            light = stroke(p - 0.3*q, w)*stroke(q, w*rng.uniform(1, 3))*rng.uniform(0.2, 1)
        stars[box] += light
    save("portal_stars", downsample(stars))


def portal_vortex(r, a):
    # Warp the two currents in opposite directions so both pull light inwards.
    curl = a - 5.3*np.log(0.35 + r)
    dx, dy = fire_warp(r*np.cos(curl), r*np.sin(curl))
    twist = 3*curl + 5.8*dx + np.sin(2*curl + 5*r) + 0.29*np.sin(10*curl + 9*dy)
    stream = 0.5 + 0.5*np.cos(twist)
    dust = 0.5 + 0.5*np.sin(11*curl + 9*dy + 15*r)
    cloud = (0.055 + 0.58*stream**4 + 0.27*dust**9)*stroke(r - 0.51, 0.19)
    line = stroke(np.sin(twist/2), 0.069)*stroke(r - 0.44, 0.23)
    halo = stroke(r - 0.61 + 0.16*dy, 0.04)
    edge = stroke(r - 0.65 + 0.05*dx, 0.012)
    fade = np.clip((0.69 - r)*29, 0, 1)*np.clip((r - 0.105)*8, 0, 1)
    save("portal_vortex", downsample((cloud + 0.68*line + 0.48*halo + edge)*fade))

    curl = a + 4.7*np.log(0.27 + r)
    dx, dy = fire_warp(r*np.sin(curl), r*np.cos(curl))
    wave = 2*curl + 4*dx + 0.48*np.cos(5*curl)
    wisp = 0.5 + 0.5*np.cos(8*curl + 4.7*dy)
    band = 0.5 + 0.5*np.cos(wave)
    spiral = (0.18*band**3 + 0.72*band*wisp**14)*stroke(r - 0.43, 0.16)
    surge = 0.5 + 0.5*np.sin(3*a + 13*dy)
    rim = stroke(r - 0.647 + 0.009*np.sin(9*a + 8*dy), 0.005 + 0.01*surge)
    jets = stroke(r - 0.61 + 0.033*np.sin(5*a + 4*r + dx), 0.006)*surge
    save("portal_spiral", downsample((spiral + rim + jets)*fade))


def portal():
    portal_mesh()
    portal_stars()
    x, y = grid(1024)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    portal_seal(r, a)
    portal_vortex(r, a)


def main():
    OUT.mkdir(exist_ok=True)
    x, y = grid(128)
    r = np.hypot(x, y)
    glow = stroke(r, 0.32)
    save("orb", glow + 0.7*stroke(r, 0.16))
    save("ring", stroke(r - 0.76, 0.035) + 0.22*stroke(r - 0.73, 0.12))
    save("flare", glow + 0.65*stroke(y, 0.043)*stroke(x, 0.52)
         + 0.65*stroke(x, 0.043)*stroke(y, 0.52))
    save("beam", stroke(y, 0.38))
    flare_hdr()
    spark_hdr()
    firework_comet()
    firework_streak()
    firework_burst("firework_willow", 52, 0.32, 100007)
    firework_burst("firework_peony", 36, 0.08, 200007)
    impact()
    shield()
    heal_ground()
    heal_sprites()
    fire_core()
    fire_wake()
    fire_trail()
    sword()
    frost()
    portal()


if __name__ == "__main__":
    main()
