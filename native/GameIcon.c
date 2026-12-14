#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { double r,g,b; } RGB;
typedef struct { uint8_t r,g,b,a; } Pixel;
static double clamp(double x){ return x<0 ? 0 : x>1 ? 1 : x; }
static double sq(double x){return x*x;}
static double blend(double a,double b,double t){return a+(b-a)*t;}
static double smooth(double t){ t=clamp(t); return t*t*(3-2*t); }
static RGB mul(RGB a,double t){return (RGB){a.r*t,a.g*t,a.b*t};}
static RGB add(RGB a,RGB b){return (RGB){a.r+b.r,a.g+b.g,a.b+b.b};}
static RGB mix(RGB a,RGB b,double t){return add(mul(a,1-t),mul(b,t));}
static RGB gray(double t){return (RGB){t,t,t};}
static double hash(int x,int y) {
    uint32_t q=0x2ebf91f1u*(uint32_t)x+0x64e076a1u*(uint32_t)y;
    q^=q>>16; q*=0x7feb352du; q^=q>>15; q*=0x846ca68bu; q^=q>>16;
    return (double)q/4294967295.-.5;
}
static double noise(double x,double y){
    int i=floor(x),j=floor(y);
    double a=smooth(x-i),b=smooth(y-j);
    return blend(blend(hash(i,j),hash(i+1,j),a),blend(hash(i,j+1),hash(i+1,j+1),a),b);
}
static double cloud(double x,double y){
    double f=0,a=1;
    for(int n=0;n<7;n++){
        f+=a*noise(x,y);
        double tx=x*1.75-y*1.15,ty=y*1.75+x*1.15;
        x=tx+69; y=ty-33; a*=.58;
    }
    return f;
}
static double edge(double x,double y){
    double dx=fmax(0,fabs(x-512)-182),dy=fmax(0,fabs(y-512)-182);
    return 230-pow(pow(dx,2.4)+pow(dy,2.4),1/2.4);
}
static int rect(double x,double y,double l,double t,double r,double b){
    return x>=l && x<r && y>=t && y<b;
}
static RGB scene(double x,double y,double inset){
    const double L=326,R=632,T=237,B=625,E=507;
    const double slit=R-E;
    double u=(x-512)/410,v=(y-512)/410;
    double grain=hash((int)(2*x),(int)(2*y));
    double fog=cloud(x/128,y/74+13);
    double light=exp(-sq((x-534)/345)-sq((y-465)/285));
    double horizon=exp(-sq((y-B)/85));
    RGB c=add((RGB){9,8,12},mul((RGB){86,11,16},light*(1+.62*fog)));
    c=add(c,mul((RGB){58,8,7},horizon*(.72+fog)));
    c=add(c,mul((RGB){76,23,18},exp(-sq((x-R)/155)-sq((y-511)/317))*(1+.3*fog)));
    double left=E+(y-B)*.32, right=R+(y-B)*1.04;
    if(y>=B) {
        double f=(y-B)/320, detail=cloud(x/108,y/8);
        double d=fmax(left-x,x-right);
        double glow=exp(-fmax(0,d)/(54+118*f));
        c=add((RGB){8,7,11},mul((RGB){56,8,11},(1-f)*(.8+.35*fog)));
        c=add(c,mul((RGB){115,34,25},glow*(1-.69*f+.21*detail)));
        c=add(c,gray(5*detail));
        double beam=smooth(.5-d/(1.5+15*f*f));
        double strength=1-.24*f-.22*f*f+.05*detail;
        RGB ray=mix((RGB){255,253,232},(RGB){248,179,138},smooth(f));
        c=mix(c,mul(ray,strength),beam);
        c=add(c,mul((RGB){75,18,10},exp(-fabs(d)/10)*(1-f)));
    }
    if(rect(x,y,L-24,T-24,R+24,B+4)){
        c=(RGB){18,10,13};
        if(x>R+20 || y<T-21 || x<L-21) c=(RGB){82,31,26};
        if(rect(x,y,L-14,T-14,R+15,B+1)) c=(RGB){39,15,17};
        if(rect(x,y,L-6,T-6,R+6,B+1)) c=(RGB){107,51,33};
        if(rect(x,y,E,T-2,R+2,B)) c=(RGB){245,187,108};
        if(rect(x,y,E,T,R,B+4)){
            double glow=exp(-sq((x-E-.45*slit)/114)-sq((y-490)/256));
            c=mix((RGB){255,218,174},(RGB){255,255,249},.55+.45*glow);
        }
    }
    double p=(x-L)/(E-L), top=T-70*p, bottom=B+89*p;
    if(x>L-3 && x<E+7 && y>=top && y<=bottom) {
        c=add((RGB){9,8,12},mul((RGB){14,2,3},(1-p)*(1+.4*noise(x/11,y/116))));
        if(y-top<3 || x<L+1) c=(RGB){111,46,43};
        if(bottom-y<2) c=(RGB){44,17,17};
        if(x>E-4) c=(RGB){30,19,21};
        if(x>E+2) c=(RGB){109,62,41};
        if(x>E+5) c=(RGB){255,214,152};
        if(x>E-14 && x<E-11) c=(RGB){41,24,24};
        if(p>.71 && p<.95 && y>404 && y<493)
            c=add(c,mul((RGB){24,12,6},exp(-sq((x-468)/18)-sq((y-447)/27))));
        double knob=hypot(x-469,y-446);
        if(knob<15) c=(RGB){1,1,3};
        if(knob<13){
            double g=exp(-sq((x-476)/9)-sq((y-439)/8));
            c=add((RGB){44,21,15},mul((RGB){238,205,160},g));
            if(knob>10 && x-469>y-446) c=(RGB){255,225,170};
        }
    }
    double dx=fmax(fmax(E+7-x,x-R),0),dy=fmax(fmax(T-y,y-B),0);
    double dist=hypot(dx,dy);
    c=add(c,mul((RGB){48,18,9},exp(-dist/26)));
    c=mul(c,1-.29*clamp((u*u+v*v)*.73));
    c=add(c,gray((9+12*light)*grain+2.5*noise(x/1.3,y/1.3)));
    double rim=exp(-sq((inset-1.7)/1.1));
    c=add(c,mul((RGB){62,48,47},rim*clamp(.56-.34*v-.25*u)+.21*exp(-inset/13)));
    return c;
}
enum {DIM=2048};
static Pixel *pixels;
static int save(const char *dir,int size,int scale){
    char path[4096];
    snprintf(path,sizeof path,"%s/icon_%dx%d%s.png",dir,size,size,scale==2?"@2x":"");
    int n=size*scale, step=DIM/n, samples=step*step;
    Pixel *out=calloc(n*n,sizeof *out);
    if(!out) return 1;
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        unsigned r=0,g=0,b=0,a=0;
        for(int j=0;j<step;j++)for(int i=0;i<step;i++){
            Pixel p=pixels[(y*step+j)*DIM+x*step+i];
            r+=p.r; g+=p.g; b+=p.b; a+=p.a;
        }
        out[y*n+x]=(Pixel){(r+samples/2)/samples,(g+samples/2)/samples,(b+samples/2)/samples,(a+samples/2)/samples};
    }
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef data=CGDataProviderCreateWithData(NULL,out,4*n*n,NULL);
    CGImageRef image=CGImageCreate(n,n,8,32,4*n,space,kCGBitmapByteOrder32Big|kCGImageAlphaPremultipliedLast,data,NULL,false,kCGRenderingIntentDefault);
    CFURLRef url=CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8 *)path,strlen(path),false);
    CGImageDestinationRef dest=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,NULL);
    if(!dest || !image) return 1;
    CGImageDestinationAddImage(dest,image,NULL);
    int failed=!CGImageDestinationFinalize(dest);
    CFRelease(dest); CFRelease(url); CGImageRelease(image); CGDataProviderRelease(data);
    CGColorSpaceRelease(space); free(out);
    return failed;
}
static int writeFamily(const char *dir,const char *path){
    static const struct {int size,scale;const char *key;} entries[]={
        {16,1,"icp4"},{32,1,"icp5"},{128,1,"ic07"},{256,1,"ic08"},{512,1,"ic09"},
        {16,2,"ic11"},{32,2,"ic12"},{128,2,"ic13"},{256,2,"ic14"},{512,2,"ic10"}
    };
    FILE *family=fopen(path,"wb");
    if(!family) return 1;
    fwrite("icns\0\0\0\0",1,8,family);
    for(size_t e=0;e<sizeof(entries)/sizeof(entries[0]);e++){
        char file[4096];
        snprintf(file,sizeof file,"%s/icon_%dx%d%s.png",dir,entries[e].size,entries[e].size,entries[e].scale==2?"@2x":"");
        FILE *input=fopen(file,"rb");
        if(!input || fseek(input,0,SEEK_END)) return 1;
        long bytes=ftell(input);
        if(bytes<=0 || bytes>16777216 || fseek(input,0,SEEK_SET)) return 1;
        uint32_t length=CFSwapInt32HostToBig((uint32_t)bytes+8);
        fwrite(entries[e].key,1,4,family);
        fwrite(&length,1,4,family);
        unsigned char block[16384]; size_t n;
        while((n=fread(block,1,sizeof block,input))>0)
            if(fwrite(block,1,n,family)!=n) return 1;
        if(ferror(input) || fclose(input)) return 1;
    }
    uint32_t total=CFSwapInt32HostToBig((uint32_t)ftell(family));
    if(fseek(family,4,SEEK_SET) || fwrite(&total,1,4,family)!=4) return 1;
    return fclose(family)!=0;
}
int main(int argc,char**argv){
    if(argc!=3){fprintf(stderr,"Usage: GameIcon output.iconset output.icns\n");return 1;}
    pixels=calloc(DIM*DIM,sizeof *pixels);
    if(!pixels) return 1;
    for(int j=0;j<DIM;j++) for(int i=0;i<DIM;i++){
        double x=(i+.5)/2,y=(j+.5)/2,d=edge(x,y);
        Pixel *p=&pixels[j*DIM+i];
        if(d<0){
            double shadow=fmax(0,-edge(x,y-14));
            p->a=78*exp(-sq(shadow/23));
        }else{
            RGB c=scene(x,y,d);
            *p=(Pixel){255*clamp(c.r/255),255*clamp(c.g/255),255*clamp(c.b/255),255};
        }
    }
    int sizes[]={16,32,128,256,512};
    for(int n=0;n<5;n++) for(int scale=1;scale<=2;scale++)
        if(save(argv[1],sizes[n],scale)) return 1;
    free(pixels);
    return writeFamily(argv[1],argv[2]);
}
