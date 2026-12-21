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
static void microphonesTest(){
 namespace fx=pm::dsp::studio;namespace a=pm::acoustic;
 Engine engine;Panel panel;
 assert(fx::Recording{}.slot[0][fx::elA]==0);
 assert(engine.studio.slot[0][fx::elA]==65&&panel.studioPanel.values.slot[0][fx::elA]==65);
 assert(panel.studioPanel.options.enabled(pm::model::sources));
 assert(panel.pose.pickup[0].position.y>panel.pose.drums[0].depth/232.+microphones::originY);
 {
  art::Mesh mesh;mesh.build(panel.pose);mesh.offset={};auto& mic=panel.pose.pickup[0];
  for(float along:{-.11f,.46f})for(float x:{-.11f,.11f})for(float y:{-.11f,.11f})for(float z:{-.11f,.11f}){
   auto v=mesh.point(mic.position+mic.axis*along+pulso::art::Vec3{x,y,z},0);
   assert(std::abs(v.x+panel.pose.pan.x)<viewport.w*.5&&std::abs(v.y+panel.pose.pan.y)<viewport.h*.5);
  }
  panel.pose.zoom=1.2f;panel.pose.pan={14,29};panel.feedback(Body,Mini);
  assert(panel.pose.zoom==1.2f&&panel.pose.pan.x==14&&panel.pose.pan.y==29);
 }
 const int el=int(fx::count)+int(fx::globalCount)+int(fx::elA);
 engine.studio.set(el,0);panel.studioPanel.values.set(el,0);panel.cameraChanged();engine.activate();
 assert(engine.studio.slot[0][fx::elA]==0&&panel.studioPanel.values.slot[0][fx::elA]==0);
 assert(std::abs(panel.pose.pickup[0].position.y-microphones::originY)<1e-6);
 for(int body=0;body<int(std::size(pairs));body++){
  panel.feedback(Body,body);microphones::Geometry geometry(body);
  const auto left=microphones::source(body,0,1,.5,.5),right=microphones::source(body,1,1,.5,.5);
  assert(left.half==right.half&&left.half==geometry.half);
  for(int d=0;d<2;d++){
   assert(std::abs(panel.pose.drums[d].radius/132.*microphones::radialCm-geometry.radius[d])<1e-5);
   assert(std::abs(panel.pose.drums[d].depth/116.*microphones::verticalCm-geometry.height)<1e-5);
  }
  for(float az:{-140.f,0.f,75.f})for(float elevation:{-90.f,0.f,65.f,90.f})for(float cm:{4.f,24.f,120.f}){
   auto& recording=panel.studioPanel.values;
   recording.set(fx::distance,cm);
   for(int j=0;j<2;j++){
    auto& s=recording.slot[0];s[j?fx::polarB:fx::polarA]=a::cardioid;s[j?fx::azB:fx::azA]=az;s[j?fx::elB:fx::elA]=elevation;s[fx::cmB]=cm;
   }
   panel.cameraChanged();
   for(int j=0;j<2;j++){
    auto p=recording.place(0,j);a::Capsule capsule(p,j?recording.slot[0][fx::angleB]:recording.get(fx::angle));
    auto expected=capsule.radial*(capsule.surface(left.half)+cm);auto visual=panel.pose.pickup[j].position;
    assert(std::abs(visual.x*microphones::radialCm-expected.x)<3e-5);
    assert(std::abs((visual.y-microphones::originY)*microphones::verticalCm-expected.y)<3e-5);
    assert(std::abs(visual.z*microphones::radialCm-expected.z)<3e-5);
   }
  }
 }
 auto audio=[](float elevation){Engine e;e.studio.options.setup(pm::model::steel,0);e.studio.slot[0][fx::elA]=elevation;Audio out(2048);float* pair[]={out.data(),out.data()+1024};Event event{0,3,{0x90,36,110}};e.render(pair,1024,&event,1,48000);return out;};
 assert(distance(audio(65),audio(0))>1e-6);
}
static void surfaces(){
 Panel panel;
 using pm::execution::SurfaceShape;
 for(int body=0;body<int(std::size(pairs));body++){
  panel.feedback(Body,body);
  auto book=panel.book();
  for(int part=0;part<2;part++){
   assert(book.surface(part,0).shape==SurfaceShape::disk);
   assert(book.surface(part,2).shape==SurfaceShape::rectangle);
   auto rim=book.surface(part,1);
   assert(rim.shape==SurfaceShape::annulus);
   const double radius=panel.pose.drums[part].radius/132.;
   assert(std::abs(rim.innerRadius-(radius-.038)/(radius+.048))<1e-7);
   pm::ui::SurfaceMap map{rim};
   assert(std::abs(map.forward(0,0).y-1)<1e-12);
   assert(std::abs(map.forward(0,1).y-(.5+.5*rim.innerRadius))<1e-12);
   // The annulus follows Art's world X/-Z chart, including the wrap seam.
   for(double u:{0.,.125,.25,.5,.75,.875}){
    auto point=map.forward(u,.5);
    const double angle=pm::ui::SurfaceMap::tau*(.75-u);
    const double r=.25*(rim.innerRadius+1);
    assert(std::abs(point.x-(.5+r*std::cos(angle)))<1e-12);
    assert(std::abs(point.y-(.5-r*std::sin(angle)))<1e-12);
    auto back=map.inverse(point.x,point.y);
    assert(std::abs(back.x-u)<1e-12&&std::abs(back.y-.5)<1e-12);
   }
  }
 }
 panel.keyEditor.choose(40,0);panel.keyEditor.ensure(panel.book());
 auto recipe=panel.keyEditor.draft.recipe;
 assert(recipe[ex::Face]==2&&recipe[ex::Shape]==1);
 panel.keyEditor.physicalShape=false;
 panel.keyEditor.surfaceMap(panel.book());
 panel.keyEditor.physicalShape=true;
 for(int f=0;f<ex::Fields;f++)assert(panel.keyEditor.draft.recipe[f]==recipe[f]);
 // The main audition map and 3D taps share a local area, not a saved profile.
 panel.keyEditor.cancel();
 auto original=panel.book().recipe(Open);
 panel.workshop[0]={23,45,61,1};panel.targets[0].aim.point={xy::shell,31,92};panel.strike(0,Open);
 auto audition=panel.preview();
 assert(audition.part==0&&audition.recipe[ex::Face]==2&&audition.recipe[ex::X]==31&&audition.recipe[ex::Y]==92);
 assert(audition.recipe[ex::XVar]==23&&audition.recipe[ex::YVar]==45&&audition.recipe[ex::Rotation]==61&&audition.recipe[ex::Shape]==1);
 for(int f=0;f<ex::Fields;f++)assert(panel.book().recipe(Open)[f]==original[f]);
 assert(panel.workshop[1].spreadX==0&&distance(render(audition.recipe),render(original))>1e-6);
}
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
int main(){microphonesTest();surfaces();transactions();physics();retiredControllers();std::printf("Canonical Chispa: microphone/surface geometry, draft isolation, copies/layouts, migration, storage, contact, grip and deterministic rendering passed.\n");}
