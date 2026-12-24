#pragma once
#include "addons.hpp"
#include <commdlg.h>

namespace studios {
enum Tab { Themes, Terrain, Addons, Maps };
constexpr const char *types[]={"theme","terrain","addon","map"};
constexpr const char *defaults[]={"Spring sky","Wild hills","Star stone","My workshop"};
constexpr unsigned colors[]={0x6ee2ab,0xff9075,0x63c6ed,0xffd75d,0xbba0ff,0xff95bd};
constexpr const char *events[]={"Cloud drift","Tailwind","Headwind","Moon jump","Star shower"};

struct Shape {
    int cut=4,size=28,weight=10,color=4,event=3;
    std::string script;
    cpe::Gem gem()const{return {cut?cut+2:0,size/40.f,weight/10.f,colors[color]};}
    json dump()const{return {{"cut",cut},{"size",size},{"weight",weight},{"color",color},{"event",event},{"script",script}};}
    static Shape parse(const json &j){
        Shape result{cpe::field(j,"cut",0,6),cpe::field(j,"size",15,58),cpe::field(j,"weight",1,80),
                cpe::field(j,"color",0,5),cpe::field(j,"event",0,4),j.value("script",std::string{})};
        if(!result.script.empty())addons::compileScript(result.script);
        return result;
    }
    // Feed exactly the same data-only Cube Addon Engine as downloaded packs.
    addons::Pack pack(const std::string &name)const{
        auto g=gem();
        json item={{"name",name},{"kind",cut?"polygon":"circle"},{"sides",g.sides},
                   {"size",size},{"weight",g.weight},{"color",{g.rgb>>16,(g.rgb>>8)&255,g.rgb&255}}};
        json effect={{"name",events[event]},{"duration",6},{"wind",event==1?550:event==2?-550:0},
                     {"gravity_scale",event==0?.15:event==3?-.5:1.},{"spawn_count",event==4?20:3}};
        if(!script.empty()){
            auto first=addons::compileScript(script).front();
            effect={{"name",name+" script"},{"script",script},{"duration",first.duration},
                    {"wind",first.wind},{"gravity_scale",first.gravity},{"spawn_count",first.count}};
        }
        return addons::Pack::parse({{"name",name},{"shapes",{item}},{"events",{effect}}});
    }
};

inline bool allowed(int c){
    return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_';
}
inline void validateName(const std::string &name){
    addons::require(!name.empty()&&name.size()<=18&&name.find_first_not_of(' ')!=name.npos);
    for(unsigned char c:name)addons::require(allowed(c));
}
inline fs::path chooseProject(){
    std::vector<wchar_t> buffer(32768);
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=GetActiveWindow();
    dialog.lpstrTitle=L"Import a Studio project";
    dialog.lpstrFilter=L"The Cube Infinite Studios (*.json)\0*.json\0\0";
    dialog.lpstrFile=buffer.data();
    dialog.nMaxFile=DWORD(buffer.size());
    dialog.Flags=OFN_EXPLORER|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_HIDEREADONLY;
    if(GetOpenFileNameW(&dialog))return fs::path(buffer.data());
    if(CommDlgExtendedError())throw std::runtime_error("File dialog unavailable");
    return {};
}

// Decode the entire project before changing any player state. Only the bounded
// editor fields are used. A file cannot choose paths or supply executable code.
struct Project {
    Tab tab;
    std::string name;
    cpe::Theme theme;
    cpe::Terrain land;
    Shape part;
    int64_t center=52;
    cpe::State map;
    static Project read(const fs::path &path){
        addons::require(_wcsicmp(path.extension().c_str(),L".json")==0&&
            !loader::linked(path)&&!loader::linked(path.parent_path())&&fs::is_regular_file(path));
        constexpr size_t limit=4*1024*1024;
        auto size=fs::file_size(path);
        addons::require(size>0&&size<=limit);
        std::ifstream stream(path,std::ios::binary);
        std::string bytes(size,'\0');
        addons::require(bool(stream.read(bytes.data(),size))&&stream.peek()==EOF);
        auto bounded=[](int depth,json::parse_event_t,const json&){addons::require(depth<16);return true;};
        auto f=json::parse(bytes,bounded);
        addons::require(f.at("studio")==1);
        Project p;
        p.name=addons::title(f);validateName(p.name);
        auto &data=f.at("content");
        auto &type=f.at("type");
        if(type=="map"){
            p.tab=Maps;p.map=cpe::State::parse(data);addons::require(p.map.infinite);
        }else if(type=="theme"){
            p.tab=Themes;p.theme=cpe::Theme::parse(data);
        }else if(type=="terrain"){
            p.tab=Terrain;p.land=cpe::Terrain::parse(data);
            if(data.contains("center")){
                auto &v=data.at("center");
                addons::require(v.is_number_integer()&&v>=-1000000000000LL&&v<=1000000000000LL);
                p.center=v.get<int64_t>();addons::require(p.center%2==0);
            }
        }else if(type=="addon"){
            p.tab=Addons;p.part=Shape::parse(data);
        }else throw std::runtime_error("Unknown project type");
        return p;
    }
};
struct Draft {
    Tab tab=Themes;
    int slots[4]={1,1,1,1};
    std::string names[4];
    bool typing=false,replace=false,overwrite=false;
    std::string saved;
    int64_t center=52;
    bool sculpting=false,erase=false;
    std::unique_ptr<cpe::World> preview;
    addons::Playback playback;
    double elapsed=0;
    cpe::Theme theme;
    cpe::Terrain land;
    Shape part;
    void start(const cpe::State &world){
        theme=world.theme;land=world.terrain;typing=overwrite=sculpting=false;
        center=world.camera==16?52:2*std::llround(world.camera*.5);
        for(int i=0;i<4;i++)if(names[i].empty())names[i]=defaults[i];
    }
    bool canvas(float x,float y)const{
        return tab==Terrain&&x>=443&&x<=1243&&y>=300&&y<=575;
    }
    bool sculpt(float x,float y){
        if(!canvas(x,y))return true;
        int64_t n=center+2*std::llround((x-843)/50);
        if(erase)land.edits.erase(n);
        else if(land.edits.size()<cpe::Terrain::maxEdits||land.edits.count(n))
            land.edits[n]=std::clamp(int(std::round((541.5f-y)/6.25f)),0,28);
        else return false;
        return true;
    }
    void character(int c){
        if(!typing||!allowed(c))return;
        auto &name=names[tab];
        if(replace){name.clear();replace=false;}
        if(name.size()<18&&(c!=' '||!name.empty()))name+=char(c);
    }
    fs::path path(const fs::path &dir)const{
        auto folder=dir/(tab==Addons?"addons":"studios");
        return folder/("studio-"+std::string(types[tab])+"-"+std::to_string(slots[tab])+".json");
    }
    json file(const fs::path &dir)const{
        auto target=path(dir);
        addons::require(!loader::linked(target.parent_path()));
        auto f=loader::read(target,tab==Maps?4194304:65536);
        addons::require(f.at("studio")==1&&f.at("type")==types[tab]);
        validateName(addons::title(f));
        return f;
    }
    void inspect(const fs::path &dir){
        typing=overwrite=false;saved.clear();
        try{
            if(fs::exists(path(dir)))saved=addons::title(file(dir));
        }catch(...){saved="Unavailable";}
    }
    void shiftSlot(const fs::path &dir,bool forward){
        int &slot=slots[tab];
        slot=(slot+(forward?0:6))%8+1;
        inspect(dir);
    }
    void adjust(int row,int by){
        auto cycle=[by](int &v,int lo,int hi,int step=1){
            v+=step*by;
            if(v>hi)v=lo;
            if(v<lo)v=hi;
        };
        if(tab==Themes){
            int *swatches[]={&theme.sky,&theme.light,&theme.grass,&theme.water};
            if(row<4)cycle(*swatches[row],0,5);
        }else if(tab==Terrain){
            if(row==0)cycle(land.seed,0,999);
            if(row==1)cycle(land.height,0,7);
            if(row==2)cycle(land.width,6,24,2);
            if(row==3)cycle(land.depth,0,8);
            if(row==4)cycle(land.flow,-6,6);
        }else if(tab==Addons){
            if(row==0)cycle(part.cut,0,6);
            if(row==1)cycle(part.size,15,58);
            if(row==2)cycle(part.weight,1,80);
            if(row==3)cycle(part.color,0,5);
            if(row==4)cycle(part.event,0,4);
        }
    }
    json project(const cpe::State &world)const{
        auto &name=names[tab];
        validateName(name);
        json result=tab==Addons?part.pack(name).manifest():json::object();
        result["studio"]=1;result["type"]=types[tab];result["name"]=name;
        result["content"]=tab==Themes?theme.dump():tab==Terrain?land.dump():
                          tab==Addons?part.dump():world.dump();
        if(tab==Terrain)result["content"]["center"]=center;
        return result;
    }
};
}
