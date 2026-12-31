import SwiftUI
import AppKit

let side = 1024.0
let space = CGColorSpace(name: CGColorSpace.displayP3)!
func tone(_ hex: UInt32, _ alpha: Double = 1) -> CGColor { CGColor(colorSpace: space, components: [Double(hex >> 16 & 255) / 255, Double(hex >> 8 & 255) / 255, Double(hex & 255) / 255, alpha])! }
func blend(_ a: CGColor, _ b: CGColor) -> CGGradient { CGGradient(colorsSpace: space, colors: [a, b] as CFArray, locations: [0, 1])! }

func paint(_ px: Int) -> CGImage {
    let c = CGContext(data: nil, width: px, height: px, bitsPerComponent: 8, bytesPerRow: 0, space: space, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
    let small = px <= 64
    c.scaleBy(x: Double(px) / side, y: Double(px) / side)
    c.interpolationQuality = .high
    let plate = CGRect(x: 100, y: 100, width: 824, height: 824)
    let shape = RoundedRectangle(cornerRadius: 185.4, style: .continuous).path(in: plate).cgPath
    c.saveGState()
    c.setShadow(offset: CGSize(width: 0, height: -10 * Double(px) / side), blur: 24 * Double(px) / side, color: tone(0x000000, 0.35))
    c.addPath(shape); c.setFillColor(tone(0x14090D)); c.fillPath()
    c.restoreGState()
    c.saveGState()
    c.addPath(shape); c.clip()
    c.drawLinearGradient(blend(tone(0x3A0D18), tone(0x12070B)), start: CGPoint(x: 512, y: 924), end: CGPoint(x: 512, y: 100), options: [])
    c.drawRadialGradient(blend(tone(0xE0203C, 0.55), tone(0xE0203C, 0)), startCenter: CGPoint(x: 512, y: 512), startRadius: 150, endCenter: CGPoint(x: 512, y: 512), endRadius: 470, options: [])
    let mid = CGPoint(x: 512, y: 512)
    func ring(_ r: Double) -> CGRect { CGRect(x: mid.x - r, y: mid.y - r, width: r * 2, height: r * 2) }
    if !small {
        c.setStrokeColor(tone(0xFF8A98, 0.85)); c.setLineWidth(15); c.strokeEllipse(in: ring(342))
    }
    let r = small ? 318.0 : 262.0, rim = small ? 58.0 : 40.0
    c.saveGState()
    c.setShadow(offset: CGSize(width: 0, height: -8 * Double(px) / side), blur: 36 * Double(px) / side, color: tone(0x000000, 0.5))
    c.setFillColor(tone(0xFFFFFF)); c.fillEllipse(in: ring(r))
    c.restoreGState()
    c.saveGState()
    c.addEllipse(in: ring(r - rim)); c.clip()
    c.drawLinearGradient(blend(tone(0xFF3B54), tone(0xA80A24)), start: CGPoint(x: 512, y: 512 + r), end: CGPoint(x: 512, y: 512 - r), options: [])
    c.restoreGState()
    let k = small ? 1.22 : 1.0
    func p(_ x: Double, _ y: Double) -> CGPoint { CGPoint(x: 512 + x * k, y: 505 + y * k) }
    let drop = CGMutablePath()
    drop.move(to: p(0, 158))
    drop.addCurve(to: p(98, -34), control1: p(26, 96), control2: p(98, 36))
    drop.addCurve(to: p(0, -132), control1: p(98, -90), control2: p(54, -132))
    drop.addCurve(to: p(-98, -34), control1: p(-54, -132), control2: p(-98, -90))
    drop.addCurve(to: p(0, 158), control1: p(-98, 36), control2: p(-26, 96))
    drop.closeSubpath()
    c.addPath(drop); c.setFillColor(tone(0xFFFFFF)); c.fillPath()
    if !small {
        c.setStrokeColor(tone(0xE8485E)); c.setLineWidth(17); c.setLineCap(.round)
        c.addArc(center: p(0, -34), radius: 60, startAngle: .pi * 1.08, endAngle: .pi * 1.42, clockwise: false); c.strokePath()
    }
    c.restoreGState()
    return c.makeImage()!
}

func save(_ image: CGImage, _ path: String) { try! NSBitmapImageRep(cgImage: image).representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: path)) }
let set = CommandLine.arguments[1]
for s in [16, 32, 128, 256, 512] {
    save(paint(s), "\(set)/icon_\(s)x\(s).png")
    if s < 512 { save(paint(s * 2), "\(set)/icon_\(s)x\(s)@2x.png") }
}
