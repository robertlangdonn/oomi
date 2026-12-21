import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const page = readFileSync(new URL('../src/postcard_server.cpp', import.meta.url), 'utf8')
  .split('R"OTA(')[1].split(')OTA"')[0];
const script = page.split('<script>')[1].split('</script>')[0];
const signedForm = page.split('<form id="signed-update">')[1].split('</form>')[0];
assert.doesNotMatch(signedForm, /\baccept\s*=/,
  'The signed upload must let native file pickers select unknown extensions.');
const customButton = {setAttribute(){}};
const ids = Object.fromEntries(['update', 'result', 'checkOfficial', 'installOfficial',
                                'officialStatus', 'signed-update', 'installedVersion',
                                'roomForm','roomInput','saveRoom','reloadRoom','roomNotice','prepareWifi','wifiNotice',
                                'connectedWifi','updateProgress'].map(id => [id, {setAttribute(){}}]));
ids.update.querySelector = () => customButton;
const requests = [];
let available = true;
let reconnects = 0;
let installation = 0;
runInNewContext(script, {
  document: {getElementById: id => ids[id]},
  AbortController, clearTimeout() {},
  setTimeout(callback, delay) { if (delay === 1800) queueMicrotask(callback); },
  fetch: async (url, options) => {
    requests.push([url, options]);
    if(url==='/api/wifi/current')return {ok:true,text:async()=> 'Test network'};
    if(url==='/api/wifi/change')return {ok:true,text:async()=> 'Hold BOOT for two seconds.'};
    if(url==='/api/air/room')return {ok:true,text:async()=>options.body||'Room'};
    if(url==='/api/release'&&options.method==='POST'&&++installation===1)
      return {ok:false,status:504,text:async()=> 'The download was interrupted.'};
    if (url === '/api/release/installed') {
      reconnects++;
      if (reconnects === 1) throw new Error('Device rebooting');
      return {ok: true, text: async () => reconnects === 2 ? '1' : '2'};
    }
    return {ok: available, headers: new Map([['X-Oomi-Release','1']]), text: async () => options.method === 'POST' ?
      'Update verified. Oomi is restarting.' : available ? '2' : 'Not configured'};
  },
});
await new Promise(setImmediate);
assert.equal(ids.installOfficial.hidden, false);
assert.equal(ids.installedVersion.textContent, 'Installed: release 1');
assert.equal(ids.connectedWifi.textContent, 'Connected to Test network');
assert.equal(ids.officialStatus.textContent, 'Release 2 is available.');
await ids.installOfficial.onclick();
assert.equal(ids.installOfficial.hidden,false);
assert.equal(ids.installOfficial.textContent,'Retry download');
assert.equal(ids.updateProgress.hidden,true);
assert.equal(ids.officialStatus.textContent,'The download was interrupted.');
await ids.installOfficial.onclick();
for(const [url, options] of requests.filter(([,options])=>options.method==='POST')){
  assert.equal(url,'/api/release');
  assert.equal(options.headers['X-Oomi-Action'],'install-release');
  assert.equal(options.body,'2');
}
assert.equal(reconnects, 3);
assert.equal(ids.officialStatus.textContent, 'Updated to release 2.');
assert.equal(ids.installedVersion.textContent, 'Installed: release 2');
available = false;
await ids.checkOfficial.onclick();
assert.equal(ids.installOfficial.hidden, true);
assert.equal(ids.officialStatus.textContent, 'Not configured');
assert.equal(ids.roomInput.value,'Room');
ids.roomInput.value='Studio';
ids.roomInput.oninput();
await ids.roomForm.onsubmit({preventDefault(){}});
assert.equal(ids.roomNotice.textContent,'Room name saved.');
assert.equal(ids.saveRoom.disabled,true);
await ids.prepareWifi.onclick();
assert.equal(ids.wifiNotice.textContent,'Hold BOOT for two seconds.');
