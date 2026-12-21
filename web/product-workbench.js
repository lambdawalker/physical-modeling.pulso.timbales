// SPDX-License-Identifier: MIT
import {mountWorkbench as mountSharedWorkbench} from './instrument-workbench.js';
export const mountWorkbench=(host,options)=>mountSharedWorkbench(host,options,{
 product:'chispa',pages:['Library','MIDI'],actions:{learn:null,exportMidi:62},
 factoryKits:['Mini','Compact','Standard','Large','Deep','Salsa'].map((label,id)=>({label,id,action:2})),
 midiActions:[{label:'Record surface MIDI',action:63,active:'recording',activeLabel:'Finish surface MIDI'}],
 midiExport:true,
 midiNote:'Ctrl-click or touch-hold a key to edit its execution. Use a knob’s CC badge for controller assignment. CC102/103 move the strike, CC112/113 set signed direction, and CC1 takes over the damping hand. Surface recording captures local map and 3D strikes; host MIDI recording remains in the host.'
});
