using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;

public static class Artwork {
    static Color RGB(int n, int alpha=255) { return Color.FromArgb(alpha,(n>>16)&255,(n>>8)&255,n&255); }
    static void Label(Graphics g,string s,float x,float y,float size,int colour,bool bold=false) {
        using (var f=new Font("Verdana",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel))
        using (var b=new SolidBrush(RGB(colour))) g.DrawString(s,f,b,x,y,StringFormat.GenericTypographic);
    }
    static void Marker(Graphics g,float x,float y,float r,float width) {
        using(var fill=new SolidBrush(RGB(0x1c171b)))
        using(var pen=new Pen(RGB(0xd23e90),width)){
            g.FillEllipse(fill,x-r,y-r,2*r,2*r);g.DrawEllipse(pen,x-r,y-r,2*r,2*r);
        }
    }
    static void Knob(Graphics g,float x,float y,float r,float angle) {
        using(var p=new Pen(RGB(0x1c171b),2.65f)) {
            p.StartCap=p.EndCap=LineCap.Round;
            g.DrawArc(p,x-r,y-r,2*r,2*r,135,270);
            p.Color=RGB(0xcf408e);
            g.DrawArc(p,x-r,y-r,2*r,2*r,135,angle-135);
            p.Color=RGB(0x1c171b);p.Width=2.1f;
            double a=angle*Math.PI/180;
            g.DrawLine(p,x,y,x+(r+1)*(float)Math.Cos(a),y+(r+1)*(float)Math.Sin(a));
        }
    }
    static void Panel(Graphics g) {
        using(var bg=new LinearGradientBrush(new Point(-1,-1),new Point(165,315),RGB(0x251e24),RGB(0x402c39)))
            g.FillRectangle(bg,0,0,164,314);
        Label(g,"nErosion",14,23,24,0xffffff,true);
        Label(g,"by ny1u",16,55,11,0xf5c1de);
        using(var bg=new SolidBrush(RGB(0x1c171b)))g.FillRectangle(bg,0,91,164,101);
        using(var p=new Pen(RGB(0x483742),.7f))
            for(int i=0;i<3;i++)g.DrawLine(p,24+i*58,91,24+i*58,192);
        for(int i=0;i<41;i++){
            int x=1+i*4;
            double a=Math.Exp(-Math.Pow((x-89)/28.0,2));
            double h=8+Math.Sin(x*.18)*4+a*58+16*Math.Exp(-Math.Pow((x-141)/15.0,2));
            for(int j=0;j<h/4;++j)
                using(var brush=new SolidBrush(RGB(0xe354a0,(int)(60+154*a))))
                    g.FillEllipse(brush,x,188-j*4,1.65f,1.65f);
        }
        Marker(g,90,123,9,3);
        Knob(g,33,229,13,258);Knob(g,82,229,19,270);Knob(g,131,229,13,187);
        using(var pen=new Pen(RGB(0x695060),.6f))g.DrawLine(pen,16,268,148,268);
        Label(g,"VST3",16,282,10,0xf292c5,true);
        Label(g,"Windows x64",68,282,10,0xf2e5ec);
    }
    static void Icon(Graphics g){
        using(var bg=new SolidBrush(RGB(0x251d23)))
        using(var path=new GraphicsPath()){
            for(int i=0;i<4;i++)path.AddArc(i==0||i==3?0:42,i<2?0:42,22,22,180+90*i,90);
            path.CloseFigure();g.FillPath(bg,path);
        }
        for(int i=-4;i<=4;i++)for(int j=0;j<7-Math.Abs(i);j++)
            using(var b=new SolidBrush(RGB(0xeb589f,233-35*Math.Abs(i))))g.FillEllipse(b,30+i*5,53-j*5,3.3f,3.3f);
        Marker(g,32,22,12,4.4f);
    }
    static byte[] Render(int w,int h,bool panel){
        using(var bmp=new Bitmap(w,h,PixelFormat.Format32bppArgb))
        using(var g=Graphics.FromImage(bmp))
        using(var stream=new MemoryStream()){
            g.SmoothingMode=SmoothingMode.AntiAlias;g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
            g.ScaleTransform(w/(panel?164f:64f),h/(panel?314f:64f));
            if(panel)Panel(g);else Icon(g);
            bmp.Save(stream,ImageFormat.Png);return stream.ToArray();
        }
    }
    public static void Main(string[] args){
        string dir=args[0];
        File.WriteAllBytes(Path.Combine(dir,"panel.png"),Render(492,942,true));
        File.WriteAllBytes(Path.Combine(dir,"mark.png"),Render(192,192,false));
        int[] sizes={16,24,32,48,64,128,256};
        using(var wr=new BinaryWriter(File.Create(Path.Combine(dir,"nErosion.ico")))){
            wr.Write((short)0);wr.Write((short)1);wr.Write((short)sizes.Length);
            int off=6+sizes.Length*16;
            var data=new byte[sizes.Length][];
            for(int i=0;i<sizes.Length;i++){
                int n=sizes[i];data[i]=Render(n,n,false);
                wr.Write((byte)n);wr.Write((byte)n);wr.Write((short)0);wr.Write((short)1);wr.Write((short)32);
                wr.Write(data[i].Length);wr.Write(off);off+=data[i].Length;
            }
            foreach(var bytes in data)wr.Write(bytes);
        }
    }
}


