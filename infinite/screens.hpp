#pragma once
#include "game.hpp"
namespace game {
void Game::button(Draw &d,Action a,float x,float y,float w,float h,const wstring &s,C c,C fg,float size){
    Hit b{a,x,y,w,h};targets.push_back(b);bool hover=b.contains(mx,my);
    d.box(x,y+3,w,h,12,ink,52);
    d.box(x,y,w,h,12,hover?tint(c,c==deep?0x559493:teal,.14f):c,255,hover?teal:0,2);
    d.label(s,x+w*.5f,y+(h-size*1.37f)*.5f-1,size,fg,true,1);
}
void Game::artboard(Draw &d,int which){
    if(background!=which){
        scenery=std::make_unique<Bitmap>(1280,720,PixelFormat32bppPARGB);
        Draw scene(*scenery);scene.landscape(which==3,which%3);background=which;
    }
    d.g.DrawImage(scenery.get(),0,0);
}
void Game::cinematic(Draw &d,float t){
    d.grad(0,0,1280,720,0x080e24,0x3c2269);
    float fracture=ease((t-2.3f)/2.8f),opening=ease((t-3.2f)/3);
    for(int i=0;i<380;i++){
        float a=i*2.398f,r=std::fmod(31.f*i+45*t*opening,780.f);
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
    d.portal(640,336,202*opening,t*1.6f,true);
    if(t<6.3f)d.crystal(640,326+8*std::sin(t*2),58-22*opening,t,fracture*(2.3f+10*opening)+ease((t-5)/1.3f)*70);
    if(opening>.3f){
        float k=ease((opening-.3f)/.7f);
        d.shard(640,332+9*std::sin(t*2),118*k,7*std::sin(t*2),0x54ffe6);
        d.star(640,316,26*k,paper);
        for(int j=0;j<6;j++){
            float a=j*pi/3+t;d.shard(640+std::cos(a)*117,334+std::sin(a)*100,k*20,a*57,paint[j]);
        }
    }
    if(t>9.25f){float a=ease((t-9.25f)/1.75f);d.disk(640,336,900*a,0xcdfff3,int(a*255));}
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
    d.petals(t);
    d.logo(61,51,18);
    d.label(L"THE CUBE BETA",94,32,18,ink,true);
    d.label(L"7.0.0-nightly.1",94,55,14,teal);
    button(d,Login,1004,29,235,45,github.user.empty()?L"GitHub account":L"@"+account::wide(github.user.substr(0,18)),paper,ink,16);
    d.box(79,138,201,33,16,teal);
    d.label(L"SPRING UPDATE    /    01",180,145,14,paper,true,1);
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
    button(d,Infinity,82,569,267,41,world.state.infinite?L"\u221e   Infinite physics    ON":L"\u221e   Infinite physics    OFF",
           world.state.infinite?teal:paper,world.state.infinite?paper:ink,16);
    button(d,Restore,361,569,142,41,L"Load save",paper,ink,16);
    d.rect(0,648,1280,72,deep,240);
    button(d,Movie,32,663,225,40,L"Replay Catastrophic Rift",0x254452,paper,15);
    button(d,Info,267,663,130,40,L"Controls",0x254452,paper,15);
    button(d,Mute,407,663,119,40,sound.muted?L"Sound off":L"Sound on",0x254452,paper,15);
    d.label(world.state.infinite?L"CPE Infinite 1.0-nightly":L"CPE 3.0",825,672,16,green,true,2);
    button(d,EditConfig,849,663,250,40,!loader.intact?L"Package changed":loader.invalid?L"Invalid CPE profile":
        loader.custom?L"CPELoader 3.0   /   Custom":L"CPELoader 3.0   /   Locked",0x254452,paper,15);
    button(d,Quit,1110,663,135,40,L"Exit",0x254452,paper,15);
}
void Game::sandbox(Draw &d,float t){
    auto &s=world.state;
    int biome=int(std::fmod(std::abs(std::floor(s.camera/64)),3.));
    artboard(d,biome);
    d.petals(t,float(std::fmod(s.camera*8,1400.)));
    if(s.infinite){
        double sector=std::floor(s.camera/32);
        for(int k=-1;k<2;k++){
            float x=640+float((sector*32+16+k*32-s.camera)*40.);
            if(x<-220||x>1500)continue;
            bool open=world.vortex>0 && std::abs(world.vaultX-(sector*32+16+k*32))<.1;
            d.portal(x,305,open?121:78,open?t*4:t,open);
            if(open)for(int i=0;i<32;i++){
                float a=i*.3927f+t*3,rr=136.f+32.f*std::sin(i+t*2);
                d.star(x+rr*std::sin(a),305+rr*std::cos(a),5+i%7,0xffffff);
            }
            d.shard(x,303+8*std::sin(t*2),48,3*std::sin(t),paint[(int(std::fmod(std::abs(sector+k),6.)))]);
            d.disk(x,586,64,teal,55,.06f);
        }
    }
    if(build){
        d.rect(0,0,1280,620,0xe3fff8,64);
        float offset=float(std::fmod(s.camera*40,40.));
        for(int i=-1;i<=33;i++)d.line(i*40-offset,0,i*40-offset,620,1,ink,46);
        for(int i=0;i<=15;i++)d.line(0,i*40,1280,i*40,1,ink,46);
    }
    for(auto &[id,p]:s.pieces){
        if(std::abs(p.x-s.camera)>18)continue;
        float x=640+float(p.x-s.camera)*40;
        if(!cpe::shapes[p.kind].fixed)d.disk(x,620,21,ink,60,.18f);
        d.piece(p.kind,p.tint,x,p.y*40,p.angle);
        if(id==world.follow||id==world.heldId)d.ring(x,p.y*40,32,2,paper);
    }
    for(auto &p:world.sparks)d.star(640+float(p.x-s.camera)*40,p.y*40,3+p.life*5,paint[p.tint],int(255*std::min(1.f,p.life*2)));
    if(build&&my>=74&&my<620&&selection!=cpe::Eraser){
        d.piece(Kind(selection),color,640+float(std::round(wx()*2)*.5-s.camera)*40,std::round(my/20)*20,
                rotation*pi/8+(selection==cpe::Ramp?-.392699f:0),140);
    }
    d.box(18,15,1244,55,16,deep,247);
    button(d,Menu,27,23,92,38,L"Home",0x284959,paper,15);
    button(d,Mode,129,23,120,38,build?L"Build   B":L"Play   B",green,ink,16);
    button(d,Run,259,23,131,38,build||paused?L"Run   Space":L"Pause   Space",paper,ink,15);
    button(d,Infinity,400,23,164,38,s.infinite?L"\u221e  Infinite on   I":L"Infinite off   I",s.infinite?green:0x284959,s.infinite?ink:paper,15);
    button(d,Gravity,574,23,153,38,s.gravity>0?L"Gravity   \u2193   G":s.gravity<0?L"Gravity   \u2191   G":L"Zero G   G",0x284959,paper,15);
    button(d,Undo,737,23,86,38,L"Undo",0x284959,paper,15);
    button(d,Redo,833,23,86,38,L"Redo",0x284959,paper,15);
    button(d,Save,929,23,83,38,L"Save",0x284959,paper,15);
    button(d,Restore,1022,23,83,38,L"Load",0x284959,paper,15);
    button(d,Info,1115,23,138,38,L"Controls   H",0x284959,paper,15);
    const wchar_t *districts[]={L"Bloomfield Valley",L"Apricot Ridge",L"Violet Basin"};
    d.box(26,86,256,59,12,paper,226);
    d.label(districts[biome],42,93,17);
    d.label((s.infinite?L"X "+to_wstring((long long)std::round(s.camera-16))+L" m":L"CPE 3.0")+L"    /    "+to_wstring(s.pieces.size())+L" parts",42,118,14,teal);
    if(s.infinite&&!build&&!paused)
        button(d,Vault,522,91,236,43,world.vortex>0?L"Rift active":L"Crystal vortex    V",world.vortex>0?green:deep,world.vortex>0?ink:paper,16);
    d.box(858,86,391,59,12,paper,228);
    d.label(build?L"BUILD    /    Physics paused":paused?L"PAUSED    /    Space to resume":L"PLAY    /    Drag and throw",876,93,16);
    d.label(build?L"R  Rotate     C  Color     Right-click  Erase":s.infinite?L"A D  Travel     F  Follow     Home  Return":L"Click  Drop     E  Blast     Q  Pull     B  Build",876,117,14,teal);
    d.box(18,635,1244,74,15,deep,249);
    const wchar_t *names[]={L"Cube",L"Orb",L"Beam",L"Platform",L"Ramp",L"Spring",L"Eraser"};
    for(int i=0;i<7;i++){
        float x=29+142*i; Hit hit{Action(Tool+i),x,644,134,56};targets.push_back(hit);
        bool chosen=selection==i;
        d.box(x,644,134,56,11,chosen?green:hit.contains(mx,my)?0x426375:0x274755);
        if(i<6)d.piece(Kind(i),color,x+29,672,i==4?-.39f:0,255,i<2?.69f:i==5?.46f:.32f);
        else{d.line(x+19,665,x+37,680,4,0xff8793);d.line(x+37,665,x+19,680,4,0xff8793);}
        d.label(to_wstring(i+1),x+59,650,12,chosen?teal:0xb2d2cf);
        d.label(names[i],x+58,668,15,chosen?ink:paper);
    }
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
    const wchar_t *title=page==Pause?L"Workshop paused":page==Help?L"How to play":page==Account?L"GitHub account":
                      page==Clear?L"Clear this world?":page==Custom?L"CPELoader 3.0":L"Open saved workshop?";
    d.label(title,374,101,37,ink,true,0,255,true);
    d.line(327,177,953,177,1,0xbad4cd);
    auto row=[&](float y,const wstring &a,const wstring &b){
        d.label(a,328,y,17,teal);d.label(b,562,y,17,ink,false);
    };
    auto action=[&](Action a,float y,const wstring &s,C c=deep){button(d,a,329,y,622,51,s,c,c==deep?paper:ink,18);};
    auto exit=[&](){action(GoBack,552,L"Back    Esc",0xdfeee5);};
    if(page==Help){
        row(196,L"Click    /    Drag",L"Drop a part or throw an existing one");
        row(231,L"B    /    Space",L"Build on a grid or run the simulation");
        row(266,L"1 – 7    /    R    /    C",L"Choose a part, rotate it or change color");
        row(301,L"Right-click    /    Ctrl+Z",L"Erase a part or undo the last edit");
        row(336,L"E    /    Q    /    G",L"Blast, pull or change gravity");
        row(371,L"I    /    A D    /    Shift",L"Enable Infinite, travel or move faster");
        row(406,L"F    /    Home",L"Follow a part or return to the first valley");
        row(441,L"Ctrl+S    /    Ctrl+L",L"Save or load your local workshop");
        row(476,L"Esc    /    M    /    F11",L"Pause menu, mute or toggle full screen");
        d.label(L"In Infinite, press V for a vortex or drag with the middle button to travel.",328,516,15,teal,false);
        exit();
    }else if(page==Pause){
        action(Continue,207,L"Back to the workshop",green);action(Save,274,L"Save workshop");
        action(Restart,341,L"Clear all parts");action(Info,408,L"Controls");
        action(Menu,475,L"Main menu");d.label(L"The workshop stays open while you visit the menu.",640,564,16,teal,false,1);
    }else if(page==Account){
        auto &a=github;
        d.label(a.user.empty()?L"Guest player":L"@"+account::wide(a.user),328,198,a.user.size()>28?19:25,ink);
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
            action(Switch,391,L"Sign out and switch account",green);action(SignOut,462,L"Sign out and forget");
        }else if(a.saved){
            d.label(L"A saved sign-in exists on this PC. Retry or remove it.",328,307,18,ink,false);
            action(VerifyAgain,383,L"Retry saved sign-in",green);action(SignOut,452,L"Forget saved account");
        }else{
            d.label(L"Play as a guest, or connect your public GitHub identity.",328,286,18,ink,false);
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
    }else{
        d.label(page==Load?L"Replace the current scene with your saved workshop?":L"Remove all parts, including distant builds?",329,246,21,ink);
        d.label(L"Your saved file stays on disk. Ctrl+Z reverses this action.",329,302,18,teal,false);
        action(Confirm,463,page==Load?L"Load workshop":L"Clear all parts",green);exit();
    }
}
void Game::render(Draw &d){
    targets.clear();
    if(page==Intro){cinematic(d,float(clock-start));return;}
    bool inGame=page==Play||page==Pause||((page==Help||page==Load||page==Clear)&&(back==Play||back==Pause));
    if(inGame)sandbox(d,float(clock));else home(d,float(clock));
    if(page!=Play&&page!=Home){targets.clear();panel(d);}
    if(clock<noticeEnd){
        float y=page==Play?548.f:8.f;
        d.box(356,y,568,46,16,teal);d.label(notice,640,y+10,17,paper,true,1);
    }
}
}
