// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountWorkbench} from './product-workbench.js';
export default (plugin,root,options)=>mountInstrument(plugin,root,options,{
 product:'Chispa',noun:'timbale',plural:'timbales',defaultNote:layout=>36+8*(layout?.slot||0),
 tabs:['All','Body','Stick','Mix','Execution','Studio','Player','Microphones','Recording','FX','Room','Compare','Outputs','Inspect','Library','MIDI'],
 actions:{count:null},styles:['execution-editor.css','product-editor.css'],
 surfaces:[{id:1,label:'Head',shape:1},{id:2,label:'Rim',shape:2},{id:3,label:'Shell',shape:0}],
 studio:{bodyLinks:[['Timbale construction','Body']],contactLinks:[['Shared stick','Stick'],['Edit key profile','Execution']],contactTitle:'Stick and strike',contactText:'Shared stick material and geometry are in Stick. Each key profile owns the strike position, angle, motion, velocity and damping hand.'},
 mountExecution:mountExecutionEditor,mountWorkbench,workPages:['Library','MIDI']
});
