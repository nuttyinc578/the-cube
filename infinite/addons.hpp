#pragma once
#include "loader.hpp"
#include "world.hpp"
#include <cctype>
#include <iterator>
#include <set>
namespace addons {
inline void require(bool x){if(!x)throw std::runtime_error("Invalid add-on");}
inline std::string title(const json &o,const char* k="name"){
    auto s=o.at(k).get<std::string>();
    require(!s.empty()&&s.size()<=42);
    for(unsigned char c:s)require(c>=32&&c<=126);
    return s;
}
inline float number(const json &o,const char* k,float lo,float hi,float fallback){
    auto n=o.value(k,fallback);require(n>=lo&&n<=hi);return n;
}
inline int integer(const json &o,const char* k,int lo,int hi,int fallback){
    auto n=number(o,k,float(lo),float(hi),float(fallback));require(n==int(n));return int(n);
}
struct Item{
    std::string name;
    cpe::Gem gem;
    json data;
};
struct Phase {
    float duration=6,wind=0,gravity=1;
    int count=0;
};
inline std::vector<Phase> compileScript(const std::string &source){
    require(source.size()<=2048);
    std::istringstream input(source);
    std::vector<Phase> phases;
    Phase phase;
    int line=0,total=0;
    float seconds=0;
    bool pending=false;
    auto fail=[&](std::string why){
        throw std::runtime_error("Line "+std::to_string(line)+": "+why);
    };
    auto finish=[&](float duration){
        seconds+=duration;
        if(phases.size()>=16||seconds>30)fail("Use at most 16 stages and 30 seconds.");
        phase.duration=duration;phases.push_back(phase);
        phase.count=0;pending=false;
    };
    for(std::string text;std::getline(input,text);){
        ++line;
        for(unsigned char c:text)if(c!='\t'&&c!='\r'&&(c<32||c>126))fail("Use plain English characters.");
        std::istringstream row(text.substr(0,text.find('#')));
        row.imbue(std::locale::classic());
        std::string verb,extra;float value;
        if(!(row>>verb))continue;
        if(!(row>>value)||!std::isfinite(value)||(row>>extra))fail("Expected a command and one number.");
        if(verb=="wait"){
            if(value<1||value>30)fail("Wait must be 1 to 30 seconds.");
            finish(value);continue;
        }
        if(verb=="spawn"){
            if(value<1||value>32||value!=std::floor(value)||total+value>32)fail("Spawn up to 32 whole parts per script.");
            phase.count+=int(value);total+=int(value);
        }else if(verb=="wind"){
            if(std::abs(value)>2400)fail("Wind must be -2400 to 2400.");
            phase.wind=value;
        }else if(verb=="gravity"){
            if(value< -2||value>3)fail("Gravity must be -2 to 3.");
            phase.gravity=value;
        }else fail("Unknown command. Try spawn, wind, gravity or wait.");
        pending=true;
    }
    if(pending)finish(6);
    if(phases.empty())fail("Add a command or clear the script to use a preset.");
    return phases;
}
struct Playback {
    std::vector<Phase> stages;
    size_t next=0;
    cpe::Gem gem;
    void advance(cpe::World &world){
        auto &p=stages.at(next++);
        world.remaining=p.duration;world.wind=p.wind;world.scale=p.gravity;
        for(int i=0;i<p.count;i++)world.add({cpe::Cube,world.state.camera+(i%10-4.5)*2.8,
            2.f+(i/10)*3,0,0,0,0,i%6,gem});
    }
    void start(cpe::World &world,const std::vector<Phase>& list,cpe::Gem shape){
        stages=list;next=0;gem=shape;advance(world);
    }
    void step(cpe::World &world){
        bool running=world.remaining>0;
        world.step();
        if(running&&world.remaining==0&&next<stages.size())advance(world);
    }
};
struct Event{
    std::string name;
    float duration=0,wind=0,gravity=1;
    int count=0;
    json data;
    std::vector<Phase> stages;
};
struct Pack{
    std::string name;
    std::vector<Item> items;
    std::vector<Event> events;
    static Pack parse(const json &p){
        Pack pack;pack.name=title(p);
        if(p.contains("shapes")){
            auto &list=p.at("shapes");require(list.is_array()&&list.size()<=16);
            for(auto &s:list){
                auto kind=s.value("kind","polygon");require(kind=="polygon"||kind=="circle");
                auto &color=s.at("color");require(color.is_array()&&color.size()==3);
                unsigned rgb=0;
                for(auto &v:color){require(v.is_number_integer()&&v>=0&&v<=255);rgb=rgb*256+v.get<unsigned>();}
                cpe::Gem gem{kind=="circle"?0:integer(s,"sides",3,8,6),
                    number(s,"size",15,58,30)/40,number(s,"weight",.1f,8,1),rgb};
                auto name=title(s);
                pack.items.push_back({name,gem,{{"name",name},{"kind",kind},{"sides",gem.sides},
                    {"size",gem.radius*40},{"weight",gem.weight},{"color",color}}});
            }
        }
        if(p.contains("events")){
            auto &list=p.at("events");require(list.is_array()&&list.size()<=16);
            for(auto &e:list){
                Event v{title(e),number(e,"duration",1,30,6),number(e,"wind",-2400,2400,0),
                    number(e,"gravity_scale",-2,3,1),integer(e,"spawn_count",0,32,0),{}};
                v.data={{"name",v.name},{"duration",v.duration},{"wind",v.wind},
                        {"gravity_scale",v.gravity},{"spawn_count",v.count}};
                if(e.contains("script")){
                    auto source=e.at("script").get<std::string>();
                    v.stages=compileScript(source);
                    v.data["script"]=source;
                }else v.stages.push_back({v.duration,v.wind,v.gravity,v.count});
                pack.events.push_back(v);
            }
        }
        require(!pack.items.empty()||!pack.events.empty());return pack;
    }
    json manifest()const{
        json a=json::array(),b=json::array();
        for(auto &v:items)a.push_back(v.data);
        for(auto &v:events)b.push_back(v.data);
        return {{"name",name},{"shapes",a},{"events",b}};
    }
};

// Read only literals from the old register(api) and Ruby JSON manifest formats.
// Never execute a script, import modules, or accept a path from a peer.
class Literals{
    const std::string &s;
    size_t pos=0;
    void space(){
        while(pos<s.size()){
            if(s[pos]=='#'){while(pos<s.size()&&s[pos]!='\n')pos++;}
            else if(isspace((unsigned char)s[pos]))pos++;
            else break;
        }
    }
    bool take(char c){space();if(pos>=s.size()||s[pos]!=c)return false;pos++;return true;}
    std::string word(){
        space();size_t start=pos;
        while(pos<s.size()&&(isalnum((unsigned char)s[pos])||s[pos]=='_'))pos++;
        require(pos>start);return s.substr(start,pos-start);
    }
    std::string quoted(){
        space();require(pos<s.size());char q=s[pos++];require(q=='"'||q=='\'');
        std::string result;
        while(pos<s.size()&&s[pos]!=q){
            if(s[pos]=='\\'){pos++;require(pos<s.size());}
            result+=s[pos++];
        }
        require(pos<s.size());pos++;return result;
    }
    json object(char end,int depth){
        json o=json::object();
        while(!take(end)){
            space();require(pos<s.size());
            auto key=(s[pos]=='"'||s[pos]=='\'')?quoted():word();
            require(take(':')||take('='));o[key]=value(depth+1);
            if(!take(',')){require(take(end));break;}
        }
        return o;
    }
    json value(int depth){
        require(depth<12);space();require(pos<s.size());
        char c=s[pos];
        if(c=='"'||c=='\'')return quoted();
        if(take('{'))return object('}',depth);
        if(take('[')||take('(')){
            auto a=json::array();char end=c=='['?']':')';
            while(!take(end)){
                a.push_back(value(depth+1));
                if(!take(',')){require(take(end));break;}
            }
            return a;
        }
        size_t i=pos;
        while(pos<s.size()&&std::string("0123456789.-+eE").find(s[pos])!=std::string::npos)pos++;
        require(pos>i);return json::parse(s.substr(i,pos-i));
    }
public:
    explicit Literals(const std::string &src):s(src){}
    json python(){
        json out={{"shapes",json::array()},{"events",json::array()}};
        while((pos=s.find("api.",pos))!=std::string::npos){
            pos+=4;auto k=word();require(take('('));auto info=object(')',0);
            if(k=="about")out["name"]=info.at("name");
            else if(k=="shape"||k=="event")out[k+"s"].push_back(info);
            else throw std::runtime_error("Unknown API");
        }
        return out;
    }
    json ruby(){pos=s.find('{');require(pos!=std::string::npos);return value(0);}
};
inline Pack load(const fs::path &p){
    require(!loader::linked(p)&&fs::file_size(p)<=65536);
    std::ifstream f(p,std::ios::binary);
    std::string body{std::istreambuf_iterator<char>(f),{}};
    if(p.extension()==".py")return Pack::parse(Literals(body).python());
    if(p.extension()==".rb")return Pack::parse(Literals(body).ruby());
    auto bounded=[](int depth,json::parse_event_t,const json&){require(depth<15);return true;};
    return Pack::parse(json::parse(body,bounded));
}
struct Library{
    std::vector<Pack> packs;
    int skipped=0;
    void reload(const fs::path &root,const fs::path &custom){
        packs.clear();skipped=0;
        for(auto &folder:{root/"addons",custom/"addons"}){
            std::vector<fs::path> paths;
            try{
                if(!fs::exists(folder)||loader::linked(folder))continue;
                for(auto &entry:fs::directory_iterator(folder)){
                    auto e=entry.path().extension();
                    if((e==".json"||e==".py"||e==".rb")&&entry.is_regular_file())paths.push_back(entry.path());
                    if(paths.size()==64)break;
                }
            }catch(...){skipped++;}
            std::sort(paths.begin(),paths.end());
            for(auto &path:paths)try{
                auto pack=load(path);
                for(auto &p:packs)require(p.name!=pack.name);
                packs.push_back(std::move(pack));
            }catch(...){skipped++;}
        }
    }
};
}
