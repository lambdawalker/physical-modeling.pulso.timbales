// SPDX-License-Identifier: MIT
// Product geometry and parameter policy shared by the plug-in, WebAssembly and SDL.
static pm::ui::NativeWorkspace makeWorkspace(){
    return pm::ui::NativeWorkspace{{650,66,470,444},{16,84,628,42},{16,128,628,382},638,42,false};
}
static void configureWorkspace(pm::ui::NativeWorkspace& native,Panel& panel,pm::ui::Canvas<> canvas){
    native.mapRight=true;
#ifdef PULSO_BROWSER_UI
    if(pm::ui::browser::sceneOnly){native.setView(canvas,false);return;}
#endif
    native.setView(canvas,panel.stripVisible()&&!panel.studioPanel.open&&!panel.surfaceMode);
    if(native.orient(panel.pose))panel.cameraChanged();
}
static void populateWorkspace(pm::ui::NativeWorkspace& native,Panel& panel){
    native.catalog.clear();
    for(int i:physicalControls){
        auto k=displaySpec(i);const int v=i<mapStart?depthId(i):-1;
        const char* group=i<4?"Hembra Body Mix":i<8?"Macho Body Mix":i>=execution::materialStart?"Stick Material":"Body Mix";
        pm::ui::NativeControl c{i,v,i<Body?controller(panel.routes,i):-1,v>=0?panel.depthCC(v):-1,k.name,group,{},panel.get(i),k.lo,k.hi,k.initial,v>=0?panel.get(v):0,units(i)};
        c.assignable=i<Body;native.add(std::move(c));
    }
    native.filter();
}
