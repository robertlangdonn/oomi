import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const html = readFileSync(new URL('../include/air_page.h', import.meta.url), 'utf8');
const script = html.split('<script>')[1].split('</script>')[0];
const elements = new Map();
const matrix = {inverse: () => matrix};
class Element {
  classList = {toggle(){},remove(){}};
  attributes = {};
  listeners = {};
  children = [];
  style = {};
  clientWidth = 600;
  offsetWidth = 180;
  offsetHeight = 45;
  setAttribute(k, v) { this.attributes[k] = v; }
  addEventListener(k, fn) { this.listeners[k] = fn; }
  append(node) { this.children.push(node); }
  replaceChildren() { this.children.length = 0; }
  getScreenCTM() { return matrix; }
  getBoundingClientRect() { return {left: 0, top: 0, width: 600, height: 396}; }
}
const get = id => {
  if (!elements.has(id)) elements.set(id, new Element());
  return elements.get(id);
};
const context = {
  document: {getElementById: get, querySelectorAll: () => [], createElementNS: () => new Element()},
  window: {addEventListener() {}}, setInterval() {},
  DOMPoint: class {
    constructor(x, y) { this.x = x; this.y = y; }
    matrixTransform() { return this; }
  },
  fetch: async (url, options) => {
    if(url==='/api/air/window'){
      assert.equal(options.headers['X-Oomi-Action'],'window');
      if(rejectWindow)return {ok:false,text:async()=> 'Not saved'};
      windowEvents.push(options.body);
      return {ok:true};
    }
    if(url==='/api/air/now'&&serveWindow){
      const state=windowEvents.at(-1);
      return {ok:true,json:async()=>({time:1,storage:true,windowAt:state?1:0,windowOpen:state==='opened',samples:0,uptime:0,heap:1})};
    }
    if(url.includes('/api/air/history')&&serveWindow)return {ok:true,text:async()=> 'header'};
    if(url==='/api/status')return {ok:true,json:async()=>display};
    if(url==='/api/oomi'){
      assert.equal(options.method,'POST');
      assert.equal(options.headers['X-Oomi-Action'],'show-room');
      display={mode:'oomi',playing:false};
      return {ok:true};
    }
    return new Promise(() => {});
  },
};
let display={mode:'postcard',playing:false};
let serveWindow=false,rejectWindow=false;
const windowEvents=[];
runInNewContext(script, context);
await new Promise(setImmediate);
assert.equal(get('displayAction').hidden,false);
assert.equal(get('showRoomReadings').disabled,false);
await get('showRoomReadings').onclick();
assert.equal(get('displayAction').hidden,true);
assert.equal(display.mode,'oomi');
display={mode:'postcard',playing:true};
await runInNewContext('refreshDisplayMode()',context);
assert.equal(get('showRoomReadings').disabled,true);
runInNewContext(`
  now=1797059880;
  rows=[{t:now-120,co2:491,temp:28.1,rh:52},{t:now-60,co2:499,temp:28.2,rh:53}];
  events=[{t:now-90,open:true}];
  draw();
`, context);
assert.equal(get('plots').hidden, false);
for (const key of ['chartCo2', 'chartTemp', 'chartRh']) {
  get(key).listeners.pointermove({pointerType:'mouse',clientX:578,clientY:80});
  assert.equal(get('inspect').hidden, false);
  assert.match(get('inspectTime').textContent, /IST$/);
  assert.equal(get('inspectValues').textContent, '499 ppm CO₂  /  28.2 °C  /  53.0% RH');
}
get('chartRh').listeners.click({detail:1,clientX:578,clientY:80});
get('chartRh').listeners.pointerleave();
assert.equal(get('inspect').hidden, false);
get('chartRh').listeners.keydown({key:'Escape'});
assert.equal(get('inspect').hidden, true);
serveWindow=true;
await runInNewContext('refreshLive()', context);
assert.equal(get('windowState').textContent,'Not logged');
await get('windowToggle').onclick();
assert.equal(get('windowToggle').attributes['aria-checked'],'true');
assert.equal(get('windowState').textContent,'Open');
await get('windowToggle').onclick();
assert.deepEqual(windowEvents,['opened','closed']);
assert.equal(get('windowState').textContent,'Closed');
rejectWindow=true;
await get('windowToggle').onclick();
assert.equal(get('windowState').textContent,'Closed');
assert.equal(get('notice').textContent,'Not saved');
