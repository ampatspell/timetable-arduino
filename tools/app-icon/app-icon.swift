#!/usr/bin/env swift
// Writes mac/Timetable.icns, the macOS app's icon: bus-stop.svg (the status bar's icon, from Tabler Icons, in vector)
// in white on a rounded square in the app's background colour, BACKGROUND_COLOR in src/app.h. Don't edit the .icns.
//
// Usage: ./tools/app-icon/app-icon.swift

import AppKit

let root = URL(fileURLWithPath: #filePath).deletingLastPathComponent().deletingLastPathComponent()
  .deletingLastPathComponent()
let svgURL = root.appendingPathComponent("tools/app-icon/bus-stop.svg")
let appHeaderURL = root.appendingPathComponent("src/app.h")
let icnsURL = root.appendingPathComponent("mac/Timetable.icns")

func fail(_ message: String) -> Never {
  FileHandle.standardError.write((message + "\n").data(using: .utf8)!)
  exit(1)
}

// "#define BACKGROUND_COLOR COLOR_RGB(230, 150, 222)", with RGB565's precision, like on the panel.
func backgroundColor() -> NSColor {
  let pattern = try! Regex<(Substring, Substring, Substring, Substring)>(
    #"#define BACKGROUND_COLOR COLOR_RGB\((\d+), *(\d+), *(\d+)\)"#)
  guard let header = try? String(contentsOf: appHeaderURL, encoding: .utf8),
    let match = header.firstMatch(of: pattern),
    let r = Int(match.1), let g = Int(match.2), let b = Int(match.3)
  else { fail("No BACKGROUND_COLOR COLOR_RGB(r, g, b) in \(appHeaderURL.path)") }
  func expand(_ value: Int, _ bits: Int) -> CGFloat {
    let high = value >> (8 - bits)
    return CGFloat(high << (8 - bits) | high >> (2 * bits - 8)) / 255
  }
  return NSColor(srgbRed: expand(r, 5), green: expand(g, 6), blue: expand(b, 5), alpha: 1)
}

// The icon in white: the SVG draws in currentColor.
func symbol() -> NSImage {
  guard var svg = try? String(contentsOf: svgURL, encoding: .utf8) else { fail("Can't read \(svgURL.path)") }
  svg = svg.replacingOccurrences(of: "currentColor", with: "#ffffff")
  guard let image = NSImage(data: svg.data(using: .utf8)!) else { fail("Can't render \(svgURL.path)") }
  return image
}

// Apple's grid for a 1024 px icon: an 824 px rounded square in the middle, with room for its shadow.
func render(size: Int, background: NSColor, symbol: NSImage) -> Data {
  let rep = NSBitmapImageRep(
    bitmapDataPlanes: nil, pixelsWide: size, pixelsHigh: size, bitsPerSample: 8, samplesPerPixel: 4,
    hasAlpha: true, isPlanar: false, colorSpaceName: .calibratedRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    .retagging(with: .sRGB)!  // the pink's values as they are, like the panel's
  rep.size = NSSize(width: size, height: size)
  NSGraphicsContext.saveGraphicsState()
  NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
  let scale = CGFloat(size) / 1024
  let square = NSRect(x: 100, y: 100, width: 824, height: 824)
  let transform = NSAffineTransform()
  transform.scale(by: scale)
  transform.concat()

  let shadow = NSShadow()
  shadow.shadowColor = NSColor.black.withAlphaComponent(0.3)
  shadow.shadowOffset = NSSize(width: 0, height: -10)
  shadow.shadowBlurRadius = 20
  NSGraphicsContext.saveGraphicsState()
  shadow.set()
  background.setFill()
  NSBezierPath(roundedRect: square, xRadius: 185, yRadius: 185).fill()
  NSGraphicsContext.restoreGraphicsState()

  let symbolSize: CGFloat = 560
  symbol.draw(
    in: NSRect(x: 512 - symbolSize / 2, y: 512 - symbolSize / 2, width: symbolSize, height: symbolSize))
  NSGraphicsContext.restoreGraphicsState()
  return rep.representation(using: .png, properties: [:])!
}

let background = backgroundColor()
let image = symbol()
let iconset = FileManager.default.temporaryDirectory.appendingPathComponent("Timetable.iconset")
try? FileManager.default.removeItem(at: iconset)
try! FileManager.default.createDirectory(at: iconset, withIntermediateDirectories: true)
for points in [16, 32, 128, 256, 512] {
  for scale in [1, 2] {
    let name = scale == 1 ? "icon_\(points)x\(points).png" : "icon_\(points)x\(points)@2x.png"
    try! render(size: points * scale, background: background, symbol: image).write(
      to: iconset.appendingPathComponent(name))
  }
}

let iconutil = Process()
iconutil.executableURL = URL(fileURLWithPath: "/usr/bin/iconutil")
iconutil.arguments = ["--convert", "icns", "--output", icnsURL.path, iconset.path]
try! iconutil.run()
iconutil.waitUntilExit()
try? FileManager.default.removeItem(at: iconset)
guard iconutil.terminationStatus == 0 else { fail("iconutil failed") }
print("Wrote \(icnsURL.path)")
