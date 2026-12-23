using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public class HeroPaletteGen {
 static double clamp(double x,double lo,double hi){return Math.Max(lo,Math.Min(hi,x));}
 static double circular(double a,double b){double d=Math.Abs(a-b);return Math.Min(d,1-d);}
 static double unit(double x){return x-Math.Floor(x);}
 public static void Make(string source,string output,double red,double yellow,double blue) {
 using(Bitmap raw=new Bitmap(source))using(Bitmap img=new Bitmap(raw.Width,raw.Height,PixelFormat.Format32bppArgb)){
 using(Graphics g=Graphics.FromImage(img)){g.DrawImageUnscaled(raw,0,0);}
 var rect=new Rectangle(0,0,img.Width,img.Height);
 var dat=img.LockBits(rect,ImageLockMode.ReadWrite,PixelFormat.Format32bppArgb);
 byte[] bytes=new byte[Math.Abs(dat.Stride)*img.Height]; Marshal.Copy(dat.Scan0,bytes,0,bytes.Length);
 for(int i=0;i<bytes.Length;i+=4){
 double b=bytes[i]/255.0,g=bytes[i+1]/255.0,r=bytes[i+2]/255.0;
 double v=Math.Max(r,Math.Max(g,b)),m=Math.Min(r,Math.Min(g,b)),d=v-m;
 if(v<.24||d<.075) continue;
 double s=d/v,h=0;
 if(v==r)h=(g-b)/d/6;else if(v==g)h=(2+(b-r)/d)/6;else h=(4+(r-g)/d)/6;h=unit(h);
 double dr=circular(h,.012),dy=circular(h,.116),db=circular(h,.60);
 double old=dr<=dy&&dr<=db?.012:dy<=db?.116:.60;
 double target=dr<=dy&&dr<=db?red:dy<=db?yellow:blue;
 double delta=unit(h-old+.5)-.5;
 double nh=unit(target+clamp(delta,-.035,.035));
 double k=nh*6;int sector=(int)Math.Floor(k);double f=k-sector,p=v*(1-s),q=v*(1-s*f),t=v*(1-s*(1-f));
 switch(sector){case 0:r=v;g=t;b=p;break;case 1:r=q;g=v;b=p;break;case 2:r=p;g=v;b=t;break;case 3:r=p;g=q;b=v;break;case 4:r=t;g=p;b=v;break;default:r=v;g=p;b=q;break;}
 double strength=clamp((v-.24)/.13,0,1)*clamp((s-.2)/.22,0,1);
 bytes[i]=(byte)Math.Round(clamp(bytes[i]*(1-strength)+b*255*strength,0,255));
 bytes[i+1]=(byte)Math.Round(clamp(bytes[i+1]*(1-strength)+g*255*strength,0,255));
 bytes[i+2]=(byte)Math.Round(clamp(bytes[i+2]*(1-strength)+r*255*strength,0,255));
 }
 Marshal.Copy(bytes,0,dat.Scan0,bytes.Length);img.UnlockBits(dat);img.Save(output,ImageFormat.Png);
 }}
}

