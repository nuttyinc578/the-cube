#include "loader.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>

using Args=std::vector<std::string>;
static void help(){
    std::cout<<"CPE 3.0  /  Infinite 1.0 nightly  /  CPELoader v3.0\n"
               "  status           Show the active physics profile\n"
               "  verify           Verify the installed game and CPE files\n"
               "  unlock | lock    Enable a custom profile or restore defaults\n"
               "  spring 5..32     Set spring speed in the unlocked profile\n"
               "  infinite on|off  Set the unlocked profile's start mode\n"
               "  folder           Locate the CPE sources and profile\n"
               "  version | help | exit\n"
               "Use cpe --shell for interactive mode. Restart the game after changing settings.\n";
}
static int execute(const Args &args){
    std::string op;
    fs::path root=loader::root();
    Args values;
    for(size_t i=0;i<args.size();i++){
        auto s=args[i];
        if(s=="--cpeloader"||s=="-cpeloader")continue;
        if(s=="-connect"||s=="--connect"){
            if(++i==args.size()||!fs::equivalent(root,fs::u8path(args[i])))
                throw std::runtime_error("Connect to this Infinite game directory.");
            continue;
        }
        if(op.empty()){
            if(s.rfind("--",0)==0)s.erase(0,2);
            op=s=="-LOCK"?"lock":s;
        }else values.push_back(s);
    }
    if(values.size()!=(op=="spring"||op=="infinite"?1u:0u)){
        help();return 2;
    }
    if(op=="version"||op=="v"){std::cout<<"CPELoader v3.0\n";return 0;}
    if(op=="help"||op=="-h"){help();return 0;}
    if(op=="folder"){
        std::cout<<(root/"cpe").u8string()<<"\n"<<loader::profile().u8string()<<"\n";return 0;
    }
    if(op=="verify"){
        bool ok=loader::verify(root);
        std::cout<<(ok?"Package verified":"Package incomplete or changed")<<"\n";return ok?0:1;
    }
    loader::Loader l(root,loader::profile());
    if(op=="lock"||op=="unlock")l.configure(op=="unlock");
    else if(op=="spring"||op=="infinite"){
        if(!l.intact||!l.custom||l.invalid)throw std::runtime_error("Unlock a valid profile first.");
        auto cfg=l.cfg;
        auto v=values.front();
        if(op=="spring"){
            size_t consumed=0;
            cfg.spring=std::stof(v,&consumed);
            if(consumed!=v.size()||!(cfg.spring>=5&&cfg.spring<=32))
                throw std::runtime_error("Spring speed must be between 5 and 32.");
        }else{
            if(v!="on"&&v!="off")throw std::runtime_error("Use infinite on or infinite off.");
            cfg.infinite=v=="on";
        }
        loader::write(l.dir/"physics.json",{{"infinite",cfg.infinite},{"springSpeed",cfg.spring}});
        l.cfg=cfg;
    }else if(!op.empty()&&op!="status"){help();return 2;}
    std::cout<<"CPELoader v3.0 / CPE 3.0 / CPE Infinite 1.0-nightly\n"
             <<(l.intact?"Package verified":"Package changed")<<" / "
             <<(l.custom?"Custom physics enabled":"Locked")<<"\n"
             <<"Spring speed "<<l.cfg.spring<<" / Infinite "<<(l.cfg.infinite?"on":"off")<<"\n";
    if(l.invalid)std::cerr<<"Invalid physics profile. Defaults loaded.\n";
    return l.intact&&!l.invalid?0:1;
}
static int run(const Args &args){
    try{return execute(args);}
    catch(const std::exception &e){std::cerr<<"CPE: "<<e.what()<<"\n";return 1;}
}
int main(int argc,char **argv){
    DWORD mode;
    if((argc==2&&std::string(argv[1])=="--shell")||
       (argc==1&&GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode))){
        help();
        std::string line;
        while(std::cout<<"cpe> "<<std::flush,std::getline(std::cin,line)){
            Args args;std::string s;std::istringstream input(line);
            while(input>>std::quoted(s))args.push_back(s);
            if(args.empty())continue;
            if(args.front()=="quit"||args.front()=="exit")break;
            if(args.front()=="cpe")args.erase(args.begin());
            run(args);
        }
        return 0;
    }
    return run(Args(argv+1,argv+argc));
}
