// Render the Finder canvas at both backing scales. Finder draws the real icons and labels.
import AppKit

let width = 660, height = 400
let ruby = NSColor(srgbRed: 1, green: 0.09, blue: 0.27, alpha: 1)
let blush = NSColor(srgbRed: 1, green: 0.52, blue: 0.59, alpha: 1)
let ink = NSColor(srgbRed: 0.046, green: 0.027, blue: 0.056, alpha: 1)

func centered(_ text: String, _ top: CGFloat, _ font: NSFont, _ color: NSColor, x: CGFloat = 330) {
    let attributes: [NSAttributedString.Key: Any] = [.font: font, .foregroundColor: color]
    let line = NSAttributedString(string: text, attributes: attributes)
    line.draw(at: NSPoint(x: x - line.size().width / 2,
                          y: CGFloat(height) - top - line.size().height))
}

func bloom(_ x: CGFloat, _ y: CGFloat, _ radius: CGFloat, _ color: NSColor) {
    let point = NSPoint(x: x, y: y)
    NSGradient(starting: color, ending: color.withAlphaComponent(0))!
        .draw(fromCenter: point, radius: 0, toCenter: point, radius: radius, options: [])
}

func draw() {
    ink.setFill()
    NSRect(x: 0, y: 0, width: width, height: height).fill()
    bloom(322, 480, 430, ruby.withAlphaComponent(0.19))
    bloom(110, -54, 288, ruby.withAlphaComponent(0.31))
    bloom(642, 22, 234, ruby.withAlphaComponent(0.22))
    // Fine strands sweep below the filename area, leaving room for localized labels.
    for i in 0...68 {
        let t = Double(i) / 68
        let path = NSBezierPath()
        path.move(to: NSPoint(x: -1, y: 10 + t * 108))
        path.curve(to: NSPoint(x: 345, y: 50 - t * 38),
                   controlPoint1: NSPoint(x: 158, y: 136 - t * 138),
                   controlPoint2: NSPoint(x: 197, y: -64 + t * 132))
        path.curve(to: NSPoint(x: 661, y: 9 + t * 104),
                   controlPoint1: NSPoint(x: 478, y: 152 - t * 174),
                   controlPoint2: NSPoint(x: 572, y: -15 + t * 132))
        let peak = exp(-pow((t - 0.66) * 11, 2))
        ruby.blended(withFraction: peak * 0.65, of: blush)!.withAlphaComponent(0.22 + peak * 0.6).setStroke()
        path.lineWidth = 0.65 + peak * 0.45
        path.stroke()
    }
    // Finder draws black filenames on picture backgrounds. Keep the actual names
    // for VoiceOver and keyboard navigation. Print high-contrast captions under each icon.
    for (x, label) in [(158.0, "Drag from here"), (502.0, "Drop here")] {
        let center = NSPoint(x: x, y: 126)
        NSGraphicsContext.saveGraphicsState()
        let transform = NSAffineTransform()
        transform.translateX(by: center.x, yBy: center.y)
        transform.scaleX(by: 1, yBy: 0.25)
        transform.concat()
        NSGradient(starting: .black, ending: NSColor.black.withAlphaComponent(0))!
            .draw(fromCenter: .zero, radius: 85, toCenter: .zero, radius: 180,
                  options: [.drawsBeforeStartingLocation])
        NSGraphicsContext.restoreGraphicsState()
        centered(label, 288, .systemFont(ofSize: 15, weight: .semibold), .white, x: x)
    }
    centered("Install Eargasm", 36, .systemFont(ofSize: 32, weight: .bold), .white)
    centered("Drag Eargasm to the Applications folder.", 84,
             .systemFont(ofSize: 16, weight: .medium), .white.withAlphaComponent(0.82))
    let arrow = NSBezierPath()
    arrow.move(to: NSPoint(x: 242, y: 201))
    for (x,y) in [(277,201),(285,209),(296,191),(307,228),(319,178),(329,207),
                  (335,201),(418,201),(396,223)] {
        arrow.line(to: NSPoint(x: x, y: y))
    }
    arrow.move(to: NSPoint(x: 418, y: 201))
    arrow.line(to: NSPoint(x: 396, y: 179))
    arrow.lineCapStyle = .round
    arrow.lineJoinStyle = .round
    arrow.lineWidth = 4.5
    let glow = NSShadow()
    glow.shadowColor = ruby
    glow.shadowBlurRadius = 13
    glow.shadowOffset = .zero
    glow.set()
    ruby.setStroke()
    arrow.stroke()
    blush.setStroke()
    arrow.lineWidth = 2.0
    arrow.stroke()
}

for scale in 1...2 {
    let bitmap = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: width * scale, pixelsHigh: height * scale,
                                  bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                  colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    bitmap.size = NSSize(width: width, height: height)
    NSGraphicsContext.saveGraphicsState()
    let context = NSGraphicsContext(bitmapImageRep: bitmap)!
    NSGraphicsContext.current = context
    draw()
    NSGraphicsContext.restoreGraphicsState()
    let file = scale == 1 ? "install.png" : "install@2x.png"
    try bitmap.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: file))
}
