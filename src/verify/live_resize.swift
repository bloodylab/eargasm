// Run only against the foreground disposable window in check-window-macos.
// Keep the mouse down through capture. Releasing it masks stale-frame bugs.
import AppKit
import CoreGraphics

enum Failure: Error { case noWindow, lostFocus, capture, geometry }
let pid = Int32(CommandLine.arguments[1])!

func window() throws -> (CGRect, Int) {
    guard NSWorkspace.shared.frontmostApplication?.processIdentifier == pid else { throw Failure.lostFocus }
    let windows = CGWindowListCopyWindowInfo(.optionOnScreenOnly,kCGNullWindowID) as? [[String:Any]] ?? []
    for item in windows {
        guard (item["kCGWindowOwnerPID"] as? Int32) == pid, (item["kCGWindowLayer"] as? Int) == 0,
              let id = item["kCGWindowNumber"] as? Int,
              let bounds = item["kCGWindowBounds"] as? [String:Any],
              let frame = CGRect(dictionaryRepresentation:bounds as CFDictionary),
              frame.width >= 840 && frame.height >= 590 else { continue }
        return (frame,id)
    }
    throw Failure.noWindow
}

func post(_ type: CGEventType, _ at: CGPoint) {
    CGEvent(mouseEventSource:nil,mouseType:type,mouseCursorPosition:at,mouseButton:.left)!.post(tap:.cghidEventTap)
}

func drag(_ name: String, _ edge: CGPoint, _ delta: CGPoint) throws {
    let (frame,id) = try window()
    let start = CGPoint(x:frame.minX+edge.x,y:frame.minY+edge.y)
    let windows = CGWindowListCopyWindowInfo(.optionOnScreenOnly,kCGNullWindowID) as? [[String:Any]] ?? []
    let hit = windows.first { item in
        guard (item["kCGWindowLayer"] as? Int) == 0,
              let bounds = item["kCGWindowBounds"] as? [String:Any],
              let rect = CGRect(dictionaryRepresentation:bounds as CFDictionary) else { return false }
        return rect.contains(start)
    }
    guard (hit?["kCGWindowNumber"] as? Int) == id else { throw Failure.lostFocus }
    post(.mouseMoved,start)
    usleep(65000)
    post(.leftMouseDown,start)
    defer { post(.leftMouseUp,start); usleep(90000) }
    for i in 1...8 {
        post(.leftMouseDragged,CGPoint(x:start.x+delta.x*CGFloat(i)/8,y:start.y+delta.y*CGFloat(i)/8))
        usleep(16000)
    }
    usleep(140000)
    let (resized,actual) = try window()
    let expected = CGRect(x:frame.minX+(edge.x<5 ? delta.x : 0),y:frame.minY+(edge.y<5 ? delta.y : 0),
                          width:max(840,frame.width+(edge.x<5 ? -delta.x : delta.x)),
                          height:max(590,frame.height+(edge.y<5 ? -delta.y : delta.y)))
    print(name,resized,"expected",expected)
    guard actual == id, resized == expected else { throw Failure.geometry }
    let capture = Process()
    capture.executableURL = URL(fileURLWithPath:"/usr/sbin/screencapture")
    capture.arguments = ["-xo","-l",String(id),"target/native-drag-"+name+".png"]
    try capture.run()
    capture.waitUntilExit()
    guard capture.terminationStatus == 0 else { throw Failure.capture }
    post(.leftMouseDragged,start)
    usleep(90000)
}

let prior = CGEvent(source:nil)!.location
defer { post(.mouseMoved,prior) }
do {
    try drag("right",CGPoint(x:898,y:325),CGPoint(x:272,y:0))
    try drag("corner",CGPoint(x:898,y:648),CGPoint(x:-115,y:-90))
    try drag("left",CGPoint(x:2,y:325),CGPoint(x:48,y:0))
    try drag("top",CGPoint(x:450,y:2),CGPoint(x:0,y:52))
} catch {
    post(.mouseMoved,prior)
    print("Live resize failed",error)
    exit(1)
}
