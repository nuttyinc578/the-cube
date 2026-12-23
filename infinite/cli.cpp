#include "loader.hpp"
#include <iostream>
int main(int argc,char **argv){
    try{
        std::string op;
        for(int i=1;i<argc;i++){
            std::string s=argv[i];
            if(s=="--cpeloader"||s=="-cpeloader")continue;
            if(!op.empty())return 2;
            op=s;
        }
        if(op=="--version"||op=="--v"){std::cout<<"CPELoader v3.0\n";return 0;}
        if(op=="--verify") {
            bool ok=loader::verify(loader::root());
            std::cout<<(ok?"Package verified\n":"Package incomplete or changed\n");return ok?0:1;
        }
        loader::Loader l(loader::root(),loader::profile());
        if(op=="--lock"||op=="-LOCK")l.configure(false);
        else if(op=="--unlock")l.configure(true);
        else if(!op.empty()&&op!="--status"){
            std::cerr<<"cpe --cpeloader [--version | --status | --verify | --lock | --unlock]\n";return 2;
        }
        std::cout<<"CPELoader v3.0 / CPE 3.0 / CPE Infinite 1.0-nightly\n"
                 <<(l.intact?"Package verified":"Package changed")<<" / "
                 <<(l.custom?"Custom physics enabled":"Locked")<<"\n";
        if(l.invalid)std::cerr<<"Invalid physics profile. Defaults loaded.\n";
        if(l.custom)std::cout<<(l.dir/"physics.json").u8string()<<"\n";
        return l.intact&&!l.invalid?0:1;
    }catch(...){std::cerr<<"CPELoader could not apply the requested profile. Check files and permissions.\n";return 1;}
}
