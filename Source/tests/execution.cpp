// SPDX-License-Identifier: MIT
#define CHISPA_PORTABLE_UI
#include "Engine.hpp"
#include "Panel.hpp"
#include <pm/play/standalone.hpp>
#include <cassert>
#include <numeric>
using namespace chispa;
namespace ex=chispa::execution;
using Audio=std::vector<float>;
static Audio render(ex::Recipe recipe,int velocity=110,int block=127,int sampleRate=48000){
 Engine e;e.drafts.push({0,velocity,recipe});Audio out(sampleRate);
 for(int at=0;at<sampleRate/2;at+=block){int n=std::min(block,sampleRate/2-at);float* pair[]={out.data()+at,out.data()+sampleRate/2+at};e.render(pair,n,static_cast<Event*>(nullptr),0,sampleRate);}
 for(float x:out)assert(std::isfinite(x)&&std::abs(x)<=1);
 return out;
}
static double distance(const Audio& a,const Audio& b){double sum=0;for(size_t n=0;n<a.size();n++){double d=a[n]-b[n];sum+=d*d;}return sum;}
static void retiredControllers(){
 auto run=[](bool legacy){
  Engine e;auto q=ex::preset(Open);
  for(int f=0;f<ex::Fields;f++)e.set(ex::id(0,f),q[f]+1);
  if(legacy){
   e.set(Position,100);e.set(Scatter,100);e.set(Pressure,100);
   for(int field:{int(Pressure),int(TargetX),int(TargetY),int(Velocity)}){
    int id=Depths::id(field);e.set(id,100);e.set(Depths::map(id),2);
   }
  }
  Audio out(24000);Event events[]={{0,3,{0xb0,20,uint8_t(legacy?127:0)}},{0,3,{0x90,36,110}},{2400,3,{0xb0,1,100}}};
  float* pair[]={out.data(),out.data()+12000};e.render(pair,12000,events,3,48000);
  return out;
 };
 assert(run(false)==run(true)); // Reserved controls cannot change a saved profile or consume hand CC1.
}
static void transactions(){
 Panel p;auto b=p.book();ex::Draft d;d.load(b,36,0);
 assert(d.part==0&&d.profile==0&&b.route(44).index==0);
 auto original=b.recipe(0);d.edit(ex::X,12);d.edit(ex::Y,12);assert(pm::play::Profile::radius(int(d.recipe[ex::X]),int(d.recipe[ex::Y]))<=1);
 assert(b.recipe(0)[ex::X]==original[ex::X]);
 for(int preset=0;preset<6;preset++){
  p.load(preset,[&](int id,float value){assert(id>=count||!retired(id));p.feedback(id,value);});
  for(int f=0;f<ex::Fields;f++)assert(b.recipe(0)[f]==original[f]);
 }
 d.load(b,36,0);d.edit(ex::Angle,44);d.assign(b,1,0);assert(d.recipe[ex::Angle]==44);
 int writes=0;auto put=[&](int i,float v){writes++;p.feedback(i,v);};
 assert(d.save(b,put)&&writes>0);assert(p.book().recipe(0)[ex::Angle]==44&&p.book().route(36).part==1);
 auto saved=p.book().recipe(0);p.feedback(Position,0);p.feedback(Scatter,100);p.feedback(Pressure,100);
 for(int f=0;f<ex::Fields;f++)assert(p.book().recipe(0)[f]==saved[f]);
 d.load(p.book(),36,0);d.copy=true;d.name="OPEN";writes=0;assert(!d.save(p.book(),put)&&writes==0);
 d.name="My shell";d.edit(ex::Face,2);d.copyLayout=true;d.layoutName="My layout";
 assert(d.save(p.book(),put));assert(p.book().layout()==5);
 auto r=p.book().route(36);assert(r.index==8&&r.part==1&&p.book().recipe(8)[ex::Face]==2);
 assert(p.book().routeAt(0,36).index==0&&p.book().route(44).index==0);
 d.load(p.book(),37,0);d.silent=true;assert(d.save(p.book(),put)&&p.book().route(37).silent());
 for(int j=8;j<16;j++)p.feedback(ex::id(j,ex::Fields),65+j);
 d.load(p.book(),36,0);d.copy=true;d.name="No space";writes=0;assert(!d.save(p.book(),put)&&writes==0);
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());p.keyEditor.draft.edit(ex::Angle,20);
 p.keyEditor.down(100,300,true,p.input,p.book(),put);assert(p.keyEditor.audition&&writes==0);
 p.keyEditor.type(27,p.input,p.book(),put);assert(!p.keyEditor.open()&&writes==0);
 // Complete parse first: a malformed final token never partially applies state.
 p.feedback(ex::id(8,ex::Fields),7496037);p.feedback(ex::materialStart+ex::Diameter,13.375f);
 std::array<float,ex::end-ex::first> expected{};
 for(int i=ex::first;i<ex::end;i++)expected[i-ex::first]=p.get(i);
 using Storage=pm::play::LocalExecution<Executions,ex::first,ex::end>;
 auto folder=std::filesystem::temp_directory_path()/"chispa-execution-test";std::filesystem::create_directories(folder);auto directory=folder.string();
 Storage storage;storage.file=folder/"execution-v2.txt";assert(storage.save([&](int id){return p.get(id);},ex::clean));
 {std::ofstream bad(storage.file,std::ios::app);bad<<"invalid\n";}
 Storage invalid;writes=0;assert(!invalid.load(directory.c_str(),put,ex::clean)&&writes==0);
 assert(!invalid.save([&](int id){return p.get(id);},ex::clean));
 storage.original.clear();assert(storage.save([&](int id){return p.get(id);},ex::clean));
 Storage valid;assert(valid.load(directory.c_str(),put,ex::clean)&&writes==Storage::legacySize+Storage::canonicalSize);
 for(int i=ex::first;i<ex::end;i++)assert(p.get(i)==expected[i-ex::first]);
 std::filesystem::remove(storage.file);std::filesystem::remove(folder);
}
static void physics(){
 auto q=ex::preset(Open);q.set(ex::XVar,0);q.set(ex::YVar,0);q.set(ex::Fixed,1);q.set(ex::Velocity,98);
 auto base=render(q,32);assert(base==render(q,127));
 q.set(ex::Fixed,0);assert(distance(render(q,32),render(q,127))>.1);
 q.set(ex::Fixed,1);q.set(ex::Velocity,98);
 for(int rate:{44100,48000,96000}){auto a=render(q,110,127,rate);assert(a==render(q,110,1,rate));assert(a==render(q,110,511,rate));}
 for(auto change:{std::pair{ex::Angle,55},std::pair{ex::ContactPoint,2},std::pair{ex::Face,2},std::pair{ex::Y,64}}){auto v=q;v.set(change.first,change.second);assert(distance(base,render(v))>1e-6);}
 auto rebound=q;rebound.set(ex::Follow,180);rebound.set(ex::WithdrawOn,0);rebound.set(ex::Speed,100);rebound.set(ex::Direction,45);assert(distance(base,render(rebound))>1e-6);
 auto hold=q;hold.set(ex::Grip,70);hold.set(ex::ReleaseOn,0);auto held=render(hold);assert(distance(base,held)>.1);
 for(auto change:{std::pair{ex::HandX,15},std::pair{ex::HandArea,90},std::pair{ex::CloseOn,1},std::pair{ex::ReleaseOn,1}}){auto v=hold;v.set(change.first,change.second);assert(distance(held,render(v))>1e-6);}
 auto press=ex::preset(Choke);auto silence=render(press);assert(std::all_of(silence.begin(),silence.end(),[](float x){return !x;}));
 for(int art=0;art<8;art++)assert(render(ex::preset(art))==render(ex::preset(art)));
 // Surface transfer is continuous across a small head displacement.
 auto a=q,b=q;a.set(ex::Y,19);b.set(ex::Y,20);assert(distance(render(a),render(b))<distance(render(a),render(ex::preset(Cascara))));
}
int main(){transactions();physics();retiredControllers();std::printf("Canonical Chispa: draft isolation, copies/layouts, migration, storage, contact, grip and deterministic rendering passed.\n");}
