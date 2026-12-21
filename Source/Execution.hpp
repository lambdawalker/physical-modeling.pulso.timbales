// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include <string>
#include <cctype>
#include <pm/play/execution_model.hpp>
namespace chispa::execution {
constexpr int modelStart=total+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1));
constexpr int first=modelStart+pm::model::count;
enum Field { X,Y,XVar,YVar,Rotation,Shape,Face,Velocity,VelocityVar,Fixed,
    Angle,AngleVar,ContactPoint,Speed,Direction,Follow,WithdrawOn,WithdrawAfter,Withdraw,
    Grip,GripVar,HandX,HandY,HandArea,CloseOn,CloseDelay,CloseTime,CloseCurve,
    ReleaseOn,ReleaseDelay,ReleaseTime,Remaining,ReleaseCurve,Action,Fields };
using Spec=pm::execution::Spec;
inline constexpr const char* surfaces[]={"Head","Rim","Shell"};
inline constexpr const char* shapes[]={"Ellipse","Rectangle"};
inline constexpr const char* curves[]={"Linear","Fast","S-curve"};
inline constexpr const char* velocities[]={"From MIDI","Fixed"};
inline constexpr const char* actions[]={"Strike","Choke / press"};
inline constexpr const char* contacts[]={"Tip","Shoulder","Shaft"};
inline constexpr Spec specs[]={
 {"X","",0,127,64,0,"x",1,XVar},{"Y","",0,127,31,0,"y",1,YVar},
 {"X variation","%",0,100,8,0,"xVariation"},{"Y variation","%",0,100,5,0,"yVariation"},
 {"Area angle","deg",0,179,0,0,"rotation"},{"Area shape","",0,1,0,0,"shape",1,-1,shapes,2},{"Surface","",0,2,0,0,"face",1,-1,surfaces,3},
 {"Velocity","",1,127,110,1,"velocity",1,VelocityVar,nullptr,0,false,Fixed},{"Velocity variation","%",0,100,0,1,"velocityVariation"},{"Velocity source","",0,1,0,1,"velocitySource",1,-1,velocities,2},
 {"Stick angle","deg",0,75,0,1,"angle",1,AngleVar},{"Angle variation","%",0,100,0,1,"angleVariation"},{"Stick contact","",0,2,0,1,"contact",1,-1,contacts,3},
 {"Tangential speed","cm/s",0,300,0,2,"speed"},{"Travel direction","deg",0,359,0,2,"direction"},{"Follow-through","m/s2",0,200,0,2,"follow"},
 {"Withdraw stick","",0,1,1,2,"withdrawOn",1,-1,nullptr,0,true},{"Withdraw after","ms",0,120,0,2,"withdrawAfter"},{"Withdrawal","m/s2",0,200,100,2,"withdrawal"},
 {"Hand pressure","%",0,100,0,3,"grip",1,GripVar},{"Pressure variation","%",0,100,0,3,"gripVariation"},{"Hand X","",0,127,64,3,"handX"},{"Hand Y","",0,127,64,3,"handY"},{"Hand area","%",1,100,50,3,"handArea"},
 {"Close hand","",0,1,0,3,"closeOn",1,-1,nullptr,0,true},{"Closing delay","ms",0,500,0,3,"closeDelay"},{"Closing time","ms",0,800,18,3,"closeTime"},{"Closing curve","",0,2,2,3,"closeCurve",1,-1,curves,3},
 {"Release hand","",0,1,1,4,"releaseOn",1,-1,nullptr,0,true},{"Release delay","ms",0,500,0,4,"releaseDelay"},{"Release time","ms",0,800,65,4,"releaseTime"},{"Remaining pressure","%",0,100,0,4,"remaining"},{"Release curve","",0,2,2,4,"releaseCurve",1,-1,curves,3},
 {"Action","",0,1,0,1,"action",1,-1,actions,2}};
