#pragma once
#include "game.hpp"

namespace game {
inline void Game::studioScreen(Draw &d){
    using namespace studios;
    auto &s=draft;
    auto tab=s.tab;
    d.grad(0,0,1280,720,0x173d49,deep);
    d.logo(52,50,21);
    d.label(L"THE CUBE INFINITE",90,19,14,green);
    d.label(L"Studios",88,33,33,paper,true,0,255,true);
    const wchar_t *labels[]={L"Themes",L"Terrain",L"Add-ons",L"Maps"};
    for(int i=0;i<4;i++){
        bool active=tab==i;
        button(d,Action(TabSelect+i),264+i*207,25,197,49,labels[i],active?green:0x294f5d,active?ink:paper,18);
    }
    button(d,GoBack,1103,25,145,49,L"Close   Esc",0x294f5d,paper,16);
    d.box(30,100,386,589,19,paper);
    d.label(L"PROJECT NAME",54,122,13,teal);
    d.label(s.typing?L"Enter to finish":L"Click to edit",391,121,14,teal,false,2);
    auto name=account::wide(s.names[tab]);
    targets.push_back({ProjectName,53,148,340,49});
    d.box(53,148,340,49,10,0xe4f1ea,255,s.typing?teal:0,2);
    d.label(name+(s.typing?L"|":L""),67,158,19,ink);
    auto row=[&](int i,const wchar_t *text,const wstring &value,C color=0){
        float y=215+52*i;
        d.label(text,54,y+7,16,ink);
        button(d,Action(Adjust+i*2),192,y,37,36,L"\u2212",0xdeede6,ink,21);
        button(d,Action(Adjust+i*2+1),356,y,37,36,L"+",0xdeede6,ink,21);
        if(color)d.disk(248,y+18,9,color);
        d.label(value,color?302:292,y+7,15,teal,true,1);
    };
    const wchar_t *tones[]={L"Spring",L"Apricot",L"Rose",L"Mint",L"Dusk",L"Lilac"};
    if(tab==Themes){
        auto &p=s.theme;
        row(0,L"Sky",tones[p.sky],skies[p.sky]);
        row(1,L"Horizon",tones[p.light],lights[p.light]);
        row(2,L"Grass",tones[p.grass],meadows[p.grass]);
        row(3,L"Water",tones[p.water],lakes[p.water]);
        d.label(L"Colors apply to the current world.",54,430,16,teal,false);
    }else if(tab==Terrain){
        auto &p=s.land;
        row(0,L"Terrain seed",to_wstring(p.seed));
        row(1,L"Hill height",p.height?to_wstring(p.height)+L" m":L"Flat");
        row(2,L"Hill spacing",to_wstring(p.width)+L" m");
        row(3,L"Water level",p.depth?to_wstring(p.depth)+L" m":L"Dry");
        row(4,L"Current",p.flow?to_wstring(p.flow)+L" m/s":L"Still");
    }else if(tab==Addons){
        auto &p=s.part;
        row(0,L"Shape",p.cut?to_wstring(p.cut+2)+L" sides":L"Circle");
        row(1,L"Radius",to_wstring(p.size)+L" px");
        row(2,L"Density",to_wstring(p.weight/10)+L"."+to_wstring(p.weight%10)+L"x");
        row(3,L"Color",to_wstring(p.color+1)+L" / 6",colors[p.color]);
        if(p.script.empty())row(4,L"Event",account::wide(events[p.event]));
        else{
            d.label(L"Event",54,430,16,ink);
            button(d,EditScript,192,423,201,36,L"Custom script",teal,paper,16);
        }
    }else{
        auto &state=world.state;
        d.label(L"CURRENT WORKSHOP",54,219,14,teal);
        d.label(to_wstring(state.pieces.size())+L" parts   /   "+to_wstring(state.links.size())+L" links",54,247,21);
        d.label(L"Choose Build map to start. Press Esc",54,295,17,ink,false);
        d.label(L"to return here and save to a slot.",54,321,17,ink,false);
        d.label(L"Maps include the theme, terrain,",54,365,17,ink,false);
        d.label(L"water and all distant builds.",54,391,17,ink,false);
        d.label(L"Ctrl+Z undoes loading a map.",54,433,16,teal);
    }
    d.line(53,477,393,477,1,0xb3cfc8);
    d.label(L"LOCAL SLOT   "+to_wstring(s.slots[tab])+L" / 8",54,493,13,teal);
    d.label(s.saved.empty()?L"Empty":account::wide(s.saved),54,516,16);
    button(d,PrevSlot,309,496,38,40,L"\u2039",0xdeede6,ink,21);
    button(d,NextSlot,355,496,38,40,L"\u203a",0xdeede6,ink,21);
    button(d,ReadProject,53,557,156,44,tab==Maps?L"Load map":L"Load preview",0xdeede6,ink,16);
    button(d,ProjectFolder,218,557,175,44,L"Open folder",0xdeede6,ink,16);
    button(d,WriteProject,53,614,340,52,s.overwrite?L"Replace saved project?":tab==Maps?
        L"Save map":tab==Addons?L"Save and equip":L"Save and apply",s.overwrite?0xffc776:green,ink,18);

    d.box(437,100,812,588,19,0x234755);
    d.disk(465,128,5,green);
    d.label(tab==Maps?L"WORKSHOP":tab==Addons?L"CUBE ADDON ENGINE":L"LANDSCAPE PREVIEW",480,118,14,paper);
    d.label(L"@"+account::wide(github.user.substr(0,22)),1226,117,16,green,true,2);
    targets.push_back({Login,960,103,280,46});
    cpe::State sample;
    sample.infinite=true;sample.camera=tab==Terrain?double(s.center):52;
    sample.theme=s.theme;sample.terrain=s.land;
    if(tab==Themes){sample.terrain=cpe::Terrain{};sample.terrain.depth=3;}
    auto &view=s.preview?s.preview->state:tab==Maps?world.state:sample;
    auto saved=d.g.Save();
    d.g.TranslateTransform(443,154);d.g.ScaleTransform(.625f,.625f);
    d.g.SetClip(Rect(0,0,1280,720));
    artboard(d,0,view.theme);
    d.hills(view);
    if(tab==Maps||s.preview){
        for(auto &l:view.links){
            auto &a=view.pieces.at(l.a),&b=view.pieces.at(l.b);
            if(std::abs(a.x-view.camera)<=30&&std::abs(b.x-view.camera)<=30)d.connection(l,a,b,view.camera);
        }
        for(auto &[id,p]:view.pieces){
            if(std::abs(p.x-view.camera)>18)continue;
            float x=float(p.x-view.camera)*40+640;
            if(p.gem.sides>=0)d.gem(p.gem,x,p.y*40,p.angle);
            else d.piece(p.kind,p.tint,x,p.y*40,p.angle);
        }
    }else if(tab==Addons){
        d.disk(640,310,176,deep,182);
        d.ring(640,310,156,2,paper,80);
        d.ring(640,310,120,2,paper,42);
        auto zoom=d.g.Save();d.g.TranslateTransform(640,310);d.g.ScaleTransform(2.35f,2.35f);
        d.gem(s.part.gem(),0,0,calm?-.35f:float(clock)*.35f);
        d.g.Restore(zoom);
        d.box(438,510,404,61,24,deep,233);
        d.label(name,640,521,26,paper,true,1);
    }else if(tab==Themes){
        // A small rope bridge over the sample lake.
        for(float x:{352.f,924.f}){
            float y=view.floorAt(view.camera+(x-640)/40)*40;
            d.line(x,y,x,289,18,deep);
            d.line(x,y,x,291,10,0xb87b59);
            d.disk(x,289,13,deep);d.disk(x,289,7,0xffcf77);
            d.line(x,294,640,390,6,deep);d.line(x,294,640,390,3,0xffcf77);
        }
        for(int n=-2;n<=2;n++)d.piece(cpe::Deck,3,640+n*119,396,0);
        d.piece(cpe::Beam,3,640,324,0);
        for(int x:{600,680}){
            d.line(640,324,x,356,8,deep);d.piece(cpe::Wheel,3,x,356,0);
        }
    }
    if(tab!=Addons||s.preview)d.water(view,calm?0:float(clock));
    d.g.Restore(saved);
    if(tab==Terrain){
        for(int i=-7;i<=7;i++){
            auto n=s.center+2*i;
            float x=843+i*50,y=154+float(s.land.node(n))*25;
            bool hover=s.canvas(mx,my)&&std::abs(mx-x)<25;
            d.disk(x,y,hover?9:6,deep);d.disk(x,y,hover?6:4,s.land.edits.count(n)?green:paper);
        }
        d.box(701,168,284,40,12,deep,214);
        button(d,West,701,168,53,40,L"\u2190",deep,paper,20);
        button(d,East,932,168,53,40,L"\u2192",deep,paper,20);
        d.label(L"X  "+to_wstring(s.center-16)+L" m",843,177,15,paper,true,1);
    }
    const wchar_t *hints[]={L"Sample valley with water at 3 m.",L"Drag to shape hills. Right-click to reset a point.",
        L"Press 8 to place the part. Run and press T for the event.",L"Use Load save in the game to open a map slot."};
    if(tab==Addons){
        auto status=s.preview?L"Stage "+to_wstring(s.playback.next)+L" / "+to_wstring(s.playback.stages.size())+
            L"     "+to_wstring(s.preview->state.pieces.size())+L" parts":L"Press T during play to run the event.";
        d.label(status,461,635,17,paper,false);
        button(d,EditScript,854,620,176,48,s.part.script.empty()?L"Script editor":L"Edit script",0x396471,paper,17);
        button(d,RunScript,1042,620,184,48,s.preview?L"Stop preview":L"Run preview",green,ink,17);
    }else d.label(hints[tab],461,635,17,paper,false);
    if(tab!=Addons)button(d,TryProject,1038,620,188,48,tab==Maps?L"Build map":L"Try in build",green,ink,17);
}
}
