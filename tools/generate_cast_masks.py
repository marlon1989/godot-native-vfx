"""Build the area spells, bolts and spark textures from analytic shapes."""
import numpy as np
from PIL import Image

from generate_preset_masks import OUT, grid, save, save_hdr, stroke


def surface(name, profile, axis="y", tilt=0, sides=40):
    """Revolve (axial position, radius, OBJ v) with a duplicate UV seam."""
    lines = [f"o {name}"]
    for row, (height, radius, v) in enumerate(profile):
        for i in range(sides + 1):
            u = i / sides
            angle = 2*np.pi*u
            x, z = radius*np.cos(angle), radius*np.sin(angle)
            y = height
            if axis == "z":
                y, z = z, height
            elif tilt:
                y, z = y*np.cos(tilt) - z*np.sin(tilt), y*np.sin(tilt) + z*np.cos(tilt)
            lines.append(f"v {x:.6f} {y:.6f} {z:.6f}")
            lines.append(f"vt {u:.6f} {v:.6f}")
            if row and i:
                b = row*(sides + 1) + i
                a = b - sides - 1
                if profile[row-1][1]:
                    lines.append(f"f {a}/{a} {b}/{b} {a+1}/{a+1}")
                if radius:
                    lines.append(f"f {a+1}/{a+1} {b}/{b} {b+1}/{b+1}")
    (OUT / f"{name}.obj").write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")


def meshes():
    surface("cast_column", [(0, 0.78, 0), (3.75, 0.69, 1)])
    dome = [(1.8*np.sin(a), 1.8*np.cos(a), a*2/np.pi) for a in np.arange(10)*np.pi/20]
    surface("cast_dome", dome + [(1.8, 0, 1)])
    surface("cast_orbit", [(-0.14, 1.62, 0), (0.14, 1.69, 1)], tilt=0.47, sides=64)
    # The front faces -Z. V decreases towards the tail, fading the open skirt.
    surface("bolt_sun", [(-1.08, 0, 1), (-1, 0.34, 0.92), (-0.81, 0.56, 0.81),
                         (-0.49, 0.69, 0.69), (-0.12, 0.73, 0.55), (0.42, 0.68, 0.35),
                         (0.96, 0.52, 0.18), (1.67, 0.24, 0)], axis="z")
    surface("bolt_arc", [(-1.82, 0, 1), (-0.8, 0.38, 0.76), (-0.18, 0.56, 0.57),
                         (0.28, 0.62, 0.43), (0.75, 0.47, 0.29), (1.9, 0.08, 0)], axis="z", sides=12)


def red(name, field):
    """Scroll and ribbon shaders read raw red, independent of opacity."""
    values = np.rint(255*np.clip(field, 0, 1)).astype(np.uint8)
    Image.fromarray(values).convert("RGB").save(OUT / f"{name}.png")


def flows():
    x, y = grid(256)
    u, v = np.pi*x, np.pi*y
    # Periodic domain warping keeps both scrolling axes seamless.
    p = u + 0.29*np.sin(3*v + u) + 0.16*np.cos(3*u - 2*v)
    q = v + 0.2*np.cos(3*u + 2*v) + 0.11*np.sin(5*v - u)
    field = np.sin(3*p + 2*q) + 0.7*np.cos(4*q - p) + 0.28*np.sin(7*p + 3*q)
    veins = stroke(field, 0.14) + 0.36*stroke(field, 0.44)
    red("cast_veins", 0.88*veins + 0.17*stroke(field - 0.68, 0.12))
    wisps = np.sin(6*u + 1.7*q + np.sin(4*p) - 0.7*v) + 0.42*field
    red("cast_flux", 0.1 + 0.61*stroke(wisps, 0.45) + 0.24*veins + 0.1*np.cos(7*u - 3*v))
    flame = np.hypot(1.16*x + 0.14*field, 1.45*y + 0.2*np.cos(6*p))
    save("cast_fire", np.clip(1.25 - 1.46*flame, 0, 1)*(0.32 + 0.68*stroke(field, 0.84)))


def ribbons():
    x, y = grid(512)
    a = np.pi*x
    plasma = 0.63*stroke(y, 0.115)
    for i in range(5):
        w = np.sin((i + 2)*a + i)
        center = 0.29*np.sin(2*a + 1.23*i + 0.44*w) + 0.08*np.cos(5*a + 2*i)
        plasma += stroke(y - center, 0.065 + 0.036*w)*(0.6 + 0.36*w)
    red("bolt_plasma", plasma + 0.1*stroke(y, 0.38))
    rng = np.random.default_rng(4283)
    path = np.zeros_like(x)
    for n in (8, 16, 32, 64):
        offsets = rng.uniform(-1, 1, n)
        path += np.interp(x, np.linspace(-1, 1, n+1), np.append(offsets, offsets[0]))*(2.1/n)
    arc = stroke(y - path, 0.019) + 0.45*stroke(y - path, 0.05) + 0.16*stroke(y - path, 0.12)
    fork = stroke(y - 0.73*path + 0.13*np.sin(5*a), 0.012)*stroke(np.cos(3*a), 0.58)
    red("bolt_lightning", arc + 0.7*fork + 0.19*stroke(y, 0.055))


def flashes():
    x, y = grid(512)
    r, a = np.hypot(x, y), np.arctan2(y, x)
    spokes = (0.5 + 0.5*np.cos(15*a + 0.75*np.sin(7*a)))**5
    tips = 0.73 + 0.19*np.cos(4*a) + 0.055*np.sin(7*a)
    save_hdr("cast_flash", stroke(r, 0.25) + spokes*np.clip(1 - r/tips, 0, 1)**1.4)
    fracture = np.sin(18*r - 2*a + 0.57*np.sin(6*a + 28*r))
    chips = stroke(fracture, 0.29)*np.clip(0.4 + np.sin(7*a + 14*r + np.cos(19*a)), 0, 1)
    save_hdr("bolt_scar", stroke(r, 0.22) + chips*stroke(r, 0.63)*np.clip((1 - r)*6, 0, 1))
    edge = np.clip((0.99 - r)*10, 0, 1)
    wave = stroke(r - 0.81, 0.028) + 0.28*stroke(r - 0.78, 0.09)
    save_hdr("cast_wave", edge*(wave + 0.44*stroke(r - 0.7, 0.013)*stroke(np.sin(3*a), 0.54)))
    save("cast_glint", edge*(stroke(r, 0.105) + 0.62*stroke(r, 0.38) + 0.2*stroke(r, 0.55)))


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    meshes()
    flows()
    ribbons()
    flashes()
