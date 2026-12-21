import AppKit

let output = URL(fileURLWithPath: CommandLine.arguments[1])
func colour(_ code: Int, _ alpha: Double = 1) -> NSColor {
    NSColor(srgbRed: Double(code >> 16) / 255, green: Double((code >> 8) & 255) / 255,
            blue: Double(code & 255) / 255, alpha: alpha)
}
func draw(_ name: String, _ w: Int, _ h: Int, _ render: () -> Void) throws {
    let bitmap = NSBitmapImageRep(bitmapDataPlanes:nil, pixelsWide:w*2, pixelsHigh:h*2,
        bitsPerSample:8, samplesPerPixel:4, hasAlpha:true, isPlanar:false,
        colorSpaceName:.deviceRGB, bytesPerRow:0, bitsPerPixel:0)!
    bitmap.size = NSSize(width:w,height:h)
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: bitmap)
    render()
    NSGraphicsContext.restoreGraphicsState()
    try bitmap.representation(using:.png,properties:[:])!.write(to:output.appendingPathComponent(name+".png"))
}
func mark(_ x:Double,_ y:Double,_ radius:Double) {
    let path = NSBezierPath(ovalIn:NSRect(x:x-radius,y:y-radius,width:2*radius,height:2*radius))
    colour(0x1c171b).setFill(); path.fill()
    colour(0xc43b87).setStroke();path.lineWidth=3;path.stroke()
}
func label(_ str:String,_ px:Double,_ py:Double,_ sz:Double,_ bold:Bool,_ tint:Int) {
    (str as NSString).draw(at:NSPoint(x:px,y:py), withAttributes:[
        .font:NSFont(name:bold ? "Verdana-Bold" : "Verdana",size:sz)!,
        .foregroundColor:colour(tint)])
}
try draw("corner",177,208) {
    NSBezierPath(roundedRect:NSRect(x:15,y:55,width:150,height:145),xRadius:9,yRadius:9).addClip()
    NSGradient(starting:colour(0x30292f),ending:colour(0x42313c))!.draw(in:NSRect(x:15,y:55,width:150,height:145),angle:63)
    label("nErosion",26,171,15,true,0xffffff)
    label("by ny1u",115,174,9,false,0xffc7e6)
    colour(0x1c171b).setFill()
    NSBezierPath(roundedRect:NSRect(x:22,y:107,width:136,height:55),xRadius:4,yRadius:4).fill()
    colour(0x4d3b47).setFill()
    for x in [49.0,92.0,135.0] {NSRect(x:x,y:107,width:1,height:55).fill()}
    for i in 0..<32 {
        let x=26+Double(i)*4
        let peak=exp(-pow((x-86)/19,2))
        let top=112+peak*32+sin(x/7)*4+exp(-pow((x-124)/12,2))*13
        for y in stride(from:110.0,through:top,by:4.0) {
            colour(0xe0519e,0.28+0.65*peak).setFill()
            NSBezierPath(ovalIn:NSRect(x:x,y:y,width:1.75,height:1.75)).fill()
        }
    }
    mark(87,141,7)
    for (x,r,a) in [(47.0,12.0,108.0),(90.0,16.0,78.0),(133.0,12.0,163.0)] {
        for end in [-45.0,a] {
            let path=NSBezierPath()
            path.appendArc(withCenter:NSPoint(x:x,y:81),radius:r,startAngle:225,endAngle:end,clockwise:true)
            path.lineWidth=2.2
            path.lineCapStyle = .round
            colour(end==a ? 0xd04392 : 0x1c171b).setStroke()
            path.stroke()
        }
        let line=NSBezierPath()
        line.move(to:NSPoint(x:x,y:81))
        line.line(to:NSPoint(x:x+(r+1)*cos(a*Double.pi/180),y:81+(r+1)*sin(a*Double.pi/180)))
        colour(0x1c171b).setStroke();line.lineWidth=2.2;line.stroke()
    }
}
