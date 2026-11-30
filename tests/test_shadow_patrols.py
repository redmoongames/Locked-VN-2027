#!/usr/bin/env python3
"""Check distinct native animation frames and room distribution."""
import json
import struct
import zlib
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'assets/exploration'
m = json.loads((root/'rooms/mansion_compare_640_refined.tmj').read_text())
entities = next(layer['objects'] for layer in m['layers'] if layer['name'] == 'entities')
monsters = [o for o in entities if o['name'].startswith('shadow_')]
assert len(monsters) == 10
assert {int(o['x']//768) for o in monsters} == {0,1,2,3}
for monster in monsters:
    p = {item['name']: item['value'] for item in monster['properties']}
    assert (p['frame_width'], p['frame_height'], p['frames']) == (64, 64, 8)
    data = (root/p['sprite']).read_bytes()
    assert struct.unpack_from('>II', data, 16) == (512, 64)
    off, chunks = 8, []
    while off < len(data):
        length = struct.unpack_from('>I', data, off)[0]
        kind = data[off+4:off+8]
        if kind == b'IDAT': chunks.append(data[off+8:off+8+length])
        off += 12 + length
    raw = zlib.decompress(b''.join(chunks)); stride = 512*4+1
    assert all(raw[y*stride] == 0 for y in range(64))
    frames = [b''.join(raw[y*stride+1+f*64*4:y*stride+1+(f+1)*64*4] for y in range(64)) for f in range(8)]
    assert len(set(frames)) >= 3, f"{monster['name']}: insufficient animation"
print('Ten animated sprite sheets distributed across four rooms')
