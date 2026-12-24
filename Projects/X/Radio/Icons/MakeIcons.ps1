# ==================================================================================================
# Title:      MakeIcons.ps1
# Purpose:    Draws the menu icons of Radio and writes them as .ico files beside this script.
# Usage:      powershell -ExecutionPolicy Bypass -File MakeIcons.ps1 [-Sheet overview.png]
# Notes:      - All icons are drawn on a grid of 16 x 16 units. Straight edges are moved to whole pixels
#               of each size, so they stay sharp at every scaling.
#             - Colors of Radio: D = main shape, T = accent, S = secondary. The second set (*_Light.ico)
#               has light main shapes for dark menus, for example in a high contrast theme.
# ==================================================================================================
param([string]$Out = $PSScriptRoot, [string]$Sheet = "")
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.IO; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Collections.Generic;
public static class Ico {
 public static string[] Names={"Play","Stop","Address","FindStations","FindAddress","Restore","Remove","Exit","Equalizer","Output","Songs","Copy","WebSearch","About","AddStation","VolumeUp","VolumeDown","Compact","Full","Sort","Timer","TimerMore","Mute","Language"};
 static int[] Sizes={16,20,24,28,32,48};
 static Graphics g; static float s; static Color D,T,S; static Color None=Color.Transparent;
 static float P(float v){return (float)Math.Floor(v*s+0.5f)/s;}                       //To a whole pixel
 static float W(float v){return Math.Max(1f,(float)Math.Floor(v*s+0.45f))/s;}         //Whole line width
 static void R(Color c,float x,float y,float X,float Y){using(var b=new SolidBrush(c))g.FillRectangle(b,P(x),P(y),P(X)-P(x),P(Y)-P(y));}
 static void V(Color c,float x,float y,float Y){float w=W(1.5f),l=P(x-w/2);using(var b=new SolidBrush(c))g.FillRectangle(b,l,P(y),w,P(Y)-P(y));}
 static void H(Color c,float y,float x,float X){float w=W(1.5f),t=P(y-w/2);using(var b=new SolidBrush(c))g.FillRectangle(b,P(x),t,P(X)-P(x),w);}
 static GraphicsPath RR(float x,float y,float w,float h,float r){var p=new GraphicsPath();float d=2*r;p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();return p;}
 static void F(Color c,float x,float y,float X,float Y,float r){x=P(x);y=P(y);X=P(X);Y=P(Y);using(var b=new SolidBrush(c))g.FillPath(b,RR(x,y,X-x,Y-y,r));}
 static void O(Color c,float x,float y,float X,float Y,float r){float w=W(1.5f);x=P(x)+w/2;y=P(y)+w/2;X=P(X)-w/2;Y=P(Y)-w/2;using(var p=new Pen(c,w))g.DrawPath(p,RR(x,y,X-x,Y-y,r));}
 static void C(Color c,float x,float y,float r){using(var b=new SolidBrush(c))g.FillEllipse(b,x-r,y-r,2*r,2*r);}
 static void Ring(Color c,float x,float y,float r,float t){using(var p=new Pen(c,t))g.DrawEllipse(p,x-r,y-r,2*r,2*r);}
 static void L(Color c,float t,params float[] a){using(var p=new Pen(c,t)){p.StartCap=p.EndCap=LineCap.Round;p.LineJoin=LineJoin.Round;var q=new PointF[a.Length/2];for(int i=0;i<q.Length;i++)q[i]=new PointF(a[2*i],a[2*i+1]);g.DrawLines(p,q);}}
 static void A(Color c,float t,float x,float y,float r,float a,float w){using(var p=new Pen(c,t)){p.StartCap=p.EndCap=LineCap.Round;g.DrawArc(p,x-r,y-r,2*r,2*r,a,w);}}
 static void G(Color c,params float[] a){var q=new PointF[a.Length/2];for(int i=0;i<q.Length;i++)q[i]=new PointF(a[2*i],a[2*i+1]);using(var b=new SolidBrush(c))g.FillPolygon(b,q);}
 static void Plus(Color c,float x,float y,float r){H(c,y,x-r,x+r);V(c,x,y-r,y+r);}
 static void Lens(float x,float y,float r){Ring(D,x,y,r,1.6f);float k=0.7071f*(r+0.6f);L(D,2.2f,x+k+0.5f,y+k+0.5f,14.4f,14.4f);}
 static void Icon(int i){switch(i){
  case 0: C(D,8,8,7);G(T,6,4.4f,6,11.6f,11.9f,8);break;
  case 1: C(D,8,8,7);F(T,5,5,11,11,0.6f);break;
  case 2: O(D,1,3,15,13,1.4f);G(T,4,5.2f,4,10.8f,8.4f,8);R(S,10,5,11,11);break;
  case 3: Lens(6.6f,6.6f,5.1f);Plus(T,6.6f,6.6f,2.9f);break;
  case 4: Lens(6.6f,6.6f,5.1f);C(T,6.6f,8.6f,1.15f);A(T,1.4f,6.6f,8.6f,3.5f,-140,100);break;
  case 5: A(D,1.7f,8.4f,8.6f,5.4f,-150,300);G(D,0.9f,2.2f,1.7f,8.6f,7.2f,5.4f);C(T,8.4f,8.6f,1.9f);break;
  case 6: H(D,3.6f,2,14);R(D,6,1,10,3);F(D,3,5,13,15,1.2f);R(T,5.6f,7,6.8f,13);R(T,9.2f,7,10.4f,13);break;
  case 7: L(D,1.7f,8.6f,2,2.9f,2,2.9f,14,8.6f,14);H(T,8,6,12);G(T,10.6f,4.2f,10.6f,11.8f,15,8);break;
  case 8: V(D,3.2f,1,15);V(D,8,1,15);V(D,12.8f,1,15);F(T,1,9,5.4f,12,0.8f);F(T,5.8f,3,10.2f,6,0.8f);F(T,10.6f,7,15,10,0.8f);break;
  case 9: G(D,1,5.4f,4,5.4f,8.2f,1.6f,8.2f,14.4f,4,10.6f,1,10.6f);A(T,1.6f,8,8,3.4f,-48,96);A(T,1.6f,8,8,6.4f,-48,96);break;
  case 10: Ring(D,6.8f,6.8f,5.6f,1.6f);L(D,1.4f,6.8f,3.8f,6.8f,7.1f,4.7f,7.1f);
     g.CompositingMode=CompositingMode.SourceCopy;C(None,10.2f,13,3.1f);R(None,9.8f,5.6f,16,13);g.CompositingMode=CompositingMode.SourceOver;
     C(T,10.3f,13,2);V(T,11.7f,6.6f,13);G(T,11.2f,6.6f,15,8.2f,15,10.6f,11.2f,9);break;
  case 11: O(S,1,1,10,11,1);g.CompositingMode=CompositingMode.SourceCopy;R(None,5,4,16,16);g.CompositingMode=CompositingMode.SourceOver;F(D,6,5,15,15,1);H(T,8.3f,8,13);H(T,11.7f,8,13);break;
  case 12: Ring(S,6.8f,6.8f,5.6f,1.4f);g.DrawEllipse(new Pen(S,1.2f),4.5f,1.2f,4.6f,11.2f);H(S,6.8f,1.4f,12.2f);
     g.CompositingMode=CompositingMode.SourceCopy;C(None,10,10,4.6f);L(None,3.8f,12.6f,12.6f,14.4f,14.4f);g.CompositingMode=CompositingMode.SourceOver;
     C(T,10,10,2.6f);Ring(D,10,10,2.9f,1.5f);L(D,2.1f,12.6f,12.6f,14.4f,14.4f);break;
  case 13: C(D,8,8,7);F(T,7,7,9,12.2f,0.3f);F(T,7,4,9,6,0.3f);break;
  case 14: H(D,3.5f,1,14);H(D,7.5f,1,8.4f);H(D,11.5f,1,7);Plus(T,11.5f,11,3.6f);break;
  case 15: case 16: G(D,1,5.4f,3.6f,5.4f,7.6f,1.6f,7.6f,14.4f,3.6f,10.6f,1,10.6f);if(i==15)Plus(T,12,8,3.2f);else H(T,8,8.8f,15.2f);break;
  case 17: F(D,1,2,15,7.4f,1);L(T,1.9f,4.6f,13.4f,8,10,11.4f,13.4f);break;
  case 18: O(S,1,2,15,15,1);F(D,1,2,15,7,1);L(T,1.8f,5.2f,9,8,11.8f,10.8f,9);break;
  case 19: H(D,3.5f,1,8.6f);H(D,8,1,6.8f);H(D,12.5f,1,5);V(T,11.8f,2,11);G(T,8.2f,9.8f,15.4f,9.8f,11.8f,14.4f);break;
  case 20: R(D,6,0,10,2);V(D,8,1,3.6f);Ring(D,8,9.2f,5.6f,1.7f);L(D,1.7f,12.6f,3.4f,13.6f,4.4f);L(T,1.7f,8,9.2f,8,6);L(T,1.7f,8,9.2f,10.2f,10.4f);break;
  case 21: R(D,5,0,9,2);V(D,7,1,3.6f);Ring(D,7,9.2f,5.6f,1.7f);L(T,1.7f,7,9.2f,7,6);
     g.CompositingMode=CompositingMode.SourceCopy;C(None,11.8f,11.8f,4.8f);g.CompositingMode=CompositingMode.SourceOver;Plus(T,11.8f,11.8f,3.4f);break;
  case 22: G(D,1,5.4f,4,5.4f,8.2f,1.6f,8.2f,14.4f,4,10.6f,1,10.6f);L(T,1.6f,9.6f,5.6f,14.4f,10.4f);L(T,1.6f,14.4f,5.6f,9.6f,10.4f);break;
  case 23: Ring(D,8,8,6.4f,1.5f);g.DrawEllipse(new Pen(D,1.3f),5,1.6f,6,12.8f);H(T,8,1.8f,14.2f);H(D,4.6f,2.8f,13.2f);H(D,11.4f,2.8f,13.2f);break;
 }}
 public static Bitmap Draw(int i,int n,bool light){int k=8,m=n*k;D=ColorTranslator.FromHtml(light?"#E6EDF3":"#1B2430");T=ColorTranslator.FromHtml("#46CDBE");S=ColorTranslator.FromHtml(light?"#9FB3C7":"#7E93A8");
  if(light&&(i<2||i==13||i==6||i==11))T=ColorTranslator.FromHtml("#12877A");                    //On the light shape
  var b=new Bitmap(m,m,PixelFormat.Format32bppArgb);g=Graphics.FromImage(b);g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;s=n/16f;g.ScaleTransform(m/16f,m/16f);Icon(i);g.Dispose();
  var o=new Bitmap(n,n,PixelFormat.Format32bppArgb);
  for(int y=0;y<n;y++)for(int x=0;x<n;x++){double a=0,r=0,gg=0,bb=0;for(int v=0;v<k;v++)for(int u=0;u<k;u++){Color c=b.GetPixel(x*k+u,y*k+v);a+=c.A;r+=c.A*c.R;gg+=c.A*c.G;bb+=c.A*c.B;}
   if(a>0)o.SetPixel(x,y,Color.FromArgb((int)Math.Round(a/k/k),(int)Math.Round(r/a),(int)Math.Round(gg/a),(int)Math.Round(bb/a)));}
  return o;}
 public static void Make(string dir){for(int i=0;i<Names.Length;i++)for(int l=0;l<2;l++){var P=new List<byte[]>();
   foreach(int n in Sizes){var z=new MemoryStream();Draw(i,n,l==1).Save(z,ImageFormat.Png);P.Add(z.ToArray());}
   using(var w=new BinaryWriter(File.Create(Path.Combine(dir,Names[i]+(l==1?"_Light":"")+".ico")))){w.Write((short)0);w.Write((short)1);w.Write((short)P.Count);int o=6+16*P.Count;
    for(int j=0;j<P.Count;j++){w.Write((byte)Sizes[j]);w.Write((byte)Sizes[j]);w.Write((short)0);w.Write((short)1);w.Write((short)32);w.Write(P[j].Length);w.Write(o);o+=P[j].Length;}foreach(var x in P)w.Write(x);}}}
 public static void Sheet(string f){int n=Names.Length,cw=270,rh=128;var b=new Bitmap(cw*5+20,rh*2*5+20);var h=Graphics.FromImage(b);h.TextRenderingHint=System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;h.InterpolationMode=InterpolationMode.NearestNeighbor;h.PixelOffsetMode=PixelOffsetMode.Half;
  h.FillRectangle(new SolidBrush(Color.FromArgb(240,240,240)),0,0,b.Width,10+rh*5);h.FillRectangle(new SolidBrush(Color.FromArgb(32,32,32)),0,10+rh*5,b.Width,b.Height);
  var ft=new Font("Segoe UI",9);for(int l=0;l<2;l++)for(int i=0;i<n;i++){int x=12+cw*(i%5),y=12+rh*(i/5+5*l);h.DrawString(Names[i],ft,l==0?Brushes.Black:Brushes.White,x-3,y);
   h.DrawImage(Draw(i,16,l==1),x,y+22,80,80);h.DrawImage(Draw(i,32,l==1),x+90,y+22,80,80);int X=x+180,Y=y+22;foreach(int z in new int[]{16,20,24,28,32}){if(z==24){X=x+180;Y+=26;}if(z==32){X=x+180;Y+=30;}h.DrawImage(Draw(i,z,l==1),X,Y,z,z);X+=z+6;}}
  b.Save(f,ImageFormat.Png);}
}
'@
[Ico]::Make($Out)
if ($Sheet) { [Ico]::Sheet($Sheet) }
