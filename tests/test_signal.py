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
c+=(Path(__file__).parent.parent/'src/ultra.h').read_text().replace('#pragma once','')+'\n'
c+=segment("typedef struct {","static uint8_t adc")+segment("enum Page","} Model;")+"} Model;\n"
c+=segment("static uint16_t median","static Pair point_sample")+segment("static void select_gain","static void stop(")+segment("static int difference","// LF shares")+segment("static uint8_t checksum","static void settings")
c+="""
int main(void){
 {
  Model t={.base={800,400},.noise=8,.gain=3,.count=5};
  for(int i=0;i<5;i++)t.window[i]=t.raw=(Pair){760,400};
  t.confirmed=supported(&t);
  adapt_gain(&t);adapt_gain(&t);assert(t.gain==3);
  adapt_gain(&t);assert(t.gain==2 && t.confirmed==64);
  t.raw=t.base;
  for(int i=0;i<11;i++)adapt_gain(&t);
  assert(t.gain==2);adapt_gain(&t);assert(t.gain==3);
  t.choice=4;t.raw=t.window[0];t.confirmed=supported(&t);
  for(int i=0;i<20;i++)adapt_gain(&t);
  assert(t.gain==3);
  assert(take_print(&t)&&!take_print(&t));
  t.count=5;t.confirmed=supported(&t);assert(!take_print(&t));
  for(int i=0;i<5;i++)t.window[i]=t.raw=(Pair){788,400};
  t.confirmed=supported(&t);assert(take_print(&t)&&!t.match);
  t.prints=(PrintSet){.generation=1,.valid=1,.version=1};
  t.prints.item[0]=t.trial;t.prints.check=crc8((uint8_t*)&t.prints,offsetof(PrintSet,check));
  assert(valid_print(&t.prints)&&find_print(&t.prints,t.trial)==1);
  t.trial.farther.a=12;assert(!find_print(&t.prints,t.trial));
  t.trial.farther.a=-12;t.prints.item[1]=t.trial;t.prints.valid=3;
  assert(!valid_print(&t.prints)&&!find_print(&t.prints,t.trial));
  uint8_t out[16];packet(&t,out);
  assert(out[0]==88&&out[13]==16&&out[14]==29&&out[15]==crc8(out,15));
  assert(crc8((const uint8_t*)"123456789",9)==0xf4);
  t.w=t.h=2;t.done=4;t.scores[1]=t.scores[3]=100;
  assert(heat_value(&t,36,15,72,30)==50 && heat_value(&t,72,30,72,30)==100);
  t.done=3;assert(!heat_value(&t,36,15,72,30));
  puts("PASS: auto range, manual lock, two-gap comparison, CRC, interpolation");
 }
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
 assert(m.deepState==DeepMotion);
 Pair quiet[20];for(int i=0;i<20;i++)quiet[i]=m.base;
 m.deepFloor=deep_floor(quiet,m.base,m.noise);
 assert(m.deepFloor==5);
 deep_reset(&m);m.peak=0;
 for(int i=0;i<25;i++)deep_update(&m,(Pair){820,400});
 assert(m.deepState==DeepQuiet&& !m.peak && !m.deepScore);
 for(int i=0;i<25;i++)deep_update(&m,(Pair){824,400});
 assert(m.deepState==DeepTrace&& !m.peak && !m.deepScore && m.deepHints==5);
 for(int i=0;i<25;i++)deep_update(&m,(Pair){825,400});
 assert(m.deepState==DeepWeak && m.deepScore==4 && m.peak==4);
 for(int i=0;i<25;i++)deep_update(&m,(Pair){828,400});
 assert(m.deepState==DeepSignal && m.deepScore==16 && m.peak==16);
 deep_reset(&m);m.peak=0;
 for(int i=0;i<25;i++)deep_update(&m,i<15?(Pair){825,400}:(Pair){807,400});
 assert(m.deepState==DeepMotion && !m.peak);
 for(int i=0;i<25;i++)deep_update(&m,i%5==2?(Pair){890,400}:m.base);
 assert(m.deepState==DeepQuiet && !m.peak);
 uint16_t ref[11]={2609,2610,2611,2613,2611,2612,2613,2610,2611,2610,2650};
 lf_calibrate(&m,ref,11);
 assert(m.lfRef==2611&&m.lfLimit==8&&!m.lfCount);
 for(int i=0;i<5;i++)lf_update(&m,i%2?2615:2609);
 assert(!m.lfConfirmed && !m.lfVotes);
 for(int i=0;i<3;i++)lf_update(&m,2590);
 assert(!m.lfConfirmed && m.lfVotes==3);
 lf_update(&m,2591); assert(m.lfConfirmed && m.lfVotes==4);
 lf_update(&m,2610); assert(!m.lfConfirmed);
 lf_update(&m,0); assert(!m.lfCount && !m.lfNow && !m.lfConfirmed);
 for(int i=0;i<5;i++)lf_update(&m,i%2?2590:2632);
 assert(!m.lfConfirmed);
 for(int i=0;i<5;i++)lf_update(&m,2632);
 assert(m.lfConfirmed && m.lfVotes==5);
 lf_calibrate(&m,ref,7);assert(!m.lfRef && !m.lfConfirmed && !m.lfNow);
 uint16_t bad[8]={2510,2511,2550,2570,2580,2590,2600,2630};
 lf_calibrate(&m,bad,8);assert(!m.lfRef);
 puts("PASS: deep signal, trace, weak, transitions, spikes, quiet, LF polarity, dropout and noise");
 deep_reset(&m);
 for(int i=0;i<25;i++)deep_update(&m,(Pair){825,400});
 assert(m.weakRun==1);
 for(int i=0;i<5;i++)deep_update(&m,(Pair){825,400});
 assert(m.weakRun==2);
 for(int i=0;i<25;i++)deep_update(&m,m.base);
 assert(!m.weakRun);
 UltraData u={0};
 for(int k=0;k<3;k++)for(int i=0;i<100;i++)for(int j=0;j<4;j++){
    u.pulse[k][i].a[j]=204;
    u.pulse[k][i].p[j]=99;
 }
 for(int k=0;k<3;k++)ultra_analyze(u.pulse[k],&u.stats[k]);
 UltraStats *a=u.stats,*b=a+1,*c=a+2;
 UltraResult r=ultra_compare(a,b,c,16);
 assert(r.state==UQuiet && r.level==0 && !r.score && !r.votes);
 for(int shift=1;shift<=12;shift++){
     for(int i=0;i<100;i++)for(int j=0;j<4;j++)u.pulse[1][i].p[j]=99+shift;
     ultra_analyze(u.pulse[1],b);
     r=ultra_compare(a,b,c,16);
     assert(r.step==shift*32 && r.votes==10);
     if(shift<=2) assert(r.state==UTrace && !r.score && !r.level);
     else assert(r.state==UHit && r.score==(shift>=9?100:(shift-2)*16));
     assert(!ultra_compare(a,b,NULL,16).level);
     assert(ultra_compare(a,b,b,16).state==UDrift);
 }
 for(int i=0;i<100;i++)for(int j=0;j<4;j++)u.pulse[1][i].p[j]=101+(j==0);
 ultra_analyze(u.pulse[1],b);
 r=ultra_compare(a,b,c,16);
 assert(r.state==UWeak && r.level==1 && r.score==4);
 for(int i=0;i<100;i++)u.pulse[1][i]=u.pulse[0][i];
 u.pulse[1][12].p[0]=215;
 ultra_analyze(u.pulse[1],b);assert(ultra_compare(a,b,c,16).state==UQuiet);
 for(int i=40;i<80;i++)for(int j=0;j<4;j++)u.pulse[1][i].p[j]=129;
 ultra_analyze(u.pulse[1],b);assert(ultra_compare(a,b,c,16).state==UMotion);
 for(int i=0;i<4;i++)u.pulse[1][0].a[i]=0;
 ultra_analyze(u.pulse[1],b);assert(ultra_compare(a,b,c,16).state==UInvalid);
 *b=*a; b->center.p+=48;
 for(int i=0;i<7;i++)b->block[i].p+=48;
 assert(ultra_compare(a,b,c,16).state==UMotion);
 b->block[7].p+=48;
 assert(ultra_compare(a,b,c,16).state==UTrace);
 a->spread=48; assert(ultra_compare(a,b,c,16).state==UQuiet);
 puts("PASS: Ultra 3 x 100, blank, sub-threshold, weak, gain, new baseline, partial votes, jitter, clipping, drift, motion");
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
