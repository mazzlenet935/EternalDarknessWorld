#include "StudioZones.h"
#include "EterDocument.h"
#include "EASEditor.h"
#include <iostream>
using namespace edw;
int main(int argc,char** argv)try{
    using eter::Document;using eter::require;
    require(argc==2);
    identity::Catalog bank(argv[1]);
    for(size_t body=0;body<lowpoly::bodyCount;++body){
        creator::Snapshot src{};src.look.body=body;src.extra.race="Elfo de la luna";src.extra.skinMaterial=1;
        src.extra.rgb=12345;src.extra.hairRGB=0x334455;src.extra.zones[gizmo::ShoulderR].values[0]=.1f;
        gizmo::setHidden(src.extra,gizmo::Toe5L,true);
        std::ostringstream out;require(creator::writeModel(out,src));
        Document d;eter::character(d,out.str());
        auto raw=d.encode("ECC");auto restored=Document::parse(raw,"ECC");
        restored.fields.at("skin.rgb")="111";
        std::istringstream in(eter::character(restored));creator::Snapshot result;require(creator::readModel(in,result,bank));
        src.extra.rgb=111;require(src.extra==result.extra&&result.look.body==body);
        for(auto broken:{raw.substr(0,raw.size()-4),raw.substr(0,raw.size()-4)+"skin.rgb = 2\nEND\n",std::string("ETER EAL 1\nEND\n")}){
            bool failed=false;try{Document::parse(broken,"ECC");}catch(...){failed=true;}require(failed);
        }
    }
    for(int i=0;i<studioZones::count;++i){
        int z=studioZones::zone(i);int b=studioZones::driver(z);
        require(gizmo::native(z)&&b>=0&&b<eas::base);
        for(int j=0;j<i;++j)require(z!=studioZones::zone(j));
    }
    Document d;d.add("data","one\ntwo\n");d.add("empty","");d.add("media","00feff");
    for(auto type:{"EAL","EAS","EW","USER"}){
        auto copy=Document::parse(d.encode(type),type);require(copy.fields==d.fields&&copy.decode("media").size()==3);
    }
    std::cout<<"Eter documents and "<<studioZones::count<<" studio zones passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
