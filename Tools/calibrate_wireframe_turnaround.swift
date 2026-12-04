import CoreGraphics
import Foundation
import ImageIO
import UniformTypeIdentifiers

let size = 1254
let pitch = size * 4
let colorSpace = CGColorSpace(name: CGColorSpace.sRGB)!
let bitmapInfo = CGImageAlphaInfo.noneSkipLast.rawValue

struct Frame: Decodable {
    let view: String
    let floor: Int
    let splits: [Int]
    let crowns: [Int]
    let ankles: [Int]
    let offsets: [Int]?
}

struct Calibration: Decodable {
    let reference: String
    let frames: [Frame]
}

func pixels(from url: URL) throws -> [UInt8] {
    guard let source = CGImageSourceCreateWithURL(url as CFURL, nil),
          let image = CGImageSourceCreateImageAtIndex(source, 0, nil),
          image.width == size, image.height == size else {
        throw CocoaError(.fileReadCorruptFile)
    }
    var pixels = [UInt8](repeating: 255, count: size * pitch)
    try pixels.withUnsafeMutableBytes { buffer in
        guard let context = CGContext(
            data: buffer.baseAddress, width: size, height: size, bitsPerComponent: 8,
            bytesPerRow: pitch, space: colorSpace, bitmapInfo: bitmapInfo
        ) else { throw CocoaError(.coderInvalidValue) }
        context.draw(image, in: CGRect(x: 0, y: 0, width: size, height: size))
    }
    return pixels
}

func png(_ pixels: [UInt8], at url: URL) throws {
    let data = Data(pixels)
    guard let provider = CGDataProvider(data: data as CFData),
          let image = CGImage(
            width: size, height: size, bitsPerComponent: 8, bitsPerPixel: 32,
            bytesPerRow: pitch, space: colorSpace, bitmapInfo: CGBitmapInfo(rawValue: bitmapInfo),
            provider: provider, decode: nil, shouldInterpolate: false, intent: .defaultIntent
          ),
          let output = CGImageDestinationCreateWithURL(url as CFURL, UTType.png.identifier as CFString, 1, nil)
    else { throw CocoaError(.fileWriteUnknown) }
    CGImageDestinationAddImage(output, image, nil)
    guard CGImageDestinationFinalize(output) else { throw CocoaError(.fileWriteUnknown) }
}

func background(_ data: [UInt8], x: Int, y: Int, c: Int, floor: Int) -> Double {
    let backgroundY = (floor - 2 ... floor + 2).contains(y) ? floor - 3 : y
    let row = backgroundY * pitch
    let left = Double(data[row + 20 * 4 + c])
    let right = Double(data[row + 1233 * 4 + c])
    return left + (right - left) * Double(x - 20) / 1213
}

func resample(_ data: [UInt8], x: Double, y: Double, channel: Int) -> Double {
    let x0 = Int(x)
    let y0 = Int(y)
    let dx = x - Double(x0)
    let dy = y - Double(y0)
    let position = y0 * pitch + x0 * 4 + channel
    let upper = (1 - dx) * Double(data[position]) + dx * Double(data[position + 4])
    let lower = (1 - dx) * Double(data[position + pitch]) + dx * Double(data[position + pitch + 4])
    return (1 - dy) * upper + dy * lower
}

