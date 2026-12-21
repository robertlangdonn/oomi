import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';
const source = readFileSync(new URL('../src/wifi_setup.cpp', import.meta.url), 'utf8');
const page = source.split('R"SET(')[1].split(')SET"')[0];
const script = page.split('<script>')[1].split('</script>')[0];
const ids = Object.fromEntries(['form','status','manual','connect','password','reveal',
  'setupProgress','dashboard','manualWrap','net'].map(id=>[id,{setAttribute(k,v){this[k]=v;}}]));
ids.password.type='password';
ids.password.value='test-only';
ids.net.selectedOptions=[{dataset:{ssid:'Test network'}}];
runInNewContext(script,{
  document:{getElementById:id=>ids[id]}, URLSearchParams,
  setTimeout:callback=>queueMicrotask(callback),
  fetch:async (url,options)=>{
    if(url==='/setup/networks')return new Promise(()=>{});
    if(url==='/setup/connect'){
      assert.equal(options.body.get('password'),'test-only');
      assert.equal(ids.password.type,'password');
      assert.equal(ids.setupProgress.hidden,false);
      return {ok:true};
    }
    return {json:async()=>({state:'connected',ip:'192.0.2.8'})};
  },
});
ids.reveal.onclick();
assert.equal(ids.password.type,'text');
assert.equal(ids.reveal.textContent,'Hide');
await ids.form.onsubmit({preventDefault(){}});
assert.equal(ids.password.value,'');
assert.equal(ids.setupProgress.hidden,true);
assert.equal(ids.dashboard.hidden,false);
assert.equal(ids.dashboard.href,'http://192.0.2.8/air');
