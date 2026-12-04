"""Library radio pixel art, wall call effects, and synthesized radio signals."""

import io
import math
import random
import struct
import wave

from PIL import Image, ImageDraw


def library_radio_sprites():
    dock = Image.new("RGBA", (32, 32))
    d = ImageDraw.Draw(dock)
    d.rounded_rectangle((3, 7, 28, 29), radius=2, fill="#523d37", outline="#221b26")
    d.line((5, 8, 25, 8), fill="#a27a56")
    d.rectangle((5, 10, 25, 26), fill="#806047", outline="#604439")
    d.rectangle((7, 10, 19, 25), fill="#30282a", outline="#221e24")
    d.line([(8, 12), (8, 23), (18, 23)], fill="#584940")
    d.line((10, 22, 16, 22), fill="#aa8251")  # Charging contacts in the empty cradle.
    d.line((11, 21, 15, 21), fill="#1e1b21")
    d.rectangle((21, 11, 25, 24), fill="#423638", outline="#2b242c")
    d.rectangle((22, 13, 24, 15), fill="#795b40")
    for y in (18, 20, 22):
        d.line((22, y, 24, y), fill="#756354")
    d.line((5, 27, 25, 27), fill="#b28a60")
    d.line((5, 28, 26, 28), fill="#684938")
    d.point([(5, 9), (25, 9), (6, 25), (25, 25)], fill="#c6a579")

    radio = dock.copy()
    d = ImageDraw.Draw(radio)
    d.line((16, 1, 16, 10), fill="#212127", width=2)
    d.line((16, 1, 16, 5), fill="#ada087")
    d.line((10, 8, 11, 8), fill="#443d37")
    d.rounded_rectangle((8, 9, 19, 25), radius=2, fill="#5a5b53", outline="#1c1c24")
    d.line((10, 10, 16, 10), fill="#a09a79")
    d.line((17, 11, 17, 23), fill="#3b3e3a")
    d.rectangle((10, 12, 16, 15), fill="#976d43", outline="#33312c")
    d.line((11, 13, 13, 13), fill="#d5ab73")
    for y in (17, 19, 21):
        d.line((10, y, 16, y), fill="#292a2b")
    d.line((11, 23, 15, 23), fill="#81806a")
    return {"Locations/Courtyard/library_radio.png": radio, "Locations/Courtyard/library_radio_dock.png": dock}


def ring_sprites():
    """One steady LED frame followed by four expanding pulses for each device."""
    return {
        "Locations/Courtyard/payphone_ring.png": ring_sheet((19, 5), (255, 104, 78), (7, 24), 7),
        "Locations/Courtyard/library_radio_signal.png": ring_sheet((23, 14), (255, 188, 94), (8, 19), 4),
    }


def ring_sheet(emitter, color, sides, center_y):
    size, border = 40, 4
    sheet = Image.new("RGBA", (size * 5, size))
    x, y = (coord + border for coord in emitter)
    for index in range(5):
        frame = Image.new("RGBA", (size, size))
        d = ImageDraw.Draw(frame)
        d.point((x, y), fill=(*color, 210))
        if index:
            alpha = (255, 255, 220, 125)[index - 1]
            d.point([(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], fill=(*color, alpha // 2))
            d.point((x, y), fill=(255, 237, 197, alpha))
            rise = 2 if index < 3 else 3
            middle = center_y + border
            for edge, direction in zip(sides, (-1, 1)):
                wave_x = edge + border + direction * (index + 1)
                wave = [(wave_x, middle - rise), (wave_x + direction, middle - rise + 1),
                        (wave_x + direction, middle + rise - 1), (wave_x, middle + rise)]
                d.line(wave, fill=(*color, alpha))
        sheet.alpha_composite(frame, (index * size, 0))
    return sheet


def radio_signal(pulses, duration):
    rate = 22050
    randomizer = random.Random(2027)
    samples = bytearray()
    for index in range(round(duration * rate)):
        time = index / rate
        volume = 0.0
        for start, length, pitch in pulses:
            elapsed = time - start
            if not 0 <= elapsed < length:
                continue
            envelope = min(1.0, elapsed / 0.012, (length - elapsed) / 0.038)
            tone = math.sin(math.tau * pitch * elapsed) + 0.24 * math.sin(math.tau * 2.03 * pitch * elapsed)
            noise = randomizer.uniform(-1, 1)
            volume += envelope * (0.32 * tone + 0.055 * noise)
        samples.extend(struct.pack("<h", round(32767 * volume)))
    output = io.BytesIO()
    with wave.open(output, "wb") as track:
        track.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        track.writeframes(samples)
    return output.getvalue()


def library_radio_sounds():
    return {
        "library_radio_ring.wav": radio_signal(((0.03, 0.21, 780), (0.32, 0.24, 605)), 2.4),
        "radio_chirp.wav": radio_signal(((0.01, 0.075, 770), (0.10, 0.08, 535)), 0.22),
    }
