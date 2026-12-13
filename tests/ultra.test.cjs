const fs=require('node:fs'),assert=require('node:assert/strict'),path=require('node:path'),vm=require('node:vm');
const source=fs.readFileSync(path.join(__dirname,'../viewer/Ultra100.html'),'utf8').split('<script>')[1].split('</script>')[0];
const noop=()=>{}, ids={};
const pen=new Proxy({},{get:(t,k)=>t[k]??noop});
const env={document:{documentElement:{},getElementById:id=>ids[id]??={value:149,clientWidth:720,getContext:()=>pen,setAttribute:noop}},window:{addEventListener:noop}};
vm.runInNewContext(source,env,{timeout:1000});
const head='stage,index,ms,a1,p1,a2,p2,a3,p3,a4,p4,gain,step32,floor32,gate32,drift32,support,score,state';
const fixture=[head,...Array.from({length:300},(_,i)=>['ABC'[Math.floor(i/100)],i%100+1,480+i*36,204,99,204,99,204,99,204,99,16,0,24,64,0,0,0,'quiet'].join(','))].join('\n');
const file=(s)=>({text:async()=>s,size:s.length,name:'ultra001.csv'});
(async()=>{
 for(const s of [fixture,...process.argv.slice(2).map(p=>fs.readFileSync(p,'utf8'))]){
  const rows=env.parse(s);assert.equal(rows.length,300);
  await env.openFile(file(s));assert(!ids.content.hidden);assert.equal(ids.error.textContent,'');
  ids.phase.onclick();ids.pos.value='299';ids.pos.oninput();assert(ids.reading.textContent.includes('100/100'));
  ids.lang.onclick();assert.equal(ids.lang.textContent,'TR');ids.lang.onclick();ids.amp.onclick();
 }
 for(const s of [fixture+'\nC',fixture.replace('A,1,','B,1,'),fixture.replace('204,99','256,99'),fixture.replace('quiet','<script>'),fixture.replace('A,2,516','A,2,479'),fixture.replace('16,0,24','32,0,24'),fixture.substring(0,500)]){
  assert.throws(()=>env.parse(s));
  await env.openFile(file(s));assert(ids.content.hidden);assert(ids.error.textContent);
 }
 console.log('PASS: Ultra records, channel switches, TR/EN, malformed input, ordering, bounds and metadata');
})().catch(e=>{console.error(e);process.exit(1)});