static_assert(std::size(specs)==Fields);
inline const char* choice(int f,int v){auto& s=specs[f];return s.choices?s.choices[std::clamp(v,0,s.choiceCount-1)]:nullptr;}
inline constexpr const char* groups[]={"Strike position","Stick contact","Stick motion","Hand / closing","Release"};
constexpr int nameWords=8,words=Fields+nameWords,layoutWords=128+nameWords;
constexpr int layoutStart=1+16*words,size=layoutStart+8*layoutWords;
enum Material {Mass,Diameter,Flex,Friction,Restitution,Materials};
constexpr int materialStart=first+size,end=materialStart+Materials;
inline constexpr Spec materialSpecs[]={
 {"Stick mass","g",10,100,45,0,"stick_mass"},{"Stick diameter","mm",5,25,14,0,"stick_diameter"},
 {"Stick flex","%",0,100,20,0,"stick_flex"},{"Contact friction","%",0,100,30,0,"stick_friction"},
 {"Restitution","%",0,85,45,0,"stick_restitution"}};
inline int id(int p,int f){return first+1+p*words+f;}
inline int layoutId(int l,int f){return first+layoutStart+(l-5)*layoutWords+f;}
inline float clean(int i,float v){
 if(i>=materialStart&&i<end){auto s=materialSpecs[i-materialStart];return float(std::isfinite(v)?std::clamp(double(v),s.lo,s.hi):s.initial);}
 if(!std::isfinite(v))return 0;
 int j=i-first;
 if(j==0)return std::clamp(std::round(v),0.f,8.f);
 if(j<1||j>=size)return 0;
 if(j<layoutStart){int f=(j-1)%words;return f<Fields?float(std::clamp(double(std::round(v)),0.,specs[f].hi+1)):std::clamp(std::round(v),0.f,16777215.f);}
 return std::clamp(std::round(v),0.f,(j-layoutStart)%layoutWords<128?209.f:16777215.f);
}
inline double curve(double u,int k){u=std::clamp(u,0.,1.);return k==1?1-std::pow(1-u,3):k==2?u*u*(3-2*u):u;}
struct Recipe {
 double v[Fields];Recipe(){for(int f=0;f<Fields;f++)v[f]=specs[f].initial;}
 double operator[](int f)const{return v[f];}
 bool enabled(int f)const{
  if(v[Action]&&f<=Withdraw)return false;
  if(f>=CloseDelay&&f<=CloseCurve)return v[CloseOn]!=0;
  if(f>=ReleaseDelay&&f<=ReleaseCurve)return v[ReleaseOn]!=0;
  if(f==Velocity)return !v[Action]&&v[Fixed];
  if(f>=WithdrawAfter&&f<=Withdraw)return !v[Action]&&v[WithdrawOn];
  if(f>=VelocityVar&&f<=WithdrawOn)return !v[Action];
  return true;
 }
 void set(int f,double x){if(f>=0&&f<Fields&&std::isfinite(x))v[f]=std::clamp(std::round(x),specs[f].lo,specs[f].hi);}
 void project(){
  auto projectPoint=[&](int x,int y){pm::play::Profile p{};p.v[pm::play::X]=int(v[x]);p.v[pm::play::Y]=int(v[y]);p.project(pm::play::Chispa);v[x]=p[pm::play::X];v[y]=p[pm::play::Y];};
  if(!v[Face])projectPoint(X,Y);
  projectPoint(HandX,HandY);
 }

