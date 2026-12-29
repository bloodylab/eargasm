#!/usr/bin/env swift
// Run against original, unscaled --capture --controls screenshots in the Blood theme.
// swift scripts/check-controls.swift [--frame-controls] [--scale 1|2] window.png [more.png ...]
import Foundation
import CoreGraphics
import ImageIO

struct Button {
    let name: String
    let x, y, width: Int
    init(_ name: String, _ x: Int, _ y: Int, _ width: Int) {
        self.name = name
        self.x = x
        self.y = y
        self.width = width
    }
}

func buttons(_ width: Int, _ top: Int) -> [Button] {
    let right = width - 28
    var x = right - 543
    var result = [Button]()
    for (name, w) in [("Sound",114), ("Appearance",160), ("General",123), ("Desktop",131)] {
        result.append(Button(name, x, 81, w))
        x += w + 4
    }
    result.append(Button("Stop at…", right - 215, 136 + 4 + 2 * 42 + 1, 148))
    result.append(Button("Add music", right - 134, top, 134))
    return result
}

struct Screenshot {
    let width, height, scale: Int
    let rgba: [UInt8]

    init?(_ path: String, scale: Int) {
        let url = URL(fileURLWithPath: path) as CFURL
        guard let source = CGImageSourceCreateWithURL(url, nil),
              let image = CGImageSourceCreateImageAtIndex(source, 0, nil),
              image.width >= 840 * scale, image.height >= 590 * scale,
              let space = CGColorSpace(name: CGColorSpace.sRGB),
              let context = CGContext(data: nil, width: image.width, height: image.height,
                    bitsPerComponent: 8, bytesPerRow: image.width * 4, space: space,
                    bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue),
              let data = context.data else { return nil }
        width = image.width
        height = image.height
        self.scale = scale
        context.draw(image, in: CGRect(x: 0, y: 0, width: width, height: height))
        rgba = Array(UnsafeBufferPointer(start: data.assumingMemoryBound(to: UInt8.self), count: width * height * 4))
    }

    // Estimate sharpness from real glyphs, using the strongest horizontal
    // green-channel edge on each scanline of the white demo title. At 2x
    // scale a magnified 52px bitmap cannot reach this contrast in one pixel.
    func sharpTitle(_ x: Int, _ y: Int, _ w: Int, _ h: Int) -> Bool {
        guard scale == 2 else { return true }
        guard x >= 0, y >= 0, w > 0, h > 0, (x+w)*scale < width,
              (y+h)*scale <= height else { return false }
        var edges = [Int]()
        for row in y*scale..<(y+h)*scale {
            var edge = 0
            for col in x*scale..<(x+w)*scale {
                let i = (row * width + col) * 4 + 1
                edge = max(edge,abs(Int(rgba[i]) - Int(rgba[i+4])))
            }
            edges.append(edge)
        }
        let median = edges.sorted()[edges.count / 2]
        print(median >= 160 ? "Sharp title" : "FAIL blurry title", median)
        return median >= 160
    }

    // Compact tabs and shortcut caps have different fills. Check each label
    // inside its actual hit area instead of assuming an average character width.
    // Keep specular pixels on a rounded bezel out of the measured ink.
    // Test the pixel center against a capsule inset by two logical points.
    func insideLens(_ px: Int, _ py: Int, _ x: Int, _ y: Int, _ w: Int, _ h: Int) -> Bool {
        let r = h*scale
        let dx = max(0,abs(2*px+1-(2*x+w)*scale)-(w-h)*scale)
        let dy = 2*py+1-(2*y+h)*scale
        return dx*dx+dy*dy <= (r-4*scale)*(r-4*scale)
    }

