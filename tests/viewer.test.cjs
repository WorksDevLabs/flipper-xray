const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const source=fs.readFileSync(path.join(__dirname,'../viewer/XRay.html'),'utf8').split('<script>')[1].split('</script>')[0];
const vm=require('node:vm');
const ids={};
function node(){return {getContext:()=>new Proxy({},{get:()=>()=>{}}),style:{},dataset:{},children:[],replaceChildren(){this.children=[]},append(...v){this.children.push(...v)}}}
const ctx={document:{documentElement:{},getElementById:id=>ids[id]??=node(),createElement:node}};
vm.runInNewContext(source,ctx,{timeout:1000});
const head='col,row,score,amplitude,phase,ref_amplitude,ref_phase,noise,gain';
const row='1,1,16,203.75,102.25,204,100,2,16';
const csv=[head,...Array.from({length:60},(_,i)=>[i%10+1,1+Math.floor(i/10),i,200,101,204,100,2,16].join(','))].join('\n');
assert.equal(ctx.parse(csv).length,60);
assert.equal(ctx.parse(head+'\n'+row)[0][3],203.75);
for(const invalid of [head,head+'\n'+row+'\n'+row,head+'\n'+row.replace('1,1,','11,1,'),head+'\n'+row.replace('203.75','<script>'),head+'\n'+row.replace('16,','110,')])assert.throws(()=>ctx.parse(invalid));
(async()=>{
 await ids.file.onchange({target:{files:[{name:'test.csv',size:csv.length,text:async()=>csv}]}});
 assert.equal(ids.grid.children.length,60);
 assert.equal(ctx.sampleHeat([0,100,0,100],2,2,.5,.5),50);
 assert.equal(ctx.sampleHeat([0,100,0,100],2,2,1,1),100);
 assert.equal(ids.toggle.hidden,false);ids.toggle.onclick();assert.equal(ids.heat.hidden,false);
 ids.lang.onclick();assert.equal(ids.title.textContent,'Field map');
 ids.grid.children[59].onclick();assert.match(ids.detail.textContent,/F10/);
 await ids.file.onchange({target:{files:[{name:'partial.csv',size:100,text:async()=>head+'\\n'+row}]}}); 
 assert.ok(ids.toggle.hidden && ids.heat.hidden);
 for(const file of process.argv.slice(2))console.log(path.basename(file),ctx.parse(fs.readFileSync(file,'utf8')).length);
 console.log('PASS: CSV schema, grid, peak, language and selection');
})().catch(e=>{console.error(e);process.exitCode=1});
