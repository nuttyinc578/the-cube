#pragma once
#include "game.hpp"
#include "studio_screen.hpp"
namespace game {
void Game::button(Draw &d,Action a,float x,float y,float w,float h,const wstring &s,C c,C fg,float size){
    Hit b{a,x,y,w,h};targets.push_back(b);bool hover=b.contains(mx,my);
    d.box(x,y+3,w,h,12,ink,52);
    d.box(x,y,w,h,12,hover?tint(c,c==deep?0x559493:teal,.14f):c,255,hover?teal:0,2);
    d.label(s,x+w*.5f,y+(h-size*1.37f)*.5f-1,size,fg,true,1);
}
inline void fade(Draw &d,Bitmap &image,float amount){
    ColorMatrix matrix{};
    for(int i=0;i<5;i++)matrix.m[i][i]=i==3?amount:1;
    ImageAttributes attr;attr.SetColorMatrix(&matrix);
    d.g.DrawImage(&image,Rect(0,0,1280,720),0,0,1280,720,UnitPixel,&attr);
}
void Game::artboard(Draw &d,int which,cpe::Theme theme){
    int key=which+4*(theme.sky+6*theme.light);
    if(background!=key){
        previous=std::move(scenery);changedAt=clock;
        scenery=std::make_unique<Bitmap>(1280,720,PixelFormat32bppPARGB);
        Draw scene(*scenery);scene.landscape(which==3,which%3,theme);background=key;
    }
    if(previous&&which<3&&!calm&&clock-changedAt<.8){
        d.g.DrawImage(previous.get(),0,0);
        fade(d,*scenery,ease(float(clock-changedAt)/.8f));
    }else{previous.reset();d.g.DrawImage(scenery.get(),0,0);}
}
void Game::cinematic(Draw &d,float t){
    d.grad(0,0,1280,720,0x080e24,0x3c2269);
    float fracture=ease((t-2.3f)/2.8f),opening=ease((t-3.2f)/3);
    for(int i=0;i<(calm?110:380);i++){
        float a=i*2.398f,r=std::fmod(31.f*i+(calm?5:45)*t*opening,780.f);
        float X=640+std::sin(a)*r,Y=336+std::cos(a)*r*.73f;
        d.line(X,Y,X+std::sin(a)*(1+opening*r*.028f),Y+std::cos(a)*(1+opening*r*.022f),.6f+i%3*.4f,
               i%2?0xadeaff:0xf8c6ef,80+i%175);
    }
    if(t<5.5f){
        for(int i=0;i<11;i++){
            float x=640,y=334;
            for(int j=0;j<10;j++){
                float a=i*.5712f+.41f*std::sin(i+j*8.f),r=24+42*fracture;
                float X=x+std::cos(a)*r,Y=y+std::sin(a)*r;
                float opacity=ease((t-1.55f-j*.127f)/.4f)*(1-opening);
                d.line(x,y,X,Y,9,0xa566ed,int(60*opacity));
                d.line(x,y,X,Y,2,0xf7e4ff,int(255*opacity));x=X;y=Y;
            }
        }
    }
    d.portal(640,336,202*opening,t*(calm?.25f:1.6f),true);
    if(t<6.3f)d.crystal(640,326+8*std::sin(t*2),58-22*opening,t,fracture*(2.3f+10*opening)+ease((t-5)/1.3f)*70);
    if(opening>.3f){
        float k=ease((opening-.3f)/.7f);
        d.shard(640,332+9*std::sin(t*2),118*k,7*std::sin(t*2),0x54ffe6);
        d.star(640,316,26*k,paper);
        for(int j=0;j<6;j++){
            float a=j*pi/3+t;d.shard(640+std::cos(a)*117,334+std::sin(a)*100,k*20,a*57,paint[j]);
        }
    }
    d.rect(0,0,1280,57,0x070e1b);d.rect(0,635,1280,85,0x070e1b);
    d.label(L"THE CUBE   /   PROLOGUE",45,19,14,0xb6d2e5);
    d.label(t<2.4f?L"THE CUBE BETA":t<4.9f?L"FRACTURE":t<8.6f?L"CATASTROPHIC RIFT":L"THE CUBE INFINITE",
            640,647,25,paper,true,1);
    d.label(t<2.4f?L"One last world held inside four walls.":t<4.9f?L"The walls are giving way.":t<8.6f?
        L"The Universe Crystal Vault is open.":L"Beyond the rift, spring begins.",640,682,16,0xc8dee6,false,1);
    d.rect(0,717,1280*std::min(t/11.f,1.f),3,green);
    button(d,Skip,1106,11,138,34,L"Skip    Esc",0x21334a,paper,14);
}
void Game::home(Draw &d,float t){
    artboard(d,3);
    if(!calm)d.petals(t);
    d.logo(61,51,18);
    d.label(L"THE CUBE BETA",94,32,18,ink,true);
    d.label(L"7.0.0-nightly.5",94,55,14,teal);
    button(d,Login,1004,29,235,45,github.user.empty()?L"GitHub account":L"@"+account::wide(github.user.substr(0,18)),paper,ink,16);
    d.box(79,138,201,33,16,teal);
    d.label(L"SPRING UPDATE    /    05",180,145,14,paper,true,1);
    d.label(L"THE CUBE",72,174,75,ink,true,0,255,true);
    d.label(L"INFINITE",68,242,112,ink,true,0,255,true);
    d.label(L"Bloomfield Valley",81,396,25,teal);
    d.label(L"A physics playground beyond the Crystal Vault.",82,436,19,ink,false);
    float yy=324+8*std::sin(t*1.55f);
    d.disk(884,596,129+7*std::sin(t*1.55f),0x20585c,74,.083f);
    d.portal(887,318,177,t,false);
    d.crystal(887,yy,56,t,.045f+.041f*std::sin(t*1.53f));
    for(int i=0;i<16;i++){
        float a=i*2.399f+t*.13f;
        d.star(888+248*std::cos(a),314+218*std::sin(a),8+4*std::sin(t*2+i),paper);
    }
    button(d,Start,82,491,215,62,ready?L"Resume    \u2192":L"Play    \u2192",deep,paper,23);
    button(d,Construct,312,491,191,62,L"Build mode",green,ink,20);
    button(d,Infinity,82,569,267,41,world.state.infinite?L"\u221e   Infinite Mode    ON":L"\u221e   Infinite Mode    OFF",
           world.state.infinite?teal:paper,world.state.infinite?paper:ink,16);
    button(d,Restore,361,569,142,41,L"Load save",paper,ink,16);
    button(d,BrowseProject,518,569,184,41,L"Import project",paper,ink,16);
    button(d,Multi,518,491,184,62,L"Multiplayer",teal,paper,20);
    d.rect(0,648,1280,72,deep,240);
    button(d,Movie,32,663,194,40,L"Replay the rift",0x254452,paper,15);
    button(d,Info,236,663,154,40,L"Controls",0x254452,paper,15);
    button(d,Options,400,663,185,40,L"Settings",0x254452,paper,15);
    button(d,Mods,595,663,244,40,L"Add-ons",0x254452,paper,15);
    button(d,EditConfig,849,663,250,40,!loader.intact?L"Package changed":loader.invalid?L"Invalid CPE profile":
        loader.custom?L"CPELoader 3.0   /   Custom":L"CPELoader 3.0   /   Locked",0x254452,paper,15);
    button(d,Quit,1110,663,135,40,L"Exit",0x254452,paper,15);
}
void Game::sandbox(Draw &d,float t){
    auto &s=world.state;
    int biome=int(std::fmod(std::abs(std::floor(s.camera/64)),3.));
    artboard(d,calm?0:biome,s.infinite?s.theme:cpe::Theme{});
    if(!calm)d.petals(t,float(std::fmod(s.camera*8,1400.)));
    if(s.infinite){
        double sector=std::floor(s.camera/32);
        for(int k=-1;k<2;k++){
            float x=640+float((sector*32+16+k*32-s.camera)*40.);
            if(x<-220||x>1500)continue;
            bool open=world.vortex>0 && std::abs(world.vaultX-(sector*32+16+k*32))<.1;
            float energy=open?ease(std::min(world.vortex,3-world.vortex)*2):0;
            d.portal(x,305,78+(calm?15:43)*energy,calm?t*.22f:t,false);
            if(open&&!calm)for(int i=0;i<32;i++){
                float a=i*.3927f+t*3,rr=136.f+32.f*std::sin(i+t*2);
                d.star(x+rr*std::sin(a),305+rr*std::cos(a),5+i%7,0xffffff,int(energy*160));
            }
            d.shard(x,303+8*std::sin(t*2),48,3*std::sin(t),paint[(int(std::fmod(std::abs(sector+k),6.)))]);
            d.disk(x,586,64,teal,55,.06f);
        }
    }
    if(s.infinite)d.hills(s);
    if(build){
        d.rect(0,0,1280,620,0xe3fff8,64);
        float offset=float(std::fmod(s.camera*40,40.));
        for(int i=-1;i<=33;i++)d.line(i*40-offset,0,i*40-offset,620,1,ink,46);
        for(int i=0;i<=15;i++)d.line(0,i*40,1280,i*40,1,ink,46);
    }
    for(auto &l:s.links){
        auto &a=s.pieces.at(l.a),&b=s.pieces.at(l.b);
        if(std::abs(a.x-s.camera)>30||std::abs(b.x-s.camera)>30)continue;
        d.connection(l,a,b,s.camera);
    }
    for(auto &[id,p]:s.pieces){
        if(std::abs(p.x-s.camera)>18)continue;
        float x=640+float(p.x-s.camera)*40;
        if(!cpe::shapes[p.kind].fixed)d.disk(x,s.floorAt(p.x)*40,21,ink,60,.18f);
        if(p.gem.sides>=0)d.gem(p.gem,x,p.y*40,p.angle);
        else d.piece(p.kind,p.tint,x,p.y*40,p.angle);
        if(id==world.follow||id==world.hand.id||id==world.second.id)d.ring(x,p.y*40,32,2,paper);
    }
    d.water(s,calm||build||paused?0:t);
    if(!calm)for(auto &p:world.sparks)d.star(640+float(p.x-s.camera)*40,p.y*40,3+p.life*5,paint[p.tint],int(255*std::min(1.f,p.life*2)));
    if(build&&my>=(s.infinite?146:74)&&my<620&&selection!=cpe::Eraser){
        double gx=std::round(wx()*2)*.5;
        float gy=std::round(my/20)*.5f,x=640+float(gx-s.camera)*40;
        if(linking()){
            if(s.pieces.count(anchor)){
                auto &a=s.pieces.at(anchor);
                float ax=640+float(a.x-s.camera)*40;
                d.line(ax,a.y*40,mx,my,5,ink,190);
                d.line(ax,a.y*40,mx,my,2,0xffdc82);
                d.ring(ax,a.y*40,14,3,0xffdc82);
            }
            if(int id=world.at(wx(),wy())){
                auto &b=s.pieces.at(id);
                d.ring(640+float(b.x-s.camera)*40,b.y*40,16,3,paper);
            }
        }else if(selection==cpe::Buggy){
            float y=40*std::min(gy,std::min(s.floorAt(gx-1),s.floorAt(gx+1))-1.5f);
            d.piece(cpe::Beam,color,x,y,0,166);
            for(int i:{-1,1})d.piece(cpe::Wheel,color,x+i*40,y+30,0,166);
        }else{
            auto p=world.fit({Kind(selection),gx,gy,rotation*pi/8+(selection==cpe::Ramp?-.392699f:0),
                              0,0,0,color,jewel&&shape()?*shape():cpe::Gem{}});
            if(p.gem.sides>=0)d.gem(p.gem,x,p.y*40,p.angle,140);
            else d.piece(p.kind,color,640+float(p.x-s.camera)*40,p.y*40,p.angle,140);
        }
    }
    if(role&&peerHere){
        d.ring(peerX,peerY,10,3,deep);d.ring(peerX,peerY,8,3,green);
        float tx=std::min(peerX+12,1182.f);
        d.box(tx,peerY,76,26,8,deep);d.label(role==1?L"Guest":L"Host",tx+38,peerY+3,14,green,true,1);
    }
    if(auto p=current()){
        if(shape()&&!(build&&s.infinite))button(d,Jewel,300,93,203,39,L"8   "+account::wide(p->items[item].name.substr(0,18)),jewel?green:deep,jewel?ink:paper,14);
        if(!build&&role!=2&&event<p->events.size())
            button(d,Weather,535,147,210,36,world.remaining>0?L"Event running":L"T   "+account::wide(p->events[event].name.substr(0,18)),teal,paper,14);
    }
    d.box(18,15,1244,55,16,deep,247);
    button(d,Menu,27,23,92,38,editor?L"Editor":role?L"Leave":L"Home",0x284959,paper,15);
    button(d,Mode,129,23,120,38,build?L"Build   B":L"Play   B",green,ink,16);
    button(d,Run,259,23,131,38,build||paused?L"Run   Space":L"Pause   Space",paper,ink,15);
    if(editor)button(d,Restart,400,23,164,38,L"Clear parts",0x284959,paper,15);
    else button(d,Infinity,400,23,164,38,s.infinite?L"\u221e  Infinite on   I":L"Infinite off   I",s.infinite?green:0x284959,s.infinite?ink:paper,15);
    button(d,Gravity,574,23,153,38,s.gravity>0?L"Gravity   \u2193   G":s.gravity<0?L"Gravity   \u2191   G":L"Zero G   G",0x284959,paper,15);
    button(d,Undo,737,23,86,38,L"Undo",0x284959,paper,15);
    button(d,Redo,833,23,86,38,L"Redo",0x284959,paper,15);
    button(d,Save,929,23,83,38,L"Save",0x284959,paper,15);
    button(d,Restore,1022,23,83,38,editor?L"Copy save":L"Load",0x284959,paper,15);
    button(d,Info,1115,23,138,38,L"Controls   H",0x284959,paper,15);
    const wchar_t *districts[]={L"Bloomfield Valley",L"Apricot Ridge",L"Violet Basin"};
    d.box(26,86,256,59,12,paper,226);
    d.label(role?(wstring(online?L"Online":L"LAN")+(role==1?L"   /   Hosting":L"   /   Guest")):wstring(districts[biome]),42,93,17);
    d.label((s.infinite?L"X "+to_wstring((long long)std::round(s.camera-16))+L" m":L"CPE 3.0")+L"    /    "+to_wstring(s.pieces.size())+L" parts",42,118,14,teal);
    if(s.infinite&&!build&&!paused)
        button(d,Vault,513,91,116,43,world.vortex>0?L"Rift active":L"V   Vortex",world.vortex>0?green:deep,world.vortex>0?ink:paper,15);
    if(s.infinite)button(d,Water,build?734:638,build?90:91,build?115:120,build?49:43,
        s.terrain.depth?L"U  WPE "+to_wstring(s.terrain.depth)+L"m":L"U   Water",
        s.terrain.depth?0x17618c:deep,paper,16);
    if(s.infinite&&build){
        const wchar_t *tools[]={L"9   Wheel",L"J   String",L"K   Axle",L"L   Buggy"};
        for(int i=0;i<4;i++){
            int tool=int(cpe::Wheel)+i;
            bool active=selection==tool;
            button(d,Action(Tool+tool),294+i*110,90,103,49,tools[i],active?green:deep,active?ink:paper,16);
        }
    }else if(s.infinite){
        button(d,Drive,768,91,80,43,s.drive>0?L"W  \u2192":s.drive<0?L"W  \u2190":L"W  Roll",
               s.drive?green:deep,s.drive?ink:paper,16);
    }
    d.box(858,86,391,59,12,paper,228);
    d.label(build?(linking()?(anchor?L"Click the second part":L"Click the first part"):L"BUILD    /    Physics paused"):
            paused?L"PAUSED    /    Space to resume":s.infinite?L"PLAY    /    B to build a contraption":L"PLAY    /    Drag and throw",876,93,16);
    const wchar_t *hint=selection==cpe::StringTool?L"String up to 12 m     Esc  Cancel":
        selection==cpe::AxleTool?L"Connect a wheel to a beam within 3 m":
        selection==cpe::Buggy?L"Click to place    Space  Run    W  Drive":
        selection==cpe::Wheel?L"K  Attach axle    Space  Run    W  Drive":L"R  Rotate     C  Color     Right-click  Erase";
    d.label(build?hint:s.infinite?L"A D  Travel     F  Follow     Home  Return":L"Click  Drop     E  Blast     Q  Pull     B  Build",876,117,14,teal);
    d.box(18,635,1244,74,15,deep,249);
    bool showGem=build&&s.infinite&&shape();
    const wchar_t *names[]={L"Cube",L"Orb",L"Beam",L"Platform",L"Ramp",L"Spring",L"Eraser"};
    for(int i=0;i<7;i++){
        float x=29+(showGem?125:142)*i; Hit hit{Action(Tool+i),x,644,showGem?119.f:134.f,56};targets.push_back(hit);
        bool chosen=!jewel&&selection==i;
        d.box(x,644,hit.w,56,11,chosen?green:hit.contains(mx,my)?0x426375:0x274755);
        if(i<6)d.piece(Kind(i),color,x+29,672,i==4?-.39f:0,255,i<2?.69f:i==5?.46f:.32f);
        else{d.line(x+19,665,x+37,680,4,0xff8793);d.line(x+37,665,x+19,680,4,0xff8793);}
        d.label(to_wstring(i+1),x+49,650,12,chosen?teal:0xb2d2cf);
        d.label(names[i],x+48,668,15,chosen?ink:paper);
    }
    if(showGem)button(d,Jewel,904,644,119,56,L"8   Add-on",jewel?green:0x274755,jewel?ink:paper,15);
    d.label(L"COLOR    C",1044,647,13,paper);
    for(int i=0;i<6;i++){
        targets.push_back({Action(ColorPick+i),1040.f+i*34,666,32,32});
        d.disk(1056+i*34,683,11,paint[i]);if(i==color)d.ring(1056+i*34,683,14,2,paper);
    }
}
void Game::panel(Draw &d){
    d.rect(0,0,1280,720,0x071727,160);
    d.box(277,81,726,568,28,ink,80);d.box(277,73,726,568,28,paper);
    d.logo(333,131,21);
    const wchar_t *title=page==Compatibility?L"Enable Infinite Mode?":page==Settings?L"Settings":page==Packs?L"Add-ons":page==Lobby?L"Multiplayer":page==Pause?L"Workshop paused":page==Help?L"How to play":page==Account?L"GitHub account":
                      page==Clear?L"Clear this world?":page==Custom?L"CPELoader 3.0":editor?L"Copy game save?":L"Load workshop";
    d.label(editor&&page==Account?L"The Cube Infinite Studios":title,374,101,37,ink,true,0,255,true);
    d.line(327,177,953,177,1,0xbad4cd);
    auto row=[&](float y,const wstring &a,const wstring &b){
        d.label(a,328,y,17,teal);d.label(b,562,y,17,ink,false);
    };
    auto action=[&](Action a,float y,const wstring &s,C c=deep){button(d,a,329,y,622,51,s,c,c==deep?paper:ink,18);};
    auto exit=[&](){action(GoBack,552,editor&&page==Account?L"Exit Studios    Esc":L"Back    Esc",0xdfeee5);};
    if(page==Compatibility){
        d.box(328,194,624,73,13,0xffedbf);
        d.disk(360,230,17,0xffc450);d.label(L"!",360,212,24,ink,true,1);
        d.label(L"Check your PC before continuing.",392,203,18);
        d.label(L"Generating terrain and moving parts may slow down the game.",392,232,16,ink,false);
        d.label(L"HARDWARE",330,292,13,teal);
        d.label(L"MINIMUM",465,292,13,teal);
        d.label(L"THIS PC",788,292,13,teal);
        bool ok=true;
        for(int i=0;i<4;i++){
            auto &r=hardware[i];float y=322+i*42;
            d.line(329,y-5,951,y-5,1,0xd2e2d9);
            d.label(r.name,330,y,17);d.label(r.minimum,465,y,17,ink,false);
            d.disk(794,y+12,5,r.matched?0x2e9a67:0xe39822);
            d.label(r.result,809,y,16,r.matched?teal:0x97521c);
            ok&=r.matched;
        }
        d.label(ok?L"This PC meets the listed requirements.":L"Review the highlighted hardware before enabling Infinite Mode.",
                330,501,17,ok?teal:0x97521c);
        button(d,GoBack,329,552,258,51,L"Cancel    Esc",0xdfeee5,ink,17);
        button(d,Confirm,599,552,352,51,ok?L"Enable Infinite Mode    Enter":L"Continue anyway    Enter",green,ink,17);
    }else if(page==Settings){
        action(Mute,199,sound.muted?L"Sound    /    Off":L"Sound    /    On");
        action(Display,262,full?L"Display    /    Full screen    F11":L"Display    /    Windowed    F11");
        action(Limit,325,slow?L"Frame limit    /    30 fps":L"Frame limit    /    60 fps");
        action(Calm,388,calm?L"Reduced effects    /    On":L"Reduced effects    /    Off",calm?green:deep);
        action(Infinity,451,world.state.infinite?L"Infinite Mode    /    On":L"Infinite Mode    /    Off",world.state.infinite?green:deep);
        d.label(L"Explore hills, float parts in water and build moving contraptions.",640,514,15,teal,false,1);
        exit();
    }else if(page==Packs){
        action(TogglePack,195,enabled?L"Add-ons    /    On":L"Add-ons    /    Off",enabled?green:deep);
        auto p=current();
        action(NextPack,257,L"Pack    /    "+(p?account::wide(p->name):wstring(L"Select a pack"))+L"    >");
        if(p&&!p->items.empty())action(NextItem,319,L"8    /    "+account::wide(p->items[item].name)+L"    >");
        if(p&&!p->events.empty())action(NextEvent,381,L"T    /    "+account::wide(p->events[event].name)+L"    >");
        row(446,to_wstring(library.packs.size())+L" loaded    /    "+to_wstring(library.skipped)+L" skipped",L"8 selects a part. T starts an event.");
        button(d,Folder,329,483,305,49,L"Open add-ons folder");
        button(d,Reload,646,483,305,49,L"Reload packs");
        exit();
    }else if(page==Lobby){
        d.label(L"Build together in Infinite physics",328,196,24);
        d.label(L"Online uses Iroh test relays. LAN hosts announce nearby rooms.",328,235,16,teal,false);
        if(!waiting){
            button(d,NetHost,329,275,221,51,L"Host online",green,ink,18);
            button(d,Host,562,275,188,51,L"Host LAN");
            button(d,FindRoom,762,275,189,51,L"Find LAN",0xdfeee5,ink);
        }
        d.label(waiting?L"Private invitation":L"Paste an online invite or type a LAN code    /    Ctrl+V",330,349,17,teal);
        d.box(329,381,622,54,12,0xdfeee5);
        auto shortCode=code.size()>32?code.substr(0,14)+" ... "+code.substr(code.size()-10):code;
        d.label(code.empty()?(waiting?L"Connecting...":L"Invite or address : port : PIN"):account::wide(shortCode),640,393,20,ink,true,1);
        if(!waiting)action(Join,450,L"Join workshop    /    Enter");
        else if(!code.empty())action(CopyInvite,450,L"Copy invitation    /    Ctrl+C",green);
        d.label(account::wide(status),640,514,16,teal,false,1);
        if(waiting)action(Leave,552,L"Cancel    Esc");else exit();
    }else if(page==Help){
        row(196,L"Click    /    Drag",L"Drop a part or throw an existing one");
        row(231,L"B    /    Space",L"Build on a grid or run the simulation");
        row(266,L"1 – 7    /    R    /    C",L"Choose a part, rotate it or change color");
        row(301,L"Right-click    /    Ctrl+Z",L"Erase a part or undo the last edit");
        row(336,L"E    /    Q    /    G",L"Blast, pull or change gravity");
        row(371,editor?L"Esc    /    A D    /    Shift":L"I    /    A D    /    Shift",editor?L"Return to editor, travel or move faster":L"Enable Infinite, travel or move faster");
        row(406,L"F    /    Home",L"Follow a part or return to the first valley");
        row(441,L"Ctrl+S    /    Ctrl+L",editor?L"Choose a map slot or copy a game save":L"Save or load your local workshop");
        row(476,L"9    /    J    /    K    /    L",L"Wheel, string, axle or buggy in Infinite Mode");
        d.label(L"W   Drive     U   Water depth     V   Vortex     Esc   Pause     M   Sound     F11   Full screen",328,516,15,teal,false);
        exit();
    }else if(page==Pause){
        action(Continue,207,L"Back to the workshop",green);
        if(!role){
            button(d,Save,329,274,305,51,L"Save workshop");button(d,Restart,646,274,305,51,L"Clear all parts");
            button(d,Options,329,341,305,51,L"Settings");button(d,Mods,646,341,305,51,L"Add-ons");
        }else{
            if(role==1)action(Save,274,L"Save shared workshop");
            d.label(L"The host controls travel, time, add-ons and saves.",640,350,17,teal,false,1);
        }
        action(Info,408,L"Controls");
        action(Menu,475,role?L"Leave room":L"Main menu");
    }else if(page==Account){
        auto &a=github;
        d.label(a.user.empty()?(editor?L"GitHub account required":L"Guest player"):L"@"+account::wide(a.user),328,198,a.user.size()>28?19:25,ink);
        d.label(account::wide(a.status),328,246,17,teal,false);
        if(!loader.intact){
            d.label(L"Package changed. Reinstall the verified download for sign-in.",328,304,18,ink,false);
        }else if(a.task){
            if(!a.code.empty()){
                d.label(account::wide(a.code),640,281,42,teal,true,1);
                d.label(L"Enter the code only at github.com/login/device.",640,353,17,ink,false,1);
                d.label(L"Check the app name before approving.",640,381,16,ink,false,1);
                action(Open,425,L"Open GitHub in browser",green);
            }
            action(Cancel,490,L"Cancel sign-in");
        }else if(!a.user.empty()){
            d.label(a.saved?L"Remembered in Windows Credential Manager.":L"Signed in for this session only.",328,295,18,ink,false);
            d.label(L"Signing out removes this game's saved sign-in from this PC.",328,332,17,ink,false);
            if(editor)action(Create,373,L"Continue to editor    Enter",green);
            action(Switch,433,L"Sign out and switch account");action(SignOut,493,L"Sign out and forget");
        }else if(a.saved){
            d.label(L"A saved sign-in exists on this PC. Retry or remove it.",328,307,18,ink,false);
            action(VerifyAgain,383,L"Retry saved sign-in",green);action(SignOut,452,L"Forget saved account");
        }else{
            d.label(editor?L"Link GitHub with The Cube Beta to start creating.":L"Play as a guest, or connect your public GitHub identity.",328,286,18,ink,false);
            d.label(L"Authorize in your browser. No repository access requested.",328,321,17,ink,false);
            action(Remember,374,a.remember?L"[x]   Remember this account":L"[  ]   Remember this account",a.remember?green:0xdfeee5);
            d.label(L"If selected, Windows Credential Manager stores this sign-in.",333,436,16,teal,false);
            action(Connect,482,L"Sign in with GitHub");
        }
        exit();
    }else if(page==Custom){
        row(208,L"Engine",L"CPE 3.0    /    120 Hz");
        row(254,L"Extension",L"CPE Infinite 1.0-nightly");
        row(300,L"Package",loader.intact?L"Files match the manifest":L"Changed or incomplete");
        d.label(L"Unlock to load a local physics.json preset for spring force",329,367,18,ink,false);
        d.label(L"and Infinite mode. Lock to restore the built-in defaults.",329,396,18,ink,false);
        if(loader.intact)action(Confirm,471,loader.custom?L"Lock and restore defaults":L"Unlock and apply local preset",green);
        exit();
    }else if(page==Load&&!editor){
        button(d,Confirm,329,195,290,51,L"Load saved workshop",green,ink,17);
        button(d,BrowseProject,631,195,320,51,L"Import Studio project   Ctrl+O",deep,paper,17);
        d.label(L"LOCAL PROJECTS",329,275,14,teal);
        button(d,NextType,329,306,285,49,draft.tab==studios::Maps?L"Map    >":draft.tab==studios::Themes?L"Theme    >":L"Terrain    >");
        button(d,PrevSlot,638,306,54,49,L"\u2039",0xdfeee5,ink,22);
        button(d,NextSlot,897,306,54,49,L"\u203a",0xdfeee5,ink,22);
        d.label(L"Slot  "+to_wstring(draft.slots[draft.tab])+L" / 8",795,317,19,ink,true,1);
        if(!draft.saved.empty())action(ImportProject,373,L"Load    /    "+account::wide(draft.saved));
        else d.label(L"Empty slot",640,387,18,teal,true,1);
        d.label(L"Maps replace this scene. Themes and terrain change the current world.",329,456,17,ink,false);
        d.label(L"Drop a Studio JSON here or browse for a file. Ctrl+Z undoes world edits.",329,490,16,teal,false);
        exit();
    }else{
        d.label(page==Load?L"Edit a copy of the game's saved workshop?":L"Remove all parts, including distant builds?",329,246,21,ink);
        d.label(L"Your saved file stays on disk. Ctrl+Z reverses this action.",329,302,18,teal,false);
        action(Confirm,463,page==Load?L"Copy save":L"Clear all parts",green);exit();
    }
}
void Game::render(Draw &d){
    targets.clear();
    if(page==Intro){
        float t=float(clock-start);
        cinematic(d,t);
        if(t>9){
            Bitmap next(1280,720,PixelFormat32bppPARGB);
            auto hits=targets;
            {Draw blend(next);home(blend,float(clock));}
            targets=std::move(hits);
            fade(d,next,ease((t-9)/2));
        }
        return;
    }
    bool inGame=page==Play||page==Pause||((page==Help||page==Load||page==Clear||page==Settings||page==Packs)&&(back==Play||back==Pause));
    if(page==Compatibility)inGame=beforeWarning==Play||back==Pause||back==Play;
    if(page==Studio)studioScreen(d);
    else if(editor&&!inGame)artboard(d,2);
    else if(inGame)sandbox(d,float(clock));else home(d,float(clock));
    if(page!=Play&&page!=Home&&page!=Studio){targets.clear();panel(d);}
    if(clock<noticeEnd){
        float y=page==Play?548.f:8.f;
        d.box(356,y,568,46,16,teal);d.label(notice,640,y+10,17,paper,true,1);
    }
}
}