 void samplePosition(pm::dsp::Performance& rng){
  project();double cx=v[X],cy=v[Y],a=v[Rotation]*.017453292519943295,c=std::cos(a),s=std::sin(a),rx=v[XVar]*1.27,ry=v[YVar]*1.27;
  for(int j=0;j<32;j++){
   double u=rx?rng.draw():0,w=ry?rng.draw():0;if(!v[Shape]&&u*u+w*w>1)continue;
   int x=int(std::round(cx+c*u*rx-s*w*ry)),y=int(std::round(cy+s*u*rx+c*w*ry));
   if(x<0||x>127||y<0||y>127||(!v[Face]&&pm::play::Profile::radius(x,y)>1))continue;
   double dx=c*(x-cx)+s*(y-cy),dy=c*(y-cy)-s*(x-cx);
   if(std::abs(dx)>rx+(rx?1e-8:.501)||std::abs(dy)>ry+(ry?1e-8:.501))continue;
   if(!v[Shape]&&rx&&ry&&dx*dx/(rx*rx)+dy*dy/(ry*ry)>1.00000001)continue;
   v[X]=x;v[Y]=y;break;
  }
 }
 double pressure(double ms,double initial=0)const{
  double target=v[Grip]*.01,closeEnd=v[CloseOn]?v[CloseDelay]+v[CloseTime]:0;
  if(v[CloseOn]&&ms<closeEnd)return ms<v[CloseDelay]?initial:initial+(target-initial)*curve(v[CloseTime]?(ms-v[CloseDelay])/v[CloseTime]:1,int(v[CloseCurve]));
  if(!v[ReleaseOn]||ms<closeEnd+v[ReleaseDelay])return target;
  return target*(1+(v[Remaining]*.01-1)*curve(v[ReleaseTime]?(ms-closeEnd-v[ReleaseDelay])/v[ReleaseTime]:1,int(v[ReleaseCurve])));
 }
};
// Named techniques are recipes only: no name or gesture reaches the solver.
inline Recipe preset(int art){
 Recipe q;
 switch(art){
 case Center:q.set(Y,64);q.set(XVar,6);q.set(YVar,6);break;
 case Edge:q.set(Y,10);q.set(YVar,2);break;
 case Rimshot:q.set(Face,1);q.set(Y,122);q.set(ContactPoint,1);q.set(Angle,15);break;
 case Cascara:q.set(Face,2);q.set(Y,58);q.set(Shape,1);q.set(XVar,16);q.set(YVar,8);q.set(ContactPoint,2);break;
 case Rim:q.set(Face,1);q.set(Y,52);q.set(XVar,10);q.set(YVar,4);break;
 case Muted:q.set(Y,27);q.set(Grip,85);q.set(ReleaseOn,0);break;
 case Choke:q.set(Action,1);q.set(Grip,100);q.set(CloseOn,1);q.set(ReleaseOn,0);break;
 default:break;
 }return q;
}
inline void decode(const float* d,char* s){int n=0;for(int i=0;i<nameWords;i++){unsigned w=unsigned(d[i]);for(int j=0;j<3;j++,w>>=8)if((w&255)>=32&&(w&255)<127)s[n++]=char(w&255);}s[n]=0;}
struct Book:pm::play::Book {
 const float* extra;
 const float* physical;
 pm::execution::Schema schema(int=0)const{return {specs,Fields,groups,5,{X,Y,XVar,YVar,Rotation,Shape,Face},Action,"A strike is surface, stick motion and hand pressure. Shared profiles affect every assigned key."};}
 pm::execution::Surface surface(int part,int face)const{
  using pm::execution::SurfaceShape;
  pm::execution::Surface result;
  if(face==0)result.shape=SurfaceShape::disk;
  if(face==1){
   const int body=physical?std::clamp(int(physical[Body]),0,int(std::size(pairs))-1):int(defaults[Body]);
   const double radius=pairs[body].diameter[std::clamp(part,0,1)]/15.;
   result.shape=SurfaceShape::annulus;
   result.innerRadius=(radius-.038)/(radius+.048);
   result.radialDirection=-1; // High Y reaches the rolled lip beside the head.
   // Art wraps rim angle as 2*pi*(.75-X). The map is world X / -Z.
   result.angleOffset=1.5707963267948966;
  }
  return result;
 }
 std::string partName(int part)const{return parts[std::clamp(part,0,1)];}
 int profileCount()const{return 16;}int layoutCount()const{return 13;}
 pm::execution::Preview preview(const Recipe& q)const{
  double duration=std::max(100.,(q[CloseOn]?q[CloseDelay]+q[CloseTime]:0)+(q[ReleaseOn]?q[ReleaseDelay]+q[ReleaseTime]:0));
  pm::execution::Preview result{"Hand pressure", "Time (ms)", "Pressure (%)",duration,100};
  for(int n=0;n<=100;n++)result.points.push_back({duration*n/100,q.pressure(duration*n/100)*100});
  return result;
 }
 int layout()const{return extra[0]?4+int(extra[0]):pm::play::Book::layout();}
 int routeId(int l,int n)const{return l<5?base+keys+l*128+n:layoutId(l,n);}
 pm::play::Route routeAt(int l,int n)const{
  if(n<0||n>127)return {};
  if(l<5){// Base routing needs only a different layout selector.
   int code=int(data[keys+l*128+n]);if(code)return code==1?pm::play::Route{-2}:((code-2)/16<slots?pm::play::Route{(code-2)/16,(code-2)%16}:pm::play::Route{-2});
   if(l==0){int art=action(n);return art>=0?pm::play::Route{art/strokes,art%strokes}:pm::play::Route{};}
   auto b=static_cast<const pm::play::Book&>(*this);
   std::array<float,pm::play::Book::profiles> prefix{};
   std::copy_n(data,prefix.size(),prefix.data());prefix[0]=float(l);b.data=prefix.data();return b.route(n);
  }
  int c=int(extra[routeId(l,n)-first]);return c<2?pm::play::Route{c==1?-2:-1}:((c-2)/16<slots?pm::play::Route{(c-2)/16,(c-2)%16}:pm::play::Route{-2});
 }
 pm::play::Route route(int n)const{return routeAt(layout(),n);}
 Recipe recipe(int p,int part=0)const{
  Recipe q=preset(p%8);
  auto old=pm::play::Book::read({part,p});
  if(data[start({part,p})+pm::play::Gesture])q=preset(old[pm::play::Gesture]);
  if(physical){
   if(p%8==Open&&physical[Position]!=defaults[Position])q.set(Y,64-(.04+.84*physical[Position]*.01)*64);
   if(physical[Scatter]!=defaults[Scatter]){q.set(XVar,physical[Scatter]*.5);q.set(YVar,physical[Scatter]*.5);}
   if(physical[Pressure]!=defaults[Pressure])q.set(Grip,physical[Pressure]);
  }
  // Only import authored legacy values; canonical factory recipes own defaults.
  for(auto pair:{std::pair{X,pm::play::X},{Y,pm::play::Y},{Rotation,pm::play::Rotation},{Shape,pm::play::Shape},{Face,pm::play::Face},{Grip,pm::play::Pressure},{GripVar,pm::play::PressureSpread},{ReleaseTime,pm::play::Release}})
   if(data[start({part,p})+pair.second])q.set(pair.first,old[pair.second]);
  if(data[start({part,p})+pm::play::SpreadX])q.set(XVar,old[pm::play::SpreadX]/1.27);
  if(data[start({part,p})+pm::play::SpreadY])q.set(YVar,old[pm::play::SpreadY]/1.27);
  for(int f=0;f<Fields;f++)if(float raw=extra[id(p,f)-first])q.set(f,raw-1);
  q.project();return q;
 }
 void name(pm::play::Route r,char* s)const{decode(extra+id(r.index,Fields)-first,s);if(!*s&&legacyAuthored(r.index)){pm::play::Book::name(r,s);return;}if(!*s){if(r.index<8)std::snprintf(s,25,"%s",strokeNames[r.index]);else std::snprintf(s,25,"User %d",r.index-7);}}
 bool legacyAuthored(int p)const{for(int j=0;j<pm::play::Book::words;j++)if(data[start({0,p})+j])return true;return false;}
 bool used(int p)const{if(legacyAuthored(p))return true;for(int f=0;f<execution::words;f++)if(extra[id(p,f)-first])return true;for(int l=0;l<13;l++)if(layoutUsed(l))for(int n=0;n<128;n++){auto r=routeAt(l,n);if(r.assigned()&&r.index==p)return true;}return false;}
 bool layoutUsed(int l)const{if(l<5)return true;for(int f=0;f<layoutWords;f++)if(extra[layoutId(l,f)-first])return true;return false;}
 void layoutName(int l,char* s)const{if(l<5)std::snprintf(s,25,"%s",pm::play::layouts[l]);else decode(extra+layoutId(l,128)-first,s);}
};
inline Book book(const float* legacy,const float* extra,const float* physical){return {{pm::play::Chispa,Executions::first,2,legacy+Executions::first},extra,physical};}
struct Draft {
 int note=-1,part=0,profile=0,layout=0,mode=0;Recipe recipe;bool copy=false,copyLayout=false,dirty=false,silent=false;std::string name,layoutName,error;
 void load(Book b,int n,int selected){note=n;layout=b.layout();mode=b.mode();auto r=b.route(n);silent=r.silent();part=r.assigned()?r.part:selected;select(b,r.assigned()?r.index:0);copy=copyLayout=dirty=false;error.clear();char text[25];b.layoutName(layout,text);layoutName=text;}
 void select(Book b,int p){profile=std::clamp(p,0,15);recipe=b.recipe(profile,part);char text[25];b.name({part,profile},text);name=text;dirty=true;}
 void edit(int f,double value){recipe.set(f,value);
 if(f==X||f==Y||f==Face||f==HandX||f==HandY)recipe.project();
 dirty=true;}
 void place(double x,double y){recipe.set(X,x);recipe.set(Y,y);recipe.project();dirty=true;}
 void assign(Book b,int nextPart,int nextProfile){part=std::clamp(nextPart,0,b.slots-1);if(nextProfile!=profile)select(b,nextProfile);dirty=true;}
 template<class Fn>void affected(Book b,Fn fn)const{if(!copy)for(int l=0;l<13;l++)if(b.layoutUsed(l))for(int n=0;n<128;n++){auto r=b.routeAt(l,n);if(r.assigned()&&r.index==profile)fn(l,n,r.part);}}
 static std::string lower(std::string s){for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
 static bool valid(const std::string& s){return !s.empty()&&s.front()!=' '&&s.back()!=' '&&s.size()<=24&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<127;});}
 template<class Write>bool save(Book b,Write write){
  error.clear();int p=profile,l=layout;if(note<0||note>127||part<0||part>=b.slots){error="Select an active timbale and MIDI key";return false;}
  if(copy){if(!valid(name)){error="Enter a profile name (1-24 characters)";return false;}char text[25];for(int j=0;j<16;j++){b.name({part,j},text);if(lower(name)==lower(text)){error="Profile name already exists";return false;}}p=-1;for(int j=8;j<16;j++)if(!b.used(j)){p=j;break;}if(p<0){error="All eight user profiles are in use";return false;}}
  if(copyLayout){if(!valid(layoutName)){error="Enter a layout name";return false;}l=-1;char text[25];for(int j=0;j<13;j++)if(b.layoutUsed(j)){b.layoutName(j,text);if(lower(layoutName)==lower(text)){error="Layout name already exists";return false;}}for(int j=5;j<13;j++)if(!b.layoutUsed(j)){l=j;break;}if(l<0){error="All user layouts are in use";return false;}}
  auto put=[&](int id,const std::string& s){for(int i=0;i<nameWords;i++){unsigned w=0;for(int j=0;j<3;j++)if(i*3+j<int(s.size()))w|=unsigned(s[i*3+j])<<(8*j);write(id+i,float(w));}};
  if(copyLayout){for(int n=0;n<128;n++)write(layoutId(l,n),b.routeAt(layout,n).code());put(layoutId(l,128),layoutName);}
  if(!silent){for(int f=0;f<Fields;f++)write(id(p,f),recipe[f]+1);if(copy)put(id(p,Fields),name);}
  write(b.base+pm::play::Book::modeId,mode);write(b.routeId(l,note),silent?1:pm::play::Route{part,p}.code());write(first,l<5?0:l-4);if(l<5)write(b.base,l);
  dirty=false;return true;
 }
};
struct Envelope {
 Recipe recipe;double elapsed=0,initial=0,value=0;bool active=false;
 void start(const Recipe& q){initial=value;recipe=q;elapsed=0;active=true;value=recipe.pressure(0,initial);}
 void takeover(double pressure){Recipe q;q.set(Grip,pressure*100);q.set(CloseOn,1);q.set(CloseTime,5);q.set(ReleaseOn,0);start(q);}
 double tick(double rate){if(active){elapsed+=1000/rate;value=recipe.pressure(elapsed,initial);}return value;}
};
struct Audition {int part=0,velocity=112;Recipe recipe;};
}