    // Only WindowServer captures include the real AppKit traffic lights.
    func checkLights() -> Bool {
        let centers = width/scale < 1050 ? [23,43,63] : [30,53,76]
        // AppKit turns all three buttons gray if the window loses focus.
        // Require a neutral fill at every center before using its silhouette.
        let inactive = centers.allSatisfy { cx in
            let i = (28*scale*width+cx*scale)*4
            let rgb = rgba[i...i+2].map(Int.init)
            return rgb.min()! >= 50 && rgb.max()! - rgb.min()! < 24
        }
        var ok = true
        for (index,cx) in centers.enumerated() {
            var xs = [Int](), ys = [Int]()
            for py in 13*scale..<43*scale {
                for px in (cx-10)*scale..<(cx+10)*scale {
                    let i = (py*width+px)*4
                    let (r,g,b) = (Int(rgba[i]),Int(rgba[i+1]),Int(rgba[i+2]))
                    let matches = [r>170 && g<145 && b<160, r>165 && g>125 && b<115, g>110 && g-r>45 && g-b>45]
                    let neutral = py >= 18*scale && py < 38*scale && g >= 50 && max(r,g,b) - min(r,g,b) < 24
                    if inactive ? neutral : matches[index] { xs.append(px); ys.append(py) }
                }
            }
            // The inactive gray button and nearby glass rim have similar
            // colors. Measure the central cross-section of the disk, away
            // from the disconnected arc at the top corner of the sidebar.
            if inactive {
                let pixels = Array(zip(xs,ys))
                xs = pixels.filter { abs($0.1-28*scale) < 2*scale }.map { $0.0 }
                ys = pixels.filter { abs($0.0-cx*scale) < 2*scale }.map { $0.1 }
            }
            guard let l = xs.min(), let r = xs.max(), let t = ys.min(), let b = ys.max() else {
                print("FAIL missing native button",index)
                return false
            }
            let dx = Double(l+r+1-2*cx*scale)/Double(2*scale)
            let dy = Double(t+b+1-56*scale)/Double(2*scale)
            let aligned = abs(dx)<=1 && abs(dy)<=1 && r-l+1>=11*scale && b-t+1>=11*scale && r-l+1<=17*scale && b-t+1<=17*scale
            print(aligned ? "PASS" : "FAIL","native button",index,"offset",dx,dy)
            ok = ok && aligned
        }
        return ok
    }

    // The top rows show the same interval as the bottom rows with hover on.
    // Integrate coverage at the centerline, including partially covered pixels.
    func progressMotion() -> Bool {
        guard width >= 1240*scale, height >= 740*scale else { return false }
        for mode in 0..<3 {
            let origin = 68 + 384*mode + 168
            var played = [Double](), remaining = [Double](), knob = [Double]()
            for frame in 0..<16 {
                let row = (64 + frame*20)*scale
                var red = 0.0, rail = 0.0, thumb = 0.0, weight = 0.0
                for x in (origin-6)*scale..<(origin+11)*scale {
                    let i = (row*width+x)*4
                    let r = Double(rgba[i]), g = Double(rgba[i+1]), b = Double(rgba[i+2])
                    red += max(0,r-b)/168
                    if x >= (origin+4)*scale { rail += g/66 }
                    let white = max(0, Double(rgba[i+352*scale*width*4+1])-66)
                    weight += white
                    thumb += white*Double(x)
                }
                guard weight > 0 else { return false }
                played.append(red/Double(scale))
                remaining.append(-rail/Double(scale))
                knob.append(thumb/weight/Double(scale))
            }
            for (name, values) in [("tip",played),("rail",remaining),("handle",knob)] {
                let travel = values[15]-values[0]
                let steps = zip(values.dropFirst(),values).map { $0-$1 }
                print("Progress",mode,name,"travel",travel,"step range",steps.min()!,steps.max()!)
                if !(1.25...1.70).contains(travel) || steps.contains(where: { $0 <= 0.01 || $0 > 0.20 }) { return false }
            }
        }
        return true
    }

    // Integrate glyph and glint coverage across the same samples as the
    // renderer. A missing shader must not silently pass as a static heart.
    func feedbackMotion() -> Bool {
        guard width >= 1150*scale else { return false }
        func energy(_ row: Int, _ frame: Int, outer: Bool = false) -> Int {
            let cx = (90 + 92*frame)*scale, cy = (110 + 128*row)*scale
            let radius = 40*scale
            var sum = 0
            for y in -radius..<radius {
                for x in -radius..<radius {
                    if outer && x*x + y*y < 25*25*scale*scale { continue }
                    let channel = rgba[((cy+y)*width+cx+x)*4]
                    sum += max(0,Int(channel)-30)
                }
            }
            return sum
        }
        // A 24-point circle with a centered cross. Sample well beyond the
        // glyph and away from the antialiased edge at both display scales.
        guard height >= 594*scale else { return false }
        for y in -13*scale..<13*scale {
            for x in -13*scale..<13*scale {
                let r = hypot(Double(x)+0.5,Double(y)+0.5)/Double(scale)
                let ink = rgba[((580*scale+y)*width+90*scale+x)*4]
                if (r <= 11 && ink < 15) || (r >= 12.8 && ink > 8) {
                    print("FAIL close hover radius",x,y,ink)
                    return false
                }
            }
        }
        let liked = energy(0,11), outline = energy(1,11)
        let reduced = (0..<12).map { energy(2,$0) }
        let press = energy(3,1), rest = energy(3,11)
        let glints = energy(0,5,outer:true)
        let valid = liked > 2*outline && energy(0,4) > liked*11/10 &&
            glints > 300 && energy(0,11,outer:true) == 0 &&
            abs(energy(0,0)-outline) < outline/12 && abs(energy(1,0)-liked) < liked/12 &&
            reduced.allSatisfy { abs($0-liked) < liked/100 } && press < rest*9/10
        print("Like, unlike, reduced motion and press",valid ? "OK" : "FAIL",
              "peak",energy(0,4),"rest",liked,"glints",glints)
        return valid
    }

