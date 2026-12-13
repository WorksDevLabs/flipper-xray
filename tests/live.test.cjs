const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),vm=require('node:vm');
const source=fs.readFileSync(path.join(__dirname,'../viewer/Live.html'),'utf8').split('<script>')[1].split('</script>')[0];
const ids={},noop=()=>{},canvas=new Proxy({},{get:()=>noop});
function get(id){return ids[id]??={selectedIndex:0,options:[{},{},{}],getContext:()=>canvas}}
const ctx={navigator:{},window:{addEventListener:noop},document:{documentElement:{},getElementById:get},TextDecoder,TextEncoder,performance,setInterval,clearInterval,setTimeout};
vm.runInNewContext(source,ctx,{timeout:1500});
assert.equal(get('start').disabled,true);
get('lang').onclick();
assert.match(get('status').textContent,/unavailable/);
let rows=[];
const feed=ctx.stream(r=>rows.push(r));
const b=Buffer.from([88,82,35,8,20,3,144,1,32,3,144,1,8,16,29,0]);
b[15]=ctx.crc(b.subarray(0,15));
function sample(b){
 const a=Buffer.alloc(1024);
 for(let i=0;i<128;i++)a[896+i]=((b[i>>3]>>(i&7))&1)<<7;
 return Buffer.concat([Buffer.from([135,8,178,1,131,8,10,128,8]),a]);
}
const packet=sample(b);
for(const x of packet)feed([x]);
assert.equal(rows[0].score,16);assert.equal(rows[0].a,197);assert.equal(rows[0].g,16);
feed(Buffer.concat([packet,packet]));assert.equal(rows.length,3);
b[15]^=1;feed(sample(b));assert.equal(rows.pop(),null);
b[14]=31;b[15]=ctx.crc(b.subarray(0,15));feed(sample(b));assert.equal(rows.pop(),null);
assert.throws(()=>ctx.stream(noop)([255,255]));
assert.throws(()=>ctx.stream(noop)([3,178,1,90]));
assert.throws(()=>ctx.stream(noop)(Buffer.alloc(65537)));
for(const file of process.argv.slice(2)){
 rows=[];const data=fs.readFileSync(file);
 for(let k=0;k<data.length;k+=137)feed(data.subarray(k,k+137));
 assert.ok(rows.length>10&&rows.every(Boolean));
 console.log('Device frames decoded',rows.length,'unique',new Set(rows.map(r=>r.seq)).size);
}
(async()=>{
 const sent=[],reads=[Buffer.from('>: start_rpc_'),Buffer.from('session\r\n'),packet];
 let closed=false;
 ctx.navigator.serial={requestPort:async()=>({open:async()=>{},close:async()=>{closed=true},
 writable:{getWriter:()=>({write:async p=>sent.push(Buffer.from(p).toString('hex')),releaseLock:noop})},
 readable:{getReader:()=>({read:async()=>reads.length?{value:reads.shift()}:{done:true},cancel:async()=>{},releaseLock:noop})}})};
 await ctx.connect();
 assert.deepEqual(sent,['0d','73746172745f7270635f73657373696f6e0d','050801a20100','050802aa0100']);
 assert.ok(closed);assert.equal(get('v0').textContent,'16');assert.equal(get('v3').textContent,'5/5');
 console.log('PASS: USB framing, bounds, screen strip, score, CRC, lifecycle, bilingual labels');
})().catch(e=>{console.error(e);process.exitCode=1});
