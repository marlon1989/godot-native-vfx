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


def shield():
    x, y = grid(512)
    x = abs(x)
    edge = np.maximum.reduce([x - 0.72, -y + 0.38*x - 0.88,
                              y + 0.68*x - 0.91, y + 1.55*x - 1.33,
                              y + 3.8*x - 2.72])
    rim = stroke(edge, 0.012) + 0.65*stroke(edge, 0.045)
    rim += 0.5*stroke(edge + 0.075, 0.007)
    u, v = x / 0.16, y / 0.16
    lattice = np.full_like(x, 2)
    for shift in (0, 0.5):
        a = abs((u + shift + 0.5) % 1 - 0.5)
        b = abs((v + (shift + 0.5)*np.sqrt(3)) % np.sqrt(3) - np.sqrt(3)/2)
        lattice = np.minimum(lattice, np.maximum(a, 0.5*a + np.sqrt(3)/2*b))
    cells = stroke(lattice - 0.5, 0.023)
    face = 0.027 + 0.08*cells + 0.07*stroke(edge, 0.27)
    crest = stroke(x + 0.6*abs(y + 0.07) - 0.18, 0.012)
    save("shield", rim + (edge < -0.08)*face + crest)
    save("rim", stroke(edge, 0.018) + 0.18*stroke(edge, 0.06))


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
    shield()


if __name__ == "__main__":
    main()
