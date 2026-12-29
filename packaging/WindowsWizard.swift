// Run from the repository root to regenerate the 3x Inno Setup welcome panel.
import AppKit

let w = 606, h = 1158
let image = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: w, pixelsHigh: h, bitsPerSample: 8,
    samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: image)!
let ruby = NSColor(srgbRed: 1, green: 0.045, blue: 0.2, alpha: 1)
let blush = NSColor(srgbRed: 1, green: 0.66, blue: 0.68, alpha: 1)
let ink = NSColor(srgbRed: 0.052, green: 0.025, blue: 0.053, alpha: 1)
let rect = NSRect(x: 0, y: 0, width: w, height: h)
ink.setFill()
rect.fill()
for center in [NSPoint(x: 466,y: 34), NSPoint(x: 130,y: 875)] {
    NSGradient(starting: ruby.withAlphaComponent(0.26), ending: ruby.withAlphaComponent(0))!
        .draw(fromCenter: center, radius: 0, toCenter: center, radius: 534, options: [])
}
for i in 0...92 {
    let t = Double(i)/92
    let peak = exp(-pow((t - 0.68)*12,2))
    let path = NSBezierPath()
    path.move(to: NSPoint(x:-4,y: 285 - t*247))
    path.curve(to: NSPoint(x: 612, y: 420 - t*257),
        controlPoint1: NSPoint(x: 202,y: -282 + t*768),
        controlPoint2: NSPoint(x: 381,y: 578 - t*859))
    ruby.blended(withFraction: peak*0.82, of: blush)!.withAlphaComponent(0.32 + peak*0.64).setStroke()
    path.lineWidth = 1.15 + peak*0.9
    path.stroke()
}
let icon = NSImage(contentsOfFile: "packaging/Eargasm.png")!
NSGraphicsContext.current!.imageInterpolation = .high
icon.draw(in: NSRect(x:149,y:665,width:308,height:308))
let name = NSAttributedString(string:"Eargasm", attributes:[.foregroundColor:NSColor.white,
    .font:NSFont.systemFont(ofSize: 70,weight:.bold)])
name.draw(at: NSPoint(x:(606-name.size().width)/2,y:571))
NSGraphicsContext.current = nil
try image.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:"packaging/WindowsWizard.png"))
