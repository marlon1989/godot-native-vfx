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


def save_hdr(name, power):
    """Split additive intensity between linear RGB and alpha to retain faint HDR gradients."""
    alpha = np.sqrt(np.clip(power, 0, 1))
    srgb = np.where(alpha < 0.0031308, 12.92*alpha, 1.055*alpha**(1/2.4) - 0.055)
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
    shield()


if __name__ == "__main__":
    main()
