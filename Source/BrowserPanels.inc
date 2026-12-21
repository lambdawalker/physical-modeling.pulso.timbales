// SPDX-License-Identifier: MIT
// Native-owned parameter categories, scenes and recording workflows.
int browserCatalogSlot=-1,browserVisiblePanel=0;
bool browserFocus=false;
void browserWrite(int id,float value){
 if(id<0||id>=execution::end||!std::isfinite(value))return;
 if(id>=total&&id<execution::first)writeStudio(id,value);else write(id,value);
}
void browserLayout(bool catalog) override {
 namespace fx=pm::dsp::studio;
 auto& p=panel.studioPanel;auto mic=panel.micStrip();
 bool rebuild=catalog||browserCatalogSlot!=panel.selected;browserCatalogSlot=panel.selected;
 pm::ui::browser::studio(p,rebuild);pm::ui::browser::recording(p,mic,rebuild,browserVisiblePanel==1);
 if(rebuild){
  EM_ASM({Module.chispaCatalog=({groups:{},owners:{},categories:{},choices:{},profiles:[]});});
  auto add=[&](int id,const char* category){EM_ASM({(Module.chispaCatalog.groups[UTF8ToString($1)]||=[]).push(String($0));(Module.chispaCatalog.categories[$0]||=[]).push(UTF8ToString($1));},id,category);};
  for(int i=0;i<8;i++){
   const char* group=i%4<2?"Body":"Mix";
   EM_ASM({Module.chispaCatalog.owners[$0]=({slot:$1,label:UTF8ToString($2)});Module.chispaCatalog.categories[$0]=[UTF8ToString($3)];},i,i/4,parts[i/4],group);
   if(i/4==panel.selected)add(i,group);
  }
  add(Body,"Body");add(Hardness,"Stick");add(Shell,"Mix");add(Master,"Mix");
  for(int i=execution::materialStart;i<execution::end;i++)add(i,"Stick");
  EM_ASM({Module.chispaCatalog.choices[$0]=[];},Body);
  for(auto s:pairs)EM_ASM({Module.chispaCatalog.choices[$0].push(UTF8ToString($1));},Body,s.name);
  for(int i=0;i<6;i++)EM_ASM({Module.chispaCatalog.profiles.push({id:$0,name:UTF8ToString($1)});},i,presetNames[i]);
  for(int f=0;f<fx::localCount;f++)EM_ASM({Module.chispaCatalog.categories[$0]=(['Microphones','Recording','Mix']);},p.local(mic,f));
  for(int f=0;f<fx::count;f++)EM_ASM({Module.chispaCatalog.categories[$0]=(['Recording','FX']);},p.base+f);
  for(int f=0;f<fx::globalCount;f++)EM_ASM({Module.chispaCatalog.categories[$0]=[$1?'Room Space FX Recording':'Shape FX Recording'];},p.global(f),f>=fx::syncNote&&f<=fx::impulse);
  for(int f=0;f<pm::model::fields;f++)if(p.options.exposes(f))EM_ASM({Module.chispaCatalog.categories[$0]=(['Studio','Model','Player','Outputs']);},p.options.base+f);
 }
 pm::ui::browser::execution(panel.keyEditor,panel.book());
 EM_ASM({Module.chispaSurfaces=[];});
 for(int face=0;face<3;face++){
  pm::ui::browser::surface(panel.book().surface(panel.selected,face));
  EM_ASM({Module.chispaSurfaces.push(Object.assign({id:$0,label:UTF8ToString($1)},Module.pulsoSurface));},face+1,execution::surfaces[face]);
 }
 auto& target=panel.targets[panel.selected];
 auto& area=panel.workshop[panel.selected];
 EM_ASM({Module.chispaSlots=[];});
 for(int part=0;part<2;part++)EM_ASM({Module.chispaSlots.push({name:UTF8ToString($0),code:UTF8ToString($1)});},parts[part],codes[panel.preset]);
 EM_ASM({Module.chispaView=({vibration:!!$0,hands:!!$1});},panel.pose.vibrate,panel.pose.sticks);
 EM_ASM({Module.chispaArea=({spreadX:$0,spreadY:$1,rotation:$2,variationShape:$3});},area.spreadX,area.spreadY,area.rotation,area.shape);
 EM_ASM({Module.onLayout({slot:$0,count:2,max:2,slots:Module.chispaSlots,profile:$1,profileNote:$2,catalog:Module.chispaCatalog,studio:Module.pulsoStudio,recording:Module.pulsoRecording,key:Module.pulsoExecution,camera:Object.assign({yaw:$3,pitch:$4,zoom:$5,x:$6,y:$7,focus:!!$8},Module.chispaView),aim:Object.assign({x:$9,y:$10,face:$11,velocity:$12,surfaces:Module.chispaSurfaces},Module.chispaArea),work:{recording:!!$13,message:UTF8ToString($14)}});},panel.selected,panel.preset,first+panel.padIndex(),panel.pose.yaw,panel.pose.pitch,panel.pose.zoom,panel.pose.pan.x,panel.pose.pan.y,browserFocus,target.aim.point.x,target.aim.point.y,target.aim.point.face?target.aim.point.face:1,target.velocity,panel.take.bpm!=0,panel.take.status);
}
void browserAction(int action,float value,float other) override {
 if(!std::isfinite(value)||!std::isfinite(other))return;
 auto write=[&](int i,float v){browserWrite(i,v);};
 if(pm::ui::browser::executionAction(panel.keyEditor,panel.book(),action,value,other,write,panel.selected)){flush();panel.cameraChanged();panel.dirty=true;repaint();return;}
 if(pm::ui::browser::recordingAction(panel.studioPanel,panel.micStrip(),action,value,write)){panel.cameraChanged();repaint();return;}
 switch(action){
 case 0:panel.selected=std::clamp(int(value),0,1);break;
 case 2:panel.load(std::clamp(int(value),0,5),write);break;
 case 3:panel.load((panel.preset+(value<0?5:1))%6,write);break;
 case 4:{execution::Recipe q;q.set(execution::Face,std::max(0,int(panel.targets[panel.selected].aim.point.face)-1));q.set(execution::X,value);q.set(execution::Y,other);q.project();panel.targets[panel.selected].aim.point={xy::Area(1+int(q[execution::Face])),uint8_t(q[execution::X]),uint8_t(q[execution::Y])};break;}
 case 5:panel.targets[panel.selected].velocity=std::clamp(int(value),1,127);break;
 case 6:panel.targets[panel.selected].aim.point.face=xy::Area(std::clamp(int(value),1,3));break;
 case 7:panel.strike(panel.selected,Open);flush();break;
 case 8:browserFocus=!browserFocus;panel.pose.zoom=browserFocus?1.45f:1.f;panel.pose.pan.x=browserFocus?(panel.selected?-130:130):0;break;
 case 9:panel.resetView();browserFocus=false;break;
 case 10:panel.pose.vibrate=!panel.pose.vibrate;break;
 case 11:panel.pose.sticks=!panel.pose.sticks;break;
 case 12:panel.pose.yaw=value;panel.pose.pitch=std::clamp(other,.16f,1.36f);break;
 case 13:panel.pose.zoom=std::clamp(value,.6f,1.8f);browserFocus=other!=0;break;
 case 14:panel.pose.pan.x=value;panel.pose.pan.y=other;break;
 case 15:panel.workshop[panel.selected].spreadX=std::clamp(std::round(value),0.f,100.f);panel.workshop[panel.selected].spreadY=std::clamp(std::round(other),0.f,100.f);break;
 case 16:panel.workshop[panel.selected].rotation=std::clamp(std::round(value),0.f,179.f);break;
 case 17:panel.workshop[panel.selected].shape=std::clamp(int(value),0,1);break;
 case 62:if(panel.take.bpm)panel.record();EM_ASM({try{Module.pulsoDownload=FS.readFile(ENV.HOME+'/.chispa/surface.mid');}catch{Module.pulsoDownload=null;}});break;
 case 63:panel.record();break;
 case 90:browserVisiblePanel=std::clamp(int(value),0,2);break;
 default:return;
 }
 panel.cameraChanged();panel.dirty=true;repaint();
}