    func checkGroups(_ screen: String, _ top: Int) -> Bool? {
        var count = 0, success = true
        func measure(_ name: String, _ x: Int, _ y: Int, _ w: Int, _ h: Int, _ bright: Bool = false, muted: Bool = false, dark: Bool = false) {
            var x0 = width, y0 = height, x1 = -1, y1 = -1
            guard x >= 0, y >= 0, (x + w)*scale <= width, (y + h)*scale <= height else {
                print("FAIL", name, "outside window")
                success = false
                return
            }
            for py in (y+2)*scale..<(y+h-2)*scale {
                for px in (x+2)*scale..<(x+w-2)*scale {
                    let i = (py * width + px) * 4
                    if !insideLens(px,py,x,y,w,h) { continue }
                    guard dark ? rgba[i] < 95 : bright ? rgba[i+1] > 155 : rgba[i] > (muted ? 115 : 155) else { continue }
                    x0 = min(x0,px)
                    x1 = max(x1,px)
                    y0 = min(y0,py)
                    y1 = max(y1,py)
                }
            }
            let dx = Double(x0 + x1 + 1 - (2*x+w)*scale) / Double(2*scale)
            let dy = Double(y0 + y1 + 1 - (2*y+h)*scale) / Double(2*scale)
            if x1 < 0 || abs(dx) > 1.5 || abs(dy) > 1.25 {
                print("FAIL",name,dx,dy)
                success = false
            }
            count += 1
        }
        let native = screen.hasPrefix("native-")
        if screen.hasPrefix("native-drag-") {
            // A stretched previous frame can still have plausible edge
            // insets. Check the diameter and position of the Play disk.
            let logical = width / scale
            let left = logical < 1050 ? 102 : 220
            let right = logical - (logical < 1140 ? 236 : 280) - 28
            let cx = (left+right)/2 * scale, cy = height-68*scale
            // Ignore the smaller red queue icon if it enters the scan
            // during a failed resize. Find the disk by column coverage.
            var minX = width, minY = height, maxX = -1, maxY = -1
            var ink = [Int](repeating:0,count:width)
            for y in cy-31*scale..<cy+31*scale {
                for x in cx-95*scale..<cx+95*scale {
                    let i = (y*width+x)*4
                    guard rgba[i] > 200 && rgba[i+1] < 125 && rgba[i+2] < 170 else { continue }
                    ink[x] += 1
                    minY = min(minY,y)
                    maxY = max(maxY,y)
                }
            }
            guard let seed = ink.indices.max(by: { ink[$0] < ink[$1] }), ink[seed] > 0 else {
                print("FAIL missing Play disk during live resize")
                return false
            }
            minX = seed
            maxX = seed
            while minX > 0 && ink[minX-1] > 0 { minX -= 1 }
            while maxX+1 < width && ink[maxX+1] > 0 { maxX += 1 }
            let w = maxX-minX+1, h = maxY-minY+1
            print("Play disk in display pixels",w,h)
            if abs(w-h)>1 || abs(w-42*scale)>1 || abs(h-42*scale)>1 ||
                abs(minX+maxX+1-2*cx)>2 || abs(minY+maxY+1-2*cy)>2 { return false }
        }
        if native && !screen.hasPrefix("native-space-") && !checkLights() { return false }
        let window = width / scale
        let x = window < 1050 ? 102 : 220
        let w = window - x - 28 - (window < 1140 ? 236 : 280)
        if screen == "daylight" {
            measure("Add music",x+w-134,top,134,40,dark:true)
            return success
        }
        // The last glass pixel of both sidebars and the center player
        // must land on the same scanline, including at the minimum size.
        if native || ["home","discover-small","notice","empty"].contains(screen) {
            let baseline = height - 8*scale
            let columns = [(x-24)/2, x+140, window-120]
            let deltas = columns.map { column in
                let outside = 4*(baseline*width + column*scale)
                return Int(rgba[outside - width*4]) - Int(rgba[outside])
            }
            if deltas.contains(where: { $0 < 16 }) {
                print("FAIL bottom glass edges",baseline,deltas)
                return false
            }
        }
        if native || ["home","liked","discover-small","notice","search"].contains(screen) {
            // Compare the upper edges themselves, independently of label alignment.
            // Sample the flat part of each lens, outside the rounded corners.
            let samples = [(x-24)/2, x+85, x+w-67, (x+w+20+window-8)/2]
            let edges = samples.map { column in
                let i = column*scale*4
                let base = Int(rgba[(top-5)*scale*width*4+i])
                return ((top-4)*scale..<(top+7)*scale).first { y in
                    Int(rgba[y*width*4+i]) - base > 14
                } ?? -1
            }
            print("Top edges in display pixels",edges)
            if !edges.allSatisfy({ abs($0 - top*scale) <= 1 }) ||
                (edges.max()! - edges.min()!) > 1 { return false }
            func center(_ name: String, _ left: Int, _ right: Int, _ cy: Int) {
                var lo = height, hi = -1
                for py in (cy-14)*scale..<(cy+14)*scale {
                    for px in left*scale..<right*scale {
                        if rgba[(py*width+px)*4] > 130 {
                            lo = min(lo,py)
                            hi = max(hi,py)
                        }
                    }
                }
                let delta = Double(lo+hi+1-2*cy*scale)/Double(2*scale)
                if hi < 0 || abs(delta) > 1 {
                    print("FAIL vertical alignment",name,cy,delta)
                    success = false
                }
                count += 1
            }
            let panel = x+w+20
            center("search symbol",x+60,x+86,top+20)
            center("search text",x+90,x+218,top+20)
            center("toolbar button",x+w-118,x+w-14,top+20)
            center("panel heading",panel+14,panel+120,top+20)
            measure("Panel close",window-40,top+8,24,24,muted:true)
            if screen != "notice" {
                center("queue count",panel+14,panel+122,top+52)
                center("queue clear",window-74,window-18,top+52)
            }
            if native { return success }
            for cy in [top+60,top+100,top+140,234,274,314,height/scale-36] {
                center("icon",23,54,cy)
                if window >= 1050 { center("label",55,180,cy) }
            }
            if screen == "home" { center("Create a playlist",22,178,392) }
        }
        // The US toolbar flag and the first three countries contain both
        // bright white and saturated ink. Letter fallbacks cannot pass.
        func flag(_ cx: Int, _ cy: Int) {
            var white = 0, color = 0
            for y in (cy-8)*scale..<(cy+8)*scale {
                for col in (cx-11)*scale..<(cx+11)*scale {
                    let i = (y*width+col)*4
                    let r = Int(rgba[i]), g = Int(rgba[i+1]), b = Int(rgba[i+2])
                    if min(r,g,b) > 205 { white += 1 }
                    if max(r,g,b)-min(r,g,b) > 65 { color += 1 }
                }
            }
            if white < 8*scale*scale || color < 100*scale*scale {
                print("FAIL color flag",cx,cy,white,color)
                success = false
            }
            count += 1
        }
        if ["empty","keys","calibration","colors","sources","sources-off","themes","outputs","library","episodes","tracks","search"].contains(screen) {
            measure("Back",x,top,40,40,muted:true)
        }
        if ["stage","record","record-queue","record-lyrics","tide"].contains(screen) {
            measure("Stage Back",window/2-198,top,40,40,true)
            if !success { return false }
        }
        switch screen {
        case "feedback": return feedbackMotion()
        case "progress": return progressMotion()
        case "liked": break
        case "colors":
            // Sample inside the gradients, away from handles and antialiased edges.
            // A blank field still leaves Cancel and Apply perfectly centered.
            let field = x+27, span = window-28-x-14-300
            func pixel(_ column: Int, _ row: Int) -> [Int] {
                let start = (row*width+column)*scale*4
                return rgba[start..<(start+3)].map(Int.init)
            }
            let white = pixel(field+16,183), black = pixel(field+16,369)
            let green = pixel(field+span/3,433), blue = pixel(field+2*span/3,433)
            guard white.allSatisfy({ $0 > 210 }), black.allSatisfy({ $0 < 40 }),
                  green[1] > 220, max(green[0],green[2]) < 40,
                  blue[2] > 220, max(blue[0],blue[1]) < 40 else {
                print("FAIL accent gradients",white,black,green,blue)
                return false
            }
            measure("Cancel",window-35-256,413,114,40)
            measure("Apply",window-35-130,413,114,40,dark:true)
        case "themes":
            let span = window-28-x-14
            for i in 0..<7 {
                let col = i%4
                let left = x+19+col*(span-12)/4
                let right = i == 6 ? window-47 : x+7+(col+1)*(span-12)/4
                let inset = i == 6 ? 40 : 0
                measure("theme \(i)",left+inset,254+(i/4)*158,right-left-2*inset,43)
            }
        case "sources", "sources-off":
            measure("source",window-35-136,223,112,36,muted:true)
            measure("Add folder",window-35-136,364,112,36,muted:true)
        case "updates":
            measure("Check for Updates",x+19,283,172,38,muted:true)
            measure("Install & Restart",x+203,283,164,38,muted:true)
        case "connections":
            measure("Accounts",x+19,358,128,34,muted: true)
            measure("Server playlists",x+155,358,168,34,muted: true)
        case "accounts":
            let left = (window-560)/2, y = (height/scale-440)/2
            measure("Accounts close",left+518,y+18,24,24,muted:true)
            for i in 0..<4 {
                let a = 510*i/4, b = 510*(i+1)/4
                measure("Provider \(i)",left+27+a,y+59,b-a-4,36,muted: true)
            }
            measure("Session",left+24,y+282,167,38)
            measure("Storage",left+201,y+282,335,38,muted: true)
            measure("Done",left+294,y+378,100,40)
            measure("Use",left+404,y+378,132,40,true)
        case "server-lists":
            let left = (window-680)/2+22, y = (height/scale-min(520,height/scale-80))/2+20
            measure("Jellyfin",left,y,104,34)
            measure("OpenSubsonic",left+112,y,144,34,muted: true)
            measure("Playlists close",left+609,y+5,24,24,muted:true)
            measure("Append",left+484,y+48,152,34,muted: true)
            for i in 0..<3 {
                measure("Play",left+480,y+92+i*42,70,34,muted: true)
                measure("Queue",left+556,y+92+i*42,80,34,muted: true)
            }
        case "new-playlist", "rename-playlist", "delete-playlist", "schedule", "proxy", "save-preset":
            let left = (window-456)/2, y = (height/scale-218)/2
            let light = screen == "schedule" || screen == "proxy"
            measure("Cancel",left+194,y+154,100,40,dark:light)
            measure("Confirm",left+304,y+154,128,40,true)
        case "smart":
            let left = (window-620)/2+24, top = (height/scale-482)/2
            measure("Smart close",left+552,top+20,24,24,muted:true)
            for (row,n) in [2,6,5,5,5,5].enumerated() {
                for col in 0..<n {
                    let a = 450*col/n, b = 450*(col+1)/n
                    measure("smart \(row)-\(col)",left+123+a,top+149+44*row,b-a-4,30,muted: true)
                }
            }
            measure("Clear filters",left,top+422,116,36)
            measure("Cancel",left+342,top+422,98,36)
            measure("Save",left+452,top+420,120,40,true)
        case "shimmer", "shimmer-late", "shimmer-still", "shimmer-light":
            let light = screen == "shimmer-light"
            func contrast(_ column: Int, _ y: Int, _ base: Int) -> Int {
                let col = column*scale
                let a = Int(rgba[(y*scale*width+col)*4+1])
                let b = Int(rgba[(base*scale*width+col)*4+1])
                return light ? b-a : a-b
            }
            // Both strokes must remain visible and keep the loaded 62pt row pitch.
            for row in 0..<4 {
                let top = 208+62*row
                for dy in [19,41] {
                    let delta = contrast(x+74,top+dy,top+30)
                    if delta < 12 { print("FAIL skeleton row",row,dy,delta); return false }
                }
            }
            let crest = contrast(x+163,227,238)
            let tail = contrast(x+74,227,238)
            print("Skeleton contrast",crest,tail)
            if screen == "shimmer" && crest < 32 { return false }
            if screen == "shimmer-late" && crest >= 30 { return false }
            if screen == "shimmer-still" && abs(crest-tail) > 3 { return false }
            if light && contrast(x+w+60,98,117) < 12 { return false }
            return true
        case "notice", "notice-light":
            // Measure actual ink, including the leading symbol. The two
            // fixtures deliberately exercise very different message lengths.
            let light = screen == "notice-light"
            let cx = x + w/2, cy = height/scale - 136
            let half = light ? 186 : 66
            var xs = [Int](), ys = [Int]()
            for py in (cy-10)*scale..<(cy+10)*scale {
                for px in (cx-half)*scale..<(cx+half)*scale {
                    let green = rgba[(py*width+px)*4+1]
                    if light ? green < 120 : green > 115 {
                        xs.append(px)
                        ys.append(py)
                    }
                }
            }
            guard let l = xs.min(), let r = xs.max(), let t = ys.min(), let b = ys.max() else {
                print("FAIL missing notice")
                return false
            }
            let dx = Double(l+r+1-2*cx*scale)/Double(2*scale)
            let dy = Double(t+b+1-2*cy*scale)/Double(2*scale)
            print("Notice center offset",dx,dy)
            return success && abs(dx) <= 2 && abs(dy) <= 1 && r-l > (2*half-24)*scale

        case "menu":
            let left = window / 2 - 180
            let cy = (height/scale - 500)/2 + 500 - 24
            measure("Track close",left+314,cy-454,24,24,muted:true)
            for side in 0..<2 {
                let start = (left + (side == 0 ? 14 : 192)) * scale
                let end = (left + (side == 0 ? 187 : 350)) * scale
                var lo = width, hi = -1, upper = height, lower = -1
                for py in (cy-13)*scale..<(cy+13)*scale {
                    for px in start..<end where rgba[(py*width+px)*4] > 125 {
                        lo = min(lo,px)
                        hi = max(hi,px)
                        upper = min(upper,py)
                        lower = max(lower,py)
                    }
                }
                let inset = side == 0 ? lo-left*scale : (left+360)*scale-hi-1
                let delta = Double(upper+lower+1-2*cy*scale)/Double(2*scale)
                print("Menu footer inset",Double(inset)/Double(scale),"center offset",delta)
                if hi < 0 || abs(inset-24*scale) > 2*scale || abs(delta) > 1 { success = false }
                count += 1
            }
        case "empty":
            let heroHeight = (height/scale < 700 ? 315 : 366)-108
            measure("Music sources",x+w/2-86,78+heroHeight/2+25,172,40)
        case "keys":
            measure("Reset",window-28-255,81,96,40)
            let step = min(45,(height/scale-268)/9)
            for i in 0..<18 {
                measure("key \(i)",window-28-292+147*(i%2),164+(i/2)*step,139,step-8)
            }
        case "discover", "discover-small":
            let strip = min(w,620)
            let left = x+(w-strip)/2+5
            for i in 0..<7 {
                let start = (strip-10)*i/7
                measure("mood \(i)",left+start,123,(strip-10)*(i+1)/7-start,34)
            }
            var end = x+w
            for width in (w < 590 ? [144,99,89] : [174,118,111]) {
                end -= width
                measure("browse \(end)",end,77,width,34)
            }
        case "library":
            let span = min(596,w) - 2
            for i in 0..<5 { measure("library \(i)",x+3+i*span/5,83,(i+1)*span/5-i*span/5-4,40) }
        case "search":
            let span = w - 2
            for i in 0..<5 { measure("source \(i)",x+3+i*span/5,76,(i+1)*span/5-i*span/5-4,34) }
            measure("Subscriptions",x+w-112,121,108,32)
            flag(x+268,137)
        case "markets":
            let visible = min(13,(height/scale-194)/38)
            let top = (height/scale-146-visible*38)/2+106
            measure("Country close",(window-456)/2+416,top-90,24,24,muted:true)
            for i in 0..<3 { flag((window-456)/2+39,top+19+i*38) }
        case "stats":
            for i in 0..<3 { measure("span \(i)",x+w-158+54*i,84,50,32) }
        case "podcasts":
            measure("Subscribe",x+w-186,222,106,32)
            measure("Unsubscribe",x+w-186,284,106,32)
            for i in 0..<2 { measure("Open \(i)",x+w-74,222+62*i,70,32) }
        case "tracks":
            measure("Play matches",x+w-208,163,128,32)
            measure("Open collection",x+w-74,163,70,32)
            for i in 0..<3 {
                measure("Play local \(i)",x+w-250,222+62*i,94,32)
                measure("Queue song \(i)",x+w-150,222+62*i,70,32)
                measure("Open song \(i)",x+w-74,222+62*i,70,32)
            }
        case "episodes":
            measure("Open show",x+w-112,163,108,32)
            measure("Open episode",x+w-120,222,116,32)
            measure("Play",x+w-186,284,54,32)
            measure("Queue",x+w-128,284,62,32)
            measure("Open",x+w-62,284,58,32)
            measure("Play local",x+w-232,346,94,32)
            measure("Queue local",x+w-134,346,62,32)
            measure("Open local",x+w-68,346,64,32)
        case "calibration":
            measure("Reset all",window-28-124,150,108,32)
            measure("Next",window-28-148,423,132,40,true)
            let span = window-28-x-34
            for i in 0..<6 {
                let left = x+19+span*i/6
                let cell = span*(i+1)/6-span*i/6-4
                measure("band \(i)",left,197,cell,36,muted:true)
                measure("readout \(i)",left,244,cell,20,muted:true)
            }
        case "outputs":
            measure("Refresh",window-28-124,150,108,32)
        case "releases":
            measure("Prev",x+w-152,163,70,32)
            measure("Next",x+w-76,163,70,32)
        case "playlist":
            measure("Rename",x,84,108,40)
            measure("Smart rule",x+116,84,127,40)
        case "scene-picker", "visual-settings":
            let sheet = screen == "scene-picker"
            let left = sheet ? window-750 : x+19
            let origin = sheet ? top+110 : 185
            if sheet { measure("Scenes close",window-66,top+70,24,24,muted:true) }
            let span = sheet ? 708 : window-x-66
            for i in 0..<10 {
                let col = i%5
                let start = col*(span+8)/5
                let tile = (col+1)*(span+8)/5-start-8
                measure("Scene \(i)",left+start,origin+85*(i/5)+48,tile,27)
            }
        case "eq":
            // Wide desktop dock aligns with the settings edges. Measure
            // the center of the play disk and the second-row time labels.
            let mid = (220 + window - 28)/2, base = height/scale - 102
            let half = min(360,mid-220-347,(window-248)*183/1000)
            measure("Wide play",mid-25,base+9,50,50)
            measure("Elapsed time",mid-half-54,base+60,44,24)
            measure("Total time",mid+half+10,base+60,44,24,muted:true)
            let right = window-44
            measure("Flat",right-166,144,76,32,muted:true)
            measure("EQ enabled",right-82,144,82,32)
            measure("Compare",right-158,388,158,36,muted:true)
            measure("Save preset",right-128,432,128,36,muted:true)
        case "tide":
            // The perspective mesh adds a column of light in the valley.
            // A missing vertex program or an all-black frame must fail.
            guard window == 1240 && height/scale == 792 else { return false }
            func luminance(_ cx: Int) -> Int {
                var total = 0
                for y in 414*scale..<560*scale {
                    for x in (cx-24)*scale..<(cx+24)*scale {
                        total += Int(rgba[(y*width+x)*4+1])
                    }
                }
                return total/(146*48*scale*scale)
            }
            let center = luminance(620), bank = max(luminance(340),luminance(900))
            print("Tide reflection",center,"bank",bank)
            return center > bank+24
        case "record", "record-queue", "record-lyrics":
            // The 1240-point stage has a 242-point timeline at [600,842].
            // Compare actual red crest positions after half a second and
            // ensure the unplayed rail and reduced-motion baseline stay flat.
            guard window == 1240 && height/scale == 792 else { return false }
            let y = (height/scale - 46)*scale
            let x0 = 600*scale, x1 = 842*scale
            var crests = [Int]()
            var last = 0
            var lineEnd = 0
            for px in x0..<x1 {
                var high = false
                for py in (y-7*scale)..<(y+7*scale) {
                    let i = (py*width+px)*4
                    guard rgba[i] > 170 && Int(rgba[i]) - Int(rgba[i+1]) > 75 else { continue }
                    lineEnd = px
                    if py < y-2*scale { high = true }
                }
                if high {
                    if px-last > 4*scale { crests.append(px/scale-600) }
                    last = px
                }
            }
            print("ECG crest positions",crests,"stroke ends at",lineEnd/scale)
            guard (735...746).contains(lineEnd/scale) else { return false }
            if screen == "record-lyrics" { return crests.isEmpty }
            let first = 24
            guard crests.count == 2 else { return false }
            for (index,x) in crests.enumerated() where abs(x-first-index*72) > 4 { return false }
            return true

        case "stage":
            return sharpTitle(window/13,220,210,38)
        case "home":
            if !sharpTitle(x+28,164,235,42) { success = false }
            measure("Play",x+28,271,105,40,true)
            measure("Shuffle",x+144,271,114,40,true)
        default: return nil
        }
        if success { print("PASS", count, "centered controls") }
        return success
    }