func align(_ input: [UInt8], frame: Frame, reference: Frame, plate: [UInt8]) -> [UInt8] {
    var output = plate
    var best = [Float](repeating: 0, count: size * size)
    var edgesOnRows = Array(repeating: Array(repeating: (min: size, max: -1), count: size), count: 3)
    let edges = [1] + frame.splits + [size - 2]
    for index in 0..<3 {
        let scale = Double(reference.floor - reference.crowns[index])
            / Double(frame.floor - frame.crowns[index])
        let oldPivot = Double(frame.ankles[index])
        let newPivot = Double(reference.ankles[index] + (frame.offsets?[index] ?? 0))
        let left = edges[index]
        let right = edges[index + 1]
        let start = max(0, Int(ceil(newPivot + (Double(left) - oldPivot) * scale)))
        let end = min(size - 1, Int(floor(newPivot + (Double(right) - oldPivot) * scale)))
        for y in 0..<reference.floor {
            // The plate carries the reference floor stroke; sample the art just above its source stroke.
            let sy = min(Double(frame.floor) - 2.1,
                         Double(frame.floor) + Double(y - reference.floor) / scale)
            if sy < 0 { continue }
            let sourceRow = Int(sy.rounded())
            for x in start...end {
                let sx = max(0, min(Double(size - 2), oldPivot + (Double(x) - newPivot) / scale))
                let alpha = max(0, min(1, min(sx - Double(left), Double(right) - sx) / 9))
                let i = y * size + x
                let target = i * 4
                var delta = SIMD3<Double>()
                for c in 0..<3 {
                    delta[c] = alpha * (
                        resample(input, x: sx, y: sy, channel: c)
                        - background(input, x: Int(sx.rounded()), y: sourceRow, c: c, floor: frame.floor)
                    )
                }
                let contrast = Float(max(abs(delta[0]), abs(delta[1]), abs(delta[2])))
                if y < reference.floor - 5 && contrast > 18 {
                    edgesOnRows[index][y].min = min(edgesOnRows[index][y].min, x)
                    edgesOnRows[index][y].max = max(edgesOnRows[index][y].max, x)
                }
                if contrast <= best[i] { continue }
                best[i] = contrast
                for c in 0..<3 {
                    output[target + c] = UInt8(clamping: Int((Double(plate[target + c]) + delta[c]).rounded()))
                }
            }
        }
        print(String(format: "  %d: %.4f", index + 1, scale))
    }
    for pair in 0..<2 {
        let gaps = zip(edgesOnRows[pair], edgesOnRows[pair + 1]).enumerated().compactMap { row, edges in
            let (left, right) = edges
            return left.max >= 0 && right.min < size ? (row, right.min - left.max - 1) : nil
        }
        if let (row, width) = gaps.min(by: { $0.1 < $1.1 }) {
            print("  gap \(pair + 1): \(width) px at y=\(row)")
        }
    }
    return output
}

guard CommandLine.arguments.count == 4 else {
    fputs("Usage: calibrate_wireframe_turnaround <calibration.json> <source-dir> <output-dir>\n", stderr)
    exit(2)
}
let arguments = CommandLine.arguments
let manifest = try JSONDecoder().decode(Calibration.self, from: Data(contentsOf: URL(fileURLWithPath: arguments[1])))
let source = URL(fileURLWithPath: arguments[2], isDirectory: true)
let output = URL(fileURLWithPath: arguments[3], isDirectory: true)
guard source.standardizedFileURL != output.standardizedFileURL,
      let reference = manifest.frames.first(where: { $0.view == manifest.reference }),
      manifest.frames.allSatisfy({ frame in
          (4 ..< size - 3).contains(frame.floor)
              && frame.splits.count == 2 && frame.crowns.count == 3 && frame.ankles.count == 3
              && frame.crowns.allSatisfy { (0 ..< frame.floor).contains($0) }
              && frame.ankles.allSatisfy { (0 ..< size).contains($0) }
              && (frame.offsets?.count ?? 3) == 3
              && 1 < frame.splits[0] && frame.splits[0] < frame.splits[1] && frame.splits[1] < size - 2
      }) else {
    throw CocoaError(.coderInvalidValue)
}
func name(_ view: String) -> String { "(default)-wireframe-lineup-\(view).png" }

try FileManager.default.createDirectory(at: output, withIntermediateDirectories: true)
let anchorURL = source.appendingPathComponent(name(reference.view))
let anchor = try pixels(from: anchorURL)
var plate = [UInt8](repeating: 255, count: size * pitch)
for y in 0..<size {
    for x in 0..<size {
        for c in 0..<3 {
            var value = background(anchor, x: x, y: y, c: c, floor: reference.floor)
            if y == reference.floor && (62...1192).contains(x) { value -= 55 }
            plate[y * pitch + x * 4 + c] = UInt8(clamping: Int(value.rounded()))
        }
    }
}

for frame in manifest.frames {
    let input = source.appendingPathComponent(name(frame.view))
    let target = output.appendingPathComponent(name(frame.view))
    print(frame.view)
    if frame.view == reference.view {
        try Data(contentsOf: anchorURL).write(to: target, options: .atomic)
    } else {
        try png(align(try pixels(from: input), frame: frame, reference: reference, plate: plate), at: target)
    }
}
