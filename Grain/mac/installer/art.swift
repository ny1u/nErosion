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
try draw("banner",360,103) {
    NSBezierPath(roundedRect:NSRect(x:0,y:0,width:360,height:103),xRadius:9,yRadius:9).addClip()
    NSGradient(starting:colour(0x211c20),ending:colour(0x402934))!.draw(in:NSRect(x:0,y:0,width:360,height:103),angle:0)
    for i in 0..<38 {
        let x=174+Double(i)*5
        let peak=exp(-pow((x-277)/27,2))
        let top=6+peak*58+sin(x/9)*4+cos(x/5)*3+exp(-pow((x-329)/16,2))*20
        for y in stride(from:3.0,through:top,by:5.0) {
            colour(0xe0519e,0.22+0.62*peak).setFill()
            NSBezierPath(ovalIn:NSRect(x:x,y:y,width:2.1,height:2.1)).fill()
        }
    }
    mark(275,67,10)
    label("nErosion",17,43,27,true,0xffffff)
    label("by ny1u",19,23,12,false,0xffc7e6)
}
try draw("corner",157,136) {
    for i in 0..<28 {
        let x=Double(i)*5
        let peak=exp(-pow((x-59)/28,2))
        for y in stride(from:44.0,through:49.0+peak*47+cos(x/6)*6,by:5.0) {
            colour(0xc43b87,(1-x/150)*0.68).setFill()
            NSBezierPath(ovalIn:NSRect(x:x,y:y,width:2,height:2)).fill()
        }
    }
    mark(60,94,9)
}