    func check(_ b: Button) -> Bool {
        let s = Double(scale)
        let cx = b.x * scale + b.width * scale / 2
        let cy = (b.y + 20) * scale
        // Find the four transitions from the surrounding material into
        // the raised rim. A fixed page color cannot identify frosted glass.
        func edge(_ expected: Int, _ direction: Int, _ horizontal: Bool) -> Int {
            func green(_ p: Int) -> Int {
                let idx = horizontal ? cy*width+p : p*width+cx
                return Int(rgba[idx*4+1])
            }
            let start = expected - 2*scale*direction
            let outer = green(start)
            for i in 1...4*scale {
                let p = start + i*direction
                if green(p) > outer + 10 { return direction == 1 ? p : p+1 }
            }
            return -1
        }
        // Segments share one outer lens. Their individual bounds are the
        // clickable cells rather than four independent raised borders.
        let segment = b.y == 81
        let x0 = segment ? b.x*scale : edge(b.x*scale,1,true)
        let x1 = segment ? (b.x+b.width)*scale : edge((b.x+b.width)*scale,-1,true)
        let y0 = segment ? b.y*scale : edge(b.y*scale,1,false)
        let y1 = segment ? (b.y+40)*scale : edge((b.y+40)*scale,-1,false)
        guard min(x0,x1,y0,y1) >= 0 else {
            print("FAIL",b.name,"missing glass edge",x0,x1,y0,y1)
            return false
        }
        let edges = [x0 - b.x * scale, x1 - (b.x + b.width) * scale,
                     y0 - b.y * scale, y1 - (b.y + 40) * scale]
        let boxOK = edges.allSatisfy { abs($0) <= scale }
        // Threshold by green coverage relative to each pill's own background.
        // This rejects both pink fill and the antialias fringe on the lettering.
        let fill = ((y0 + 4 * scale) * width + cx) * 4
        let green = Int(rgba[fill + 1])
        let selected = Int(rgba[fill]) - green > (segment ? 23 : 100)
        guard selected == (b.name == "General") else {
            print("FAIL \(b.name) unexpected fill. Select General in the Blood theme.")
            return false
        }
        let cutoff = segment ? green + (160 - green) / 2 : green + (255 - green) * 2 / 5
        var ink = [(x: Int, y: Int)]()
        for x in (x0+4*scale)..<(x1-4*scale) {
            for y in (y0+4*scale)..<(y1-4*scale) where rgba[(y * width + x) * 4 + 1] > cutoff {
                if insideLens(x,y,b.x,b.y,b.width,40) { ink.append((x, y)) }
            }
        }
        let columns = Array(Set(ink.map(\.x))).sorted()
        guard let left = columns.first, let right = columns.last,
              let gap = zip(columns, columns.dropFirst()).filter({
                  (8 * scale ... 22 * scale).contains($0.0 + 1 - left) && $0.1 - $0.0 > 2 * scale
              }).max(by: { $0.1 - $0.0 < $1.1 - $1.0 }) else {
            print("FAIL \(b.name) missing separate icon and text")
            return false
        }
        // Pixel centers are half a device pixel inside each pixel's outer bounds.
        func dy(_ ys: [Int]) -> Double {
            Double(ys.min()! + ys.max()! + 1 - y0 - y1) / (2 * s)
        }
        let dx = Double(left + right + 1 - x0 - x1) / (2 * s)
        let group = dy(ink.map(\.y))
        let icon = dy(ink.filter { $0.x <= gap.0 }.map(\.y))
        let label = dy(ink.filter { $0.x >= gap.1 }.map(\.y))
        let ok = boxOK && abs(dx) <= 1.5 && [group, icon, label].allSatisfy { abs($0) <= 1.25 }
        let offsets = String(format: "group (%+.2f,%+.2f)  icon y %+.2f  label y %+.2f", dx, group, icon, label)
        print(ok ? "PASS" : "FAIL", b.name, offsets, boxOK ? "" : "unexpected button bounds")
        return ok
    }
}

var args = CommandLine.arguments.dropFirst()
var scale = 2
let top = args.first == "--frame-controls" ? 18 : 8
if top == 18 { args = args.dropFirst() }
if args.first == "--scale" {
    scale = Int(args.dropFirst().first ?? "") ?? 0
    args = args.dropFirst(2)
}
if args.isEmpty || ![1, 2].contains(scale) {
    print("Usage: swift scripts/check-controls.swift [--frame-controls] [--scale 1|2] window.png [more.png ...]")
    exit(2)
}
var failures = 0
for path in args {
    guard let shot = Screenshot(path, scale: scale) else {
        print("FAIL \(path) could not read full settings window at \(scale)x")
        failures += 1
        continue
    }
    print(path, "offsets in logical pixels")
    if let passed = shot.checkGroups(URL(fileURLWithPath:path).deletingPathExtension().lastPathComponent, top) {
        if !passed { failures += 1 }
        continue
    }
    for button in buttons(shot.width / scale, top) where !shot.check(button) { failures += 1 }
}
exit(failures == 0 ? 0 : 1)
