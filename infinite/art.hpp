#pragma once
#include "world.hpp"
#include "loader.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <random>
#include <string>

namespace art {
using namespace Gdiplus;
using std::wstring;
using std::to_wstring;
using P=PointF;
using C=unsigned;
constexpr C ink=0x142b39,deep=0x102331,paper=0xfffdf2,green=0xbff780, teal=0x126558;
constexpr C paint[]={0x6ee2ab,0xff9075,0x63c6ed,0xffd75d,0xbba0ff,0xff95bd};
constexpr C skies[]={0x61c6e0,0xfba98c,0x6964a9,0x74dcae,0x28558b,0xe797c7};
constexpr C lights[]={0xfff5d4,0xffcf91,0xfebcc4,0xadffe1,0x8cc0ed,0xe8cfff};
constexpr C meadows[]={0x90d05e,0xf4b950,0xff8c9f,0x38daaf,0x8dcbed,0xc39dfd};
constexpr C lakes[]={0x058cc8,0xdc7137,0xd74886,0x019f90,0x3152ac,0x8661ce};
constexpr float pi=cpe::pi;
inline Color rgb(C c,int a=255){return Color(BYTE(std::clamp(a,0,255)),BYTE(c>>16),BYTE(c>>8),BYTE(c));}
inline C tint(C a,C b,float k){
    auto ch=[=](int shift){return unsigned(((a>>shift)&255)*(1-k)+((b>>shift)&255)*k);};
    return (ch(16)<<16)|(ch(8)<<8)|ch(0);
}
inline float ease(float a){a=std::clamp(a,0.f,1.f);return a*a*(3-2*a);}
struct Draw {
    Graphics g;
    std::mt19937 rng{79213};
    explicit Draw(Bitmap &bmp):g(&bmp){
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
    }
    float rnd(float m=1){return (rng()%10000)*m*.0001f;}
    void rect(float x,float y,float w,float h,C c,int a=255){
        SolidBrush b(rgb(c,a));g.FillRectangle(&b,x,y,w,h);
    }
    void grad(float x,float y,float w,float h,C top,C bot,int at=255,int ab=255,bool across=false){
        LinearGradientBrush b(P(x,y),P(across?x+w+1:x,across?y:y+h+1),rgb(top,at),rgb(bot,ab));
        g.FillRectangle(&b,x,y,w,h);
    }
    void disk(float x,float y,float r,C c,int a=255,float ratio=1){
        SolidBrush b(rgb(c,a));g.FillEllipse(&b,x-r,y-r*ratio,2*r,2*r*ratio);
    }
    void line(float x,float y,float X,float Y,float w,C c,int a=255){
        Pen pen(rgb(c,a),w);pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawLine(&pen,x,y,X,Y);
    }
    void ring(float x,float y,float r,float w,C c,int a=255,float sy=1){
        if(r<=0)return;
        Pen p(rgb(c,a),w);g.DrawEllipse(&p,x-r,y-r*sy,r*2,r*2*sy);
    }
    void arc(float x,float y,float r,float start,float span,float w,C c,int a=255){
        Pen p(rgb(c,a),w);g.DrawArc(&p,x-r,y-r,r*2,r*2,start,span);
    }
    void poly(std::initializer_list<P> pts,C c,int a=255){
        SolidBrush b(rgb(c,a));g.FillPolygon(&b,pts.begin(),int(pts.size()));
    }
    void box(float x,float y,float w,float h,float r,C color,int alpha=255,C border=0,float thick=1){
        GraphicsPath p;float d=r*2;
        p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
        p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
        SolidBrush b(rgb(color,alpha));g.FillPath(&b,&p);
        if(border){Pen pen(rgb(border),thick);g.DrawPath(&pen,&p);}
    }
    void label(const wstring &s,float x,float y,float size,C c=ink,bool bold=true,int align=0,int a=255,bool heavy=false){
        Font font(heavy?L"Segoe UI Black":L"Segoe UI",size,bold&&!heavy?FontStyleBold:FontStyleRegular,UnitPixel);
        StringFormat fmt(StringFormat::GenericTypographic());
        fmt.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
        fmt.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);
        SolidBrush b(rgb(c,a));g.DrawString(s.c_str(),-1,&font,P(x,y),&fmt,&b);
    }
    void star(float x,float y,float r,C c,int a=255){
        poly({{x,y-r},{x+r*.2f,y-r*.2f},{x+r*.76f,y},{x+r*.2f,y+r*.2f},
            {x,y+r},{x-r*.2f,y+r*.2f},{x-r*.76f,y},{x-r*.2f,y-r*.2f}},c,a);
    }
    void tree(float x,float y,float s,bool light=false){
        auto wood=light?0x586f77:0x423453;
        for(int side:{-1,1}){
            line(x,y,x+side*14*s,y-85*s,19*s,wood);
            line(x+side*14*s,y-85*s,x+side*66*s,y-130*s,10*s,wood);
            line(x+side*14*s,y-85*s,x-side*30*s,y-156*s,9*s,wood);
            line(x,y-29*s,x+side*70*s,y-87*s,7*s,wood);
            line(x+side*70*s,y-87*s,x+side*107*s,y-97*s,5*s,wood);
        }
        for(int i=0;i<55;i++){
            float k=rnd(2)-1,xx=x+k*108*s, yy=y-s*(123+51*(1-k*k)-rnd(52));
            float r=(12+rnd(30))*s;
            disk(xx,yy+10*s,r,light?0xf291a3:0xc65086,255,.77f);
            disk(xx,yy,r,light?0xffb8be:0xf47eaa,255,.78f);
            disk(xx,yy-r*.22f,r*.83f,light?0xffd4cd:0xffa3bd,255,.64f);
        }
        for(int i=0;i<240;i++){
            float k=rnd(2)-1;
            disk(x+k*127*s,y-s*(110+64*(1-k*k)+rnd(58)-28),s*(1+rnd(5)),i%3?0xffe4d6:0xf573a1,200,.65f);
        }
        for(int i=0;i<8;i++){
            float xx=x+(rnd(2)-1)*100*s,yy=y-(95+rnd(42))*s;
            for(int j=0;j<6;j++)disk(xx+3*s*std::sin(float(j)),yy+j*6*s,(7-j)*s,0xf894ad,228,.86f);
        }
    }
    void landscape(bool home,int biome,cpe::Theme theme={}){
        rng.seed(71366+biome);
        C sky=skies[theme.sky?theme.sky:biome];
        grad(0,0,1280,540,sky,lights[theme.light?theme.light:biome]);
        float sun=home?792:830;
        for(int i=12;i>0;i--)disk(sun,218,63+13.f*i,0xffefad,10);
        disk(sun,218,68,0xfffcd9);
        for(int i=0;i<23;i++){
            float x=rnd(1330)-50,y=48+rnd(281),r=9+rnd(25);
            for(int j=0;j<6;j++) disk(x+j*1.24f*r,y,r*(.75f+rnd()),0xfff8df,112,.24f+rnd(.27f));
            line(x-r*2,y+5,x+9*r,y+5,r*.17f,0xfffadf,135);
        }
        for(int layer=0;layer<4;layer++){
            C colors[]={0xb7d4d3,0x94c4c7,0x63a7af,0x418891};
            float step=layer<2?137.f:68.f;
            float y=0;
            for(float x=-180;x<1450;x+=step){
                float ny=292+layer*58+rnd(83)+38*std::sin(x*.011f+layer);
                if(x<-160)y=ny;
                float px=x+step*.45f,py=std::min(y,ny)-rnd(layer<2?92.f:24.f);
                auto color=tint(colors[layer],sky,biome||theme.sky?.32f:.06f);
                poly({{x-1,y},{px,py},{x+step+1,ny},{x+step+1,640},{x-1,640}},color);
                if(layer<=1){
                    poly({{x-1,y},{px,py},{px-12,py+51},{x+6,y+53}},0xfef9df,87);
                    poly({{px,py},{px+25,py+(ny-py)*.34f},{px+8,py+10},{px-17,py+26}},paper,165);
                }else for(int i=0;i<12;i++){
                    float k=i/12.f,xx=x+step*k,yy=y+(ny-y)*k,h=rnd(33);
                    poly({{xx-8,yy+7},{xx,yy-h},{xx+9,yy+7}},color);
                }
                y=ny;
            }
            grad(0,343+layer*56,1280,92,0xfffada,0xfffada,0,99);
        }
        grad(0,515,1280,160,0x8be0d3,0x268f9c);
        for(int i=0;i<280;i++){
            float x=rnd(1280),y=516+rnd(100);
            line(x,y,x+6+rnd(50),y,1+rnd(2),paper,46+int(rnd(80)));
        }
        for(int side:{-1,1}){
            float x=side<0?0.f:1280.f;
            disk(x,540,318,0x408b79,255,.19f);
            disk(x,555,309,0x7eba75,255,.095f);
            for(int i=0;i<6;i++) tree(x-side*(20+rnd(240)),533+rnd(22),.26f+rnd(.19f),true);
        }
        if(home){
            tree(1256,602,1.85f);tree(110,612,1.36f);
            grad(0,0,815,640,0xfff9dd,0xfff9dd,235,0,true);
            grad(0,0,585,604,0xf2ffe7,0xfff9e0,95,0,true);
        }else{tree(-6,620,.96f);tree(1309,621,1.17f);}
        rect(0,620,1280,100,0x255551);
        for(int i=0;i<270;i++)disk(rnd(1280),620+rnd(118),4+rnd(19),i%2?0x2e6660:0x174642,150,.7f);
        for(int i=0;i<175;i++)disk(rnd(1280),623,5+rnd(22),0x55945e,255,.8f);
        for(int i=0;i<1900;i++){
            float x=rnd(1280),y=619+rnd(11);
            line(x,y,x+4-rnd(9),y-4-rnd(home?27:12),2+rnd(3),i%2?0x86c957:0xc5ed76,240);
        }
        for(int i=0;i<152;i++){
            float x=rnd(1280),y=616-rnd(home?31:11),s=1+rnd(2);
            for(int j=0;j<5;j++)disk(x+s*std::sin(j*1.257f),y+s*std::cos(j*1.257f),s*.79f,i%2?paper:0xffb4c4);
            disk(x,y,s*.6f,0xffb713);
        }
        grad(0,624,1280,96,ink,ink,0,190);
    }
    void petals(float t,float offset=0){
        for(int i=0;i<72;i++){
            float x=std::fmod(i*287.2f+t*(15+i%9*2)+std::sin(t+i)*26-offset+7000,1400.f)-60;
            float y=std::fmod(31.f*i+t*(16+i%7*2),675.f)-27;
            auto save=g.Save();g.TranslateTransform(x,y);g.RotateTransform(i*45+t*52);
            disk(0,0,2+i%5,i%5==0?paper:0xffacc4,222,.44f);g.Restore(save);
        }
    }
    void shard(float x,float y,float s,float a,C c){
        auto save=g.Save();g.TranslateTransform(x,y);g.RotateTransform(a);
        poly({{0,-s},{s*.42f,-s*.1f},{0,s},{-s*.42f,0}},tint(c,paper,.34f));
        poly({{0,-s},{0,s},{-s*.42f,0}},tint(c,ink,.23f));
        poly({{0,-s},{s*.42f,-s*.1f},{-s*.42f,0}},paper,160);g.Restore(save);
    }
    void portal(float x,float y,float r,float t,bool night){
        if(r<1)return;
        for(int i=9;i>0;i--) disk(x,y,r*(1+i*.045f),0x7affea,night?12:9);
        disk(x,y,r,night?0x412e79:0x70cfc0,night?255:90);
        for(int i=1;i<=9;i++)disk(x,y,r*(1-i*.098f),night?0x111337:0xd3ffed,night?66:22);
        for(int i=0;i<4;i++){
            ring(x,y,r*(.8f+i*.094f),i==2?4:1.5f,i==1?0xa0eff7:paper,191);
            for(int j=0;j<4;j++)arc(x,y,r*(.81f+i*.094f),j*90+t*(i%2?42:-35),22+4*i,3,0xfffbd3);
        }
        for(int i=0;i<64;i++){
            float a=pi*i/32+t*.14f;
            float k=i%8==0?.11f:.038f;
            line(x+std::sin(a)*r,y+std::cos(a)*r,x+std::sin(a)*r*(1+k),y+std::cos(a)*r*(1+k),i%8?1.2f:3,paper,190);
        }
        for(int i=0;i<10;i++){
            float a=i*pi*.2f+t*.19f;
            shard(x+std::cos(a)*r*1.17f,y+std::sin(a)*r*1.17f,r*(.06f+i%3*.046f),a*57.3f+90,i%2?0x5ee8da:0xd09eff);
        }
    }
    void logo(float x,float y,float z){
        poly({{x-z,y-.5f*z},{x,y-z},{x+z,y-.5f*z},{x,y}},0xf8ffcc);
        poly({{x-z,y-.5f*z},{x,y},{x,y+z},{x-z,y+.5f*z}},0x2dbca5);
        poly({{x+z,y-.5f*z},{x,y},{x,y+z},{x+z,y+.5f*z}},0x14616b);
    }
    // Project each cubie separately in three dimensions, then paint back to front.
    void crystal(float x,float y,float s,float t,float split){
        struct V {float x,y,z;};
        struct Face{P p[4];float depth;C c;};
        std::vector<Face> faces;
        for(int i=0;i<27;i++){
            int ax=i%3-1,ay=i/3%3-1,az=i/9-1;
            float q=split*(.55f+.18f*(i%6));
            float u=.67f+.24f*std::sin(t*.8f)+q*(i%2?1:-1),v=-.48f+.09f*std::sin(t)+q*(i%3-1);
            auto rot=[](V p,float a,float b){
                float X=p.x*std::cos(a)-p.z*std::sin(a),Z=p.x*std::sin(a)+p.z*std::cos(a);
                return V{X,p.y*std::cos(b)+Z*std::sin(b),-p.y*std::sin(b)+Z*std::cos(b)};
            };
            V center=rot({ax*(1.03f+q),ay*(1.03f+q),az*(1.03f+q)},.67f+.24f*std::sin(t*.8f)+q*.13f,-.48f+.09f*std::sin(t));
            if(center.z < -18)continue;
            P pts[8];float depth[8];
            for(int j=0;j<8;j++){
                auto p=rot({(j&1)?.5f:-.5f,(j&2)?.5f:-.5f,(j&4)?.5f:-.5f},u,v);
                depth[j]=p.z+center.z;float perspective=1.f/(1+depth[j]*.038f);
                pts[j]={x+s*(p.x+center.x)*perspective,y+s*(p.y+center.y)*perspective};
            }
            constexpr int index[][4]={{0,1,3,2},{5,4,6,7},{0,2,6,4},{1,5,7,3},{0,4,5,1},{2,3,7,6}};
            C colors[]={0x35ceae,0x396985,0x247591,0x247591,0xdfffa2,0x264461};
            for(int j=0;j<6;j++){
                Face f{}; f.c=tint(colors[j],paper,(i%4)*.035f);
                for(int k=0;k<4;k++){int m=index[j][k];f.p[k]=pts[m];f.depth+=depth[m];}
                auto a=f.p[0],b=f.p[1],c=f.p[2];
                if((b.X-a.X)*(c.Y-a.Y)>(b.Y-a.Y)*(c.X-a.X))faces.push_back(f);
            }
        }
        std::sort(faces.begin(),faces.end(),[](auto &a,auto &b){return a.depth>b.depth;});
        for(auto &f:faces){
            SolidBrush b(rgb(f.c));g.FillPolygon(&b,f.p,4);
            Pen pen(rgb(0xeafff2,220),std::max(1.f,s*.038f));g.DrawPolygon(&pen,f.p,4);
        }
    }
    void gem(const cpe::Gem &gem,float x,float y,float angle,int alpha=255){
        float r=gem.radius*40-1;
        if(!gem.sides){
            disk(x,y,r,ink,alpha);disk(x,y,r-2,gem.rgb,alpha);
        }else{
            for(int j=0;j<gem.sides;j++){
                float a=angle+j*2*pi/gem.sides,b=a+2*pi/gem.sides;
                P v{x+r*std::cos(a),y+r*std::sin(a)},w{x+r*std::cos(b),y+r*std::sin(b)};
                poly({{x,y},v,w},tint(gem.rgb,j%2?ink:paper,.15f),alpha);
                line(v.X,v.Y,w.X,w.Y,2,ink,alpha);
            }
        }
        star(x,y,r*.38f,paper,alpha);
    }
    void hills(const cpe::State &s){
        double camera=s.camera;
        C grass=meadows[s.theme.grass];
        int64_t first=int64_t(std::floor((camera-16)/2))*2;
        for(int64_t n=first;n<=first+32;n+=2){
            float x=640+float(n-camera)*40,y=float(s.terrain.node(n)*40);
            float z=float(s.terrain.node(n+2)*40);
            if(y==620&&z==620&&!s.theme.grass)continue;
            C stone=tint(0x1b5557,0x368674,float(cpe::noise(n)));
            poly({{x-1,y},{x+81,z},{x+81,635},{x-1,635}},0x215752);
            poly({{x,y},{x+80,z},{x+57,z+46},{x+20,y+72}},stone);
            poly({{x+20,y+72},{x+57,z+46},{x+42,z+96}},0x164854,120);
            line(x,y+10,x+80,z+10,16,tint(grass,deep,.4f));
            line(x,y+5,x+80,z+5,10,grass);
            line(x,y,x+80,z,3,tint(grass,paper,.48f));
            for(int j=0;j<6;j++){
                float t=(j+.5f)/6,px=x+80*t,py=y+(z-y)*t;
                float h=3+6*float(cpe::noise(n*3+j));
                line(px-2,py+2,px-4,py-h,2,grass);
                line(px,py+2,px+3,py-4,2,tint(grass,paper,.5f));
                if(h>7.2f){
                    disk(px-4,py-h,3.6f,j%2?paper:0xffb3ca);
                    disk(px-4,py-h,1.6f,0xffb22d);
                }
            }
        }
    }
    void water(const cpe::State &s,float t){
        if(!s.infinite||!s.terrain.depth)return;
        float level=s.terrain.surface()*40;
        C water=lakes[s.theme.water];
        // Clip the lake to the very same segments used by the contact solver.
        std::vector<P> bed;
        int64_t start=int64_t(std::floor((s.camera-16)/2))*2;
        bed.emplace_back(640+float(start-s.camera)*40,0);
        for(int i=0;i<=17;i++){
            auto n=start+2*i;
            bed.emplace_back(640+float(n-s.camera)*40,float(s.terrain.node(n))*40);
        }
        bed.emplace_back(bed.back().X,0);
        GraphicsPath path;path.AddPolygon(bed.data(),int(bed.size()));
        auto saved=g.Save();g.SetClip(&path,CombineModeIntersect);
        grad(0,level,1280,625-level,water,tint(water,deep,.45f),105,185);
        float scroll=float(std::fmod(s.camera*40,160.));
        for(int i=0;i<4*s.terrain.depth;i++){
            float y=level+8+10*i,offset=std::fmod(i*53+t*(12+40*s.terrain.flow)-scroll,160.f);
            for(float x=offset-160;x<1280;x+=160)
                line(x,y,x+12+7*(i%6),y,1.8f,0xe1ffff,82);
        }
        line(0,level+3,1280,level+3,5,water,210);
        line(0,level,1280,level,2.5f,0xeeffff);
        for(auto &[id,p]:s.pieces){
            if(std::abs(p.x-s.camera)>17||cpe::shapes[p.kind].fixed||std::abs(p.y*40-level)>32)continue;
            float x=640+float(p.x-s.camera)*40;
            float wake=std::min(14.f,std::abs(p.vy)*1.8f+std::abs(p.vx)*.8f);
            for(int sign:{-1,1}){
                line(x+sign*13,level+1,x+sign*(28+wake),level+1-wake*.35f,3,paper,215);
                if(wake>4)disk(x+sign*31,level-wake,2.5f,paper,190);
            }
        }
        g.Restore(saved);
    }
    void connection(const cpe::Link &l,const cpe::Part &a,const cpe::Part &b,double camera){
        float x=640+float(a.x-camera)*40,y=a.y*40,X=640+float(b.x-camera)*40,Y=b.y*40;
        if(l.axle){
            line(x,y,X,Y,12,ink);line(x,y,X,Y,7,0xb7d7da);
            return;
        }
        float drop=cpe::sag(l,a,b)*40;
        auto stroke=[&](float width,C c){
            Pen pen(rgb(c),width);
            g.DrawBezier(&pen,x,y,x+(X-x)/3,y+(Y-y+4*drop)/3,
                         X-(X-x)/3,Y+(y-Y+4*drop)/3,X,Y);
        };
        stroke(6,ink);stroke(3,0xffd670);
    }
    void piece(cpe::Kind k,int tintId,float x,float y,float angle,int alpha=255,float scale=1){
        if(k==cpe::Eraser||k>cpe::Wheel)return;
        auto saved=g.Save();g.TranslateTransform(x,y);g.RotateTransform(angle*57.29578f);
        g.ScaleTransform(scale,scale);
        auto s=cpe::shapes[k];float w=s.w*40-2,h=s.h*40-2;
        C c=paint[tintId];
        if(k==cpe::Wheel){
            disk(0,0,30,ink,alpha);ring(0,0,26,3,0x435964,alpha);
            disk(0,0,21,tint(c,ink,.7f),alpha);ring(0,0,20,3,c,alpha);
            for(int i=0;i<6;i++){
                float a=i*pi/3;
                line(0,0,19*std::cos(a),19*std::sin(a),4,c,alpha);
            }
            arc(0,0,26,-40,40,3,paper,alpha);
            disk(0,0,8,ink,alpha);disk(0,0,5,paper,alpha);
        }else if(k==cpe::Orb){
            disk(0,0,19,ink,alpha);disk(0,0,17,tint(c,ink,.25f),alpha);disk(-1,-3,14,c,alpha);
            disk(-6,-8,4,paper,alpha*.86f);ring(0,0,15,1,paper,alpha*.52f);
        }else{
            box(-w/2,-h/2,w,h,4,s.fixed?0x264151:tint(c,ink,.27f),alpha,ink,2);
            box(-w/2+2,-h/2+1,w-4,h-6,3,s.fixed&&k!=cpe::Spring?0x406271:c,alpha);
            line(-w/2+5,-h/2+3,w/2-5,-h/2+3,2,s.fixed?c:paper,alpha*.9f);
            if(k==cpe::Cube){box(-10,-10,20,17,3,tint(c,paper,.26f),alpha);star(0,-1,7,paper,alpha);}
            if(k==cpe::Spring)for(int j=-1;j<=1;j++){
                line(j*20-5,1,j*20,-4,2,ink,alpha);line(j*20,-4,j*20+5,1,2,ink,alpha);
            }
            if(s.fixed)for(int j:{-1,1})disk(j*(w/2-7),1,2,ink,alpha);
        }
        g.Restore(saved);
    }
};
} // namespace art
