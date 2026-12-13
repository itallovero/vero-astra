"""Seamless microstructure, tangent normals and synthesized vehicle loop."""

import numpy as np, zlib, struct, wave
from atelier import *


def save_png(file, pixels):
    def piece(label, data):
        return (
            len(data).to_bytes(4, "big")
            + label
            + data
            + struct.pack(">I", zlib.crc32(label + data))
        )

    h, w, _ = pixels.shape
    data = b"".join(b"\0" + row.tobytes() for row in pixels)
    file.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + piece(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
        + piece(b"IDAT", zlib.compress(data))
        + piece(b"IEND", b"")
    )


def generate():
    rng = np.random.default_rng(237)
    N = 512
    y, x = np.mgrid[0:N, 0:N] * tau / N

    def noise(radius):
        freq = np.fft.fftfreq(N)
        a = np.fft.ifft2(
            np.fft.fft2(rng.normal(size=x.shape))
            * np.exp(-(freq[:, None] ** 2 + freq[None, :] ** 2) * radius**2)
        ).real
        return a / a.std()

    for name, h in [
        ("stone", noise(1) + 0.6 * noise(6) + 0.8 * noise(27)),
        ("weave", np.sin(x * 106) * np.sin(y * 106) + 0.17 * noise(3)),
        ("grain", noise(4) * 0.46 + noise(2) * 0.28),
        (
            "timber",
            np.sin(27 * y + 0.7 * np.sin(x * 4) + 0.29 * noise(34)) + 0.4 * noise(4),
        ),
    ]:
        dx, dy = [
            (np.roll(h, 1, axis=k) - np.roll(h, -1, axis=k)) * 0.154 for k in (1, 0)
        ]
        norm = np.stack([dx, -dy, np.ones_like(x)], axis=-1)
        normal = norm / np.linalg.norm(norm, axis=2, keepdims=True)
        # R = linear albedo multiplier, G = roughness multiplier, B = cavity
        mask = np.stack(
            [0.84 + 0.1 * h, 0.87 - 0.078 * h, np.minimum(1, 0.98 + 0.07 * h)], axis=-1
        )
        for suffix, tex in [("N", normal * 0.5 + 0.5), ("M", mask)]:
            save_png(
                OUT / (name + "_" + suffix + ".png"),
                np.clip(tex * 255, 0, 255).astype("uint8"),
            )
    with wave.open(str(OUT / "Motor.wav"), "wb") as out:
        out.setparams((1, 2, 44100, 0, "NONE", "NONE"))
        t = np.arange(44100 * 2) * tau / 44100
        a = 36 * t + 0.11 * np.sin(2 * t)
        wavelet = sum(np.sin(k * a + 0.2 * k * k) / (k**0.83) for k in range(1, 14))
        out.writeframes(
            (
                (
                    wavelet * (0.8 + 0.12 * np.cos(18 * t))
                    + 0.018 * rng.normal(size=t.shape)
                )
                * 7800
            )
            .astype("<i2")
            .tobytes()
        )
