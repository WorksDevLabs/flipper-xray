from pathlib import Path
import subprocess,tempfile,sys
s=(Path(__file__).parent.parent/'src/xray2.c').read_text()
def segment(a,b):return s[s.index(a):s.index(b,s.index(a))]
c="""#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
"""
c+=segment("typedef struct {","static uint8_t adc")+segment("enum Page","} Model;")+"} Model;\n"
c+=segment("static uint16_t median","static Pair point_sample")+segment("static void select_gain","static void stop(")+segment("static int difference","// LF shares")+segment("static uint8_t checksum","static void settings")
c+="""
int main(void){
 Model m={.base={816,400},.noise=8};
 Pair weak={804,408},zero={816,400};
 select_gain(&m);
 assert(m.gain==3 && score(&m,weak)==48 && score(&m,zero)==0);
 Pair spike[]={zero,weak,zero},steady[]={weak,zero,weak},mixed[]={zero,weak,weak,weak,zero};
 assert(score(&m,filtered(spike,3))==0);
 assert(score(&m,filtered(steady,3))==48);
 assert(score(&m,filtered(mixed,5))==48);
 assert(score(&m,(Pair){1,250})==100);
 for(int d=0;d<=40;d++){
    Pair v={816+8+d,400};
    assert(score(&m,v)==(d>=25?100:4*d));
 }
 m.count=5;
 Pair low={828,400},high={848,400};
 for(int i=0;i<5;i++)m.window[i]=zero;
 for(int i=0;i<=5;i++){
   if(i)m.window[i-1]=low;
   m.raw=filtered(m.window,5);
   assert(supported(&m)==(i>=4?16:0));
   assert(m.hits==i);
 }
 m.window[0]=high;
 assert(supported(&m)==16);
 for(int i=0;i<5;i++)m.window[i]=high;
 m.raw=filtered(m.window,5);assert(supported(&m)==96);
 m.count=4;assert(!supported(&m));
 for(int n=2;n<=12;n++){
   m.noise=n*4;select_gain(&m);
   assert(m.gain==(n<=2?3:n<=4?2:n<=6?1:0));
 }
 m.noise=8;m.choice=2;select_gain(&m);assert(score(&m,weak)==12);
 for(int i=0;i<4;i++){
   m.w=4+2*i;m.h=3+i;bool seen[60]={0};
   for(int k=0;k<m.w*m.h;k++){
     int j=index_at(&m,k);assert(j>=0&&j<m.w*m.h&&!seen[j]);seen[j]=true;
   }
 }
 Config cfg={.version=2,.lang=1,.size=3,.choice=4,.alert=4,.interval=3};
 cfg.check=checksum(&cfg);assert(valid_config(&cfg));
 cfg.choice=2;assert(!valid_config(&cfg));
 cfg.size=4;cfg.check=checksum(&cfg);assert(!valid_config(&cfg));
 m.choice=4;select_gain(&m);
 for(int i=0;i<25;i++)deep_update(&m,(Pair){828,400});
 assert(m.deepScore==16 && m.scatter==0 && m.peak==16);
 for(int i=0;i<5;i++)deep_update(&m,(Pair){900,400});
 assert(m.scatter>8&&m.peak==16);
 Vector first={-12,8},other={13,-10};
 assert(!train_add(&m,(Vector){0,0}));
 assert(!train_add(&m,first));assert(!train_add(&m,other));assert(!m.training);
 assert(!train_add(&m,first));assert(!train_add(&m,first));assert(train_add(&m,first));
 assert(nearest(&m,first)==1 && nearest(&m,other)==0);
 m.slot=1;for(int i=0;i<3;i++)train_add(&m,other);
 assert(nearest(&m,other)==2 && nearest(&m,first)==1);
 m.slot=2;for(int i=0;i<3;i++)train_add(&m,first);
 assert(!nearest(&m,first));
 assert(!nearest(&m,(Vector){0,0}));
 puts("PASS: x16 quarter steps, 4/5 persistence, weak/strong, gain, saturation, median, prior A/P values and 136 indices, profiles, deep scan, settings");
}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.c';p.write_text(c)
 exe=Path(d)/'test.exe'
 subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'gcc',*sys.argv[2:],'-std=c11',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
