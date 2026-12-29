#pragma once
#include "Appearance.h"

namespace edw::corrective {
// Pose-space helpers. Their offsets live in bind units and go through the
// same skinning as the original mesh. They never change clip bone indices.
struct Side {
    float flex{},lift{},reach{},spread{};
    Vec scapula{},lat{},deltoid{};
};
struct Rig {
    Side sides[2]{};
    appearance::Landmarks rest{};
    float gain=1,shoulderGain=1;
    void solve(const lowpoly::Matrices& m,const appearance::Appearance& look,int muscle){
        rest=appearance::shapes[look.body];
        shoulderGain=look.body==0?.78f:1.f;
        gain=(look.body==0?.72f:.94f)+.035f*std::clamp(muscle,0,10);
        auto right=lowpoly::unit(m[4].x),up=lowpoly::unit(m[4].y),back=lowpoly::unit(m[4].z);
        for(int i=0;i<2;++i){
            int arm=i?21:15;
            float sign=i?-1.f:1.f;
            auto axis=lowpoly::unit(m[arm].y);
            auto& s=sides[i];
            // Dot products remove whole-character motion and forearm twist.
            s.flex=anatomy::ease((.98f-lowpoly::dot(axis,lowpoly::unit(m[arm+1].y)))/1.64f);
            s.lift=anatomy::ease((.94f-lowpoly::dot(axis,up))/1.65f);
            s.reach=std::clamp(lowpoly::dot(axis,back),-1.f,1.f);
            s.spread=anatomy::ease((-sign*lowpoly::dot(axis,right)-.15f)/.85f);
            s.scapula={.22f*s.reach+.09f*s.spread,.36f*s.lift,.16f*s.lift-.13f*s.reach};
            s.lat={.12f*s.lift,.21f*s.lift,.08f*s.spread-.06f*s.reach};
            s.deltoid={.12f*s.spread,.19f*s.lift,-.12f*s.reach};
        }
    }
    Vec apply(int bone,Vec local)const{
        if(bone!=4&&bone!=7&&bone!=15&&bone!=16&&bone!=21&&bone!=22)return local;
        Vec q=anatomy::rest(bone,local);
        if(q.y<rest.wrist.y||q.y>rest.shoulder.y+2.3f)return local;
        float x=std::abs(q.x),sign=q.x<0?-1.f:1.f;
        const auto& s=sides[q.x<0];
        Vec d{};
        float dy=rest.shoulder.y-q.y;
        // Shared shoulder field across the arm/torso cut. The blade slides
        // laterally on reach and rises as the upper arm moves overhead.
        if(dy<6.f){
            float rear=anatomy::ease((q.z-.08f)/.95f);
            float blade=appearance::region(x,rest.shoulder.x*.51f,rest.shoulder.x*.5f);
            float flank=appearance::region(x,rest.shoulder.x*.66f,1.24f);
            d=blank::mul(s.scapula,rear*blade*appearance::region(dy,1.24f,2.86f));
            d=blank::add(d,blank::mul(s.lat,rear*flank*appearance::region(dy,3.24f,2.76f)));
            float cap=appearance::region(x,rest.shoulder.x,1.32f)*appearance::region(dy,.43f,2.35f);
            d=blank::add(d,blank::mul(s.deltoid,cap));
        }
        d=blank::mul(d,shoulderGain);
        if(s.flex>0&&x>1.9f){
            // Contract the upper arm along its centerline, expand the
            // anterior belly and retain a smaller counter-volume behind it.
            float h=q.y-rest.elbow.y;
            float length=rest.shoulder.y-rest.elbow.y;
            auto center=blank::mix(rest.elbow,h>=0?rest.shoulder:rest.wrist,
                std::clamp(h>=0?h/length:-h/(rest.elbow.y-rest.wrist.y),0.f,1.f));
            float r=x-center.x,z=q.z-center.z;
            float envelope=anatomy::ease((1.46f-std::abs(r))/.55f)*anatomy::ease((1.76f-std::abs(z))/.7f);
            float drive=envelope*s.flex*gain;
            float belly=appearance::region(h,.47f*length,.46f*length);
            float forearm=appearance::region(h,-1.7f,1.6f);
            float fold=appearance::region(h,0,1.22f);
            d.x+=drive*r*(.16f*belly+.09f*forearm+.07f*fold);
            d.y+=drive*(.47f*length-h)*.14f*belly;
            d.z+=drive*(z*((z<0?.33f:.12f)*belly+.1f*forearm)+.095f*fold);
        }
        d.x*=sign;
        return blank::add(local,blank::mul(d,1.f/16.f));
    }
};
}
