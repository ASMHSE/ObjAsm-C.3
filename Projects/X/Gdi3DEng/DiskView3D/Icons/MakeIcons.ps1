# ==================================================================================================
# Title:      MakeIcons.ps1
# Purpose:    Draws the menu icons of DiskView3D and writes them as .ico files beside this script.
# Usage:      powershell -ExecutionPolicy Bypass -File MakeIcons.ps1 [-Sheet overview.png]
# Notes:      - All icons are drawn on a grid of 16 x 16 units. Straight edges are moved to whole pixels
#               of each size, so they stay sharp at every scaling.
#             - Colors: D = main shape, T = accent (blue), S = secondary (gray), Y = folders (yellow). The
#               second set (*_Light.ico) has light main shapes for dark menus, for example in a high
#               contrast theme.
#             - The drawing functions come from Radio\Icons\MakeIcons.ps1.
#             - The PNG images are packed here and not by GDI+, which makes them larger. No pixel changes.
# ==================================================================================================
param([string]$Out = $PSScriptRoot, [string]$Sheet = "")
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.IO; using System.IO.Compression; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Collections.Generic;
public static class Ico {
 public static string[] Names={"ChooseFolder","Drives","ReadAgain","Exit","FirstLevel","FolderAbove","Overview","List","Search","ColorType","ColorAge","Speed","FullScreen","Keys","About","OpenFile","GoInto","Explorer","CopyPath","ReadAll","Follow","Contrast"};
 static int[] Sizes={16,20,24,28,32,48};
 static Graphics g; static float s; static Color D,T,S,Y; static Color None=Color.Transparent;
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
 static Color Grn=ColorTranslator.FromHtml("#4DB36A");
 static void Cut(float x,float y,float X,float Y){g.CompositingMode=CompositingMode.SourceCopy;R(None,x,y,X,Y);g.CompositingMode=CompositingMode.SourceOver;}
 static void Folder(){F(Y,1,2,7.4f,6,1);F(Y,1,4,15,14,1.2f);}
 static void Drive(float y){F(D,1,y,15,y+5.8f,1);C(T,11.8f,P(y)+2.9f,1.2f);R(S,3,y+2.2f,8,y+3.6f);}
 static void Icon(int i){switch(i){
  case 0: Folder();Plus(D,11.2f,11,3.4f);break;
  case 1: Drive(1.6f);Drive(8.8f);break;
  case 2: A(D,1.8f,8,8.4f,5.6f,-20,290);G(T,10.2f,6.8f,15.6f,6.8f,14.4f,1.6f);break;
  case 3: L(D,1.7f,8.6f,2,2.9f,2,2.9f,14,8.6f,14);H(T,8,6,12);G(T,10.6f,4.2f,10.6f,11.8f,15,8);break;
  case 4: G(T,8,1,0.6f,8,15.4f,8);R(D,3,8,13,15);Cut(6.6f,10,9.4f,15);break;
  case 5: Folder();Cut(7.6f,6,16,16);V(D,11.8f,8,15);G(D,7.8f,10.4f,11.8f,5.4f,15.8f,10.4f);break;
  case 6: R(S,1,8,4,15);R(T,5,3,8.6f,15);R(D,9.6f,6,12,15);R(Y,13,10,15,15);break;
  case 7: R(T,1,2,15,5);R(D,1,6.6f,10.6f,9.4f);R(S,1,11,6.6f,14);break;
  case 8: Ring(D,6.6f,6.6f,5.1f,1.6f);C(T,6.6f,6.6f,2.4f);L(D,2.2f,10.8f,10.8f,14.4f,14.4f);break;
  case 9: F(T,1,1,7.4f,7.4f,1);F(Y,8.6f,1,15,7.4f,1);F(Grn,1,8.6f,7.4f,15,1);F(D,8.6f,8.6f,15,15,1);break;
  case 10: Ring(D,8,8,6.4f,1.7f);L(T,1.8f,8,3.9f,8,8,11,9.8f);break;
  case 11: A(D,1.9f,8,10,6.4f,180,180);L(T,2,8,10,11.4f,6.2f);C(D,8,10,1.8f);H(S,13.6f,3,13);break;
  case 12: L(D,1.7f,2,5.6f,2,2,5.6f,2);L(D,1.7f,10.4f,2,14,2,14,5.6f);L(D,1.7f,14,10.4f,14,14,10.4f,14);L(D,1.7f,5.6f,14,2,14,2,10.4f);F(T,5,5,11,11,0.6f);break;
  case 13: O(D,0,3,16,13,1.4f);for(int k=0;k<4;k++){R(T,2.6f+3*k,5.2f,4.4f+3*k,7);}R(D,4,9,12,10.8f);break;
  case 14: C(D,8,8,7);F(T,7,7,9,12.2f,0.3f);F(T,7,4,9,6,0.3f);break;
  case 15: O(D,2,1,12,15,1);H(S,4.6f,4.6f,9.4f);H(S,7.6f,4.6f,9.4f);Cut(7.4f,9,16,16);G(T,8.6f,8.8f,8.6f,15.6f,15,12.2f);break;
  case 16: Folder();Cut(6.4f,7.4f,16,16);H(D,11.6f,6.8f,12);G(D,11,7.6f,11,15.6f,15.8f,11.6f);break;
  case 17: Folder();g.CompositingMode=CompositingMode.SourceCopy;C(None,10.6f,10.4f,4.8f);L(None,3.8f,13,13,14.8f,14.8f);g.CompositingMode=CompositingMode.SourceOver;
     Ring(D,10.6f,10.4f,3,1.5f);L(D,2,13,12.8f,14.8f,14.6f);break;
  case 18: O(S,1,1,10,11,1);g.CompositingMode=CompositingMode.SourceCopy;R(None,5,4,16,16);g.CompositingMode=CompositingMode.SourceOver;F(D,6,5,15,15,1);H(T,8.3f,8,13);H(T,11.7f,8,13);break;
  case 19: A(D,1.8f,8,8.4f,5.8f,-20,290);G(T,10.2f,6.8f,15.6f,6.8f,14.4f,1.6f);R(Y,5,6.4f,6.6f,11);R(T,7.2f,5.4f,8.8f,11);R(S,9.4f,8,11,11);break;
  case 20: L(D,1.7f,1,8,4.4f,4.6f,8,3.6f,11.6f,4.6f,15,8);L(D,1.7f,1,8,4.4f,11.4f,8,12.4f,11.6f,11.4f,15,8);C(T,8,8,2.9f);break;
  case 21: Ring(D,8,8,6.2f,1.7f);using(var b=new SolidBrush(D))g.FillPie(b,1.8f,1.8f,12.4f,12.4f,-90,180);break;
 }}
 public static Bitmap Draw(int i,int n,bool light){int k=8,m=n*k;D=ColorTranslator.FromHtml(light?"#E6EDF3":"#1B2430");T=ColorTranslator.FromHtml("#3C8FE0");Y=ColorTranslator.FromHtml("#F0B53C");S=ColorTranslator.FromHtml(light?"#9FB3C7":"#7E93A8");
  if(light&&(i==1||i==14||i==18))T=ColorTranslator.FromHtml("#1F5FA8");                    //On the light shape
  var b=new Bitmap(m,m,PixelFormat.Format32bppArgb);g=Graphics.FromImage(b);g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;s=n/16f;g.ScaleTransform(m/16f,m/16f);Icon(i);g.Dispose();
  var o=new Bitmap(n,n,PixelFormat.Format32bppArgb);
  for(int y=0;y<n;y++)for(int x=0;x<n;x++){double a=0,r=0,gg=0,bb=0;for(int v=0;v<k;v++)for(int u=0;u<k;u++){Color c=b.GetPixel(x*k+u,y*k+v);a+=c.A;r+=c.A*c.R;gg+=c.A*c.G;bb+=c.A*c.B;}
   if(a>0)o.SetPixel(x,y,Color.FromArgb((int)Math.Round(a/k/k),(int)Math.Round(r/a),(int)Math.Round(gg/a),(int)Math.Round(bb/a)));}
  return o;}
 //PNG as small as possible: only the needed chunks and the best of six filter choices
 static void Be(List<byte> o,uint v){for(int i=24;i>=0;i-=8)o.Add((byte)(v>>i));}
 static void Chunk(List<byte> o,string t,List<byte> d){var x=new List<byte>();foreach(char c in t)x.Add((byte)c);x.AddRange(d);uint r=0xFFFFFFFF;
  foreach(byte v in x){r^=v;for(int k=0;k<8;k++)r=(r&1)!=0?(r>>1)^0xEDB88320:r>>1;}Be(o,(uint)d.Count);o.AddRange(x);Be(o,~r);}
 static byte[] Png(Bitmap b){int n=b.Width,m=b.Height,st=n*4;var q=new List<byte>[6];for(int t=0;t<6;t++)q[t]=new List<byte>();var p=new byte[st];
  for(int y=0;y<m;y++){var r=new byte[st];for(int x=0;x<n;x++){Color c=b.GetPixel(x,y);r[4*x]=c.R;r[4*x+1]=c.G;r[4*x+2]=c.B;r[4*x+3]=c.A;}
   byte[] best=null;int low=int.MaxValue;
   for(int t=0;t<5;t++){var f=new byte[st+1];f[0]=(byte)t;int sum=0;
    for(int i=0;i<st;i++){int a=i<4?0:r[i-4],u=p[i],k=i<4?0:p[i-4],e=a+u-k,da=Math.Abs(e-a),du=Math.Abs(e-u),dk=Math.Abs(e-k);
     int v=t==0?0:t==1?a:t==2?u:t==3?(a+u)/2:da<=du&&da<=dk?a:du<=dk?u:k;f[i+1]=(byte)(r[i]-v);sum+=Math.Min((int)f[i+1],256-f[i+1]);}
    q[t].AddRange(f);if(sum<low){low=sum;best=f;}}
   q[5].AddRange(best);p=r;}
  List<byte> z=null;foreach(var s in q){var w=new MemoryStream();using(var d=new DeflateStream(w,CompressionLevel.Optimal,true))d.Write(s.ToArray(),0,s.Count);
   var x=new List<byte>{0x78,0xDA};x.AddRange(w.ToArray());uint a=1,c=0;foreach(byte v in s){a=(a+v)%65521;c=(c+a)%65521;}Be(x,c<<16|a);if(z==null||x.Count<z.Count)z=x;}
  var o=new List<byte>{0x89,0x50,0x4E,0x47,13,10,26,10};var h=new List<byte>();Be(h,(uint)n);Be(h,(uint)m);h.AddRange(new byte[]{8,6,0,0,0});
  Chunk(o,"IHDR",h);Chunk(o,"IDAT",z);Chunk(o,"IEND",new List<byte>());return o.ToArray();}
 public static void Make(string dir){for(int i=0;i<Names.Length;i++)for(int l=0;l<2;l++){var P=new List<byte[]>();
   foreach(int n in Sizes)P.Add(Png(Draw(i,n,l==1)));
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
