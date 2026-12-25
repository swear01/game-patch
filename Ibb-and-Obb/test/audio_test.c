#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int patch_fmod(HMODULE);
#define F(n) ((int(WINAPI*)())GetProcAddress(m,n))
#define CK(x) do{int r_=(x); if(r_){printf("FAIL %s -> %d\n",#x,r_);return 1;}}while(0)
static unsigned sd=12345; static int fb(float x){ int i; memcpy(&i,&x,4); return i; }
static float rnd(float a,float b){ sd=sd*1103515245u+12345u; return a+(b-a)*((sd>>8)&0xffff)/65535.0f; }
/* argv: patch out.wav updates file speakermode */
int main(int c,char**v){ HMODULE m=LoadLibraryA("fmodex.dll"); void*s=0,*snd[4]={0},*ch[4]={0},*dsp=0; int i,k,n,sm,er[8]={0};
  if(c<6) return 2; n=atoi(v[3]); sm=atoi(v[5]);
  if(!m) return 1; if(v[1][0]=='1') { i=patch_fmod(m); printf("patched %d\n",i); if(i<=0) return 3; }
  CK(F("FMOD_System_Create")(&s)); CK(F("FMOD_System_SetOutput")(s,5)); CK(F("FMOD_System_SetSpeakerMode")(s,sm)); CK(F("FMOD_System_Init")(s,32,1,v[2]));
  for(k=0;k<4;k++){ int fl=(k&1?0x10:8)|2|0x40; CK(k<2?F("FMOD_System_CreateStream")(s,v[4],fl,0,&snd[k]):F("FMOD_System_CreateSound")(s,v[4],fl,0,&snd[k])); CK(F("FMOD_System_PlaySound")(s,-1,snd[k],0,&ch[k])); }
  CK(F("FMOD_System_CreateDSPByType")(s,17,&dsp)); CK(F("FMOD_System_AddDSP")(s,dsp,0));
  for(i=0;i<n;i++){ for(k=0;k<4;k++){ float p[3]={rnd(-20,20),rnd(-5,5),rnd(-20,20)},z[3]={0,0,0};
      if(i%50==0) p[0]=p[1]=p[2]=0; if(i%50==1) p[1]=p[2]=0; if(i%50==2) p[0]=p[2]=0;
      er[0]|=F("FMOD_Channel_SetVolume")(ch[k],fb(i%17?rnd(0,0.12f):0.0f));
      if(k&1){ er[1]|=F("FMOD_Channel_Set3DAttributes")(ch[k],p,z); er[2]|=F("FMOD_Channel_Set3DSpread")(ch[k],fb(i%3?rnd(0,360):0.0f)); er[3]|=F("FMOD_Channel_Set3DPanLevel")(ch[k],fb(i%5?rnd(0,1):1.0f)); er[6]|=F("FMOD_Channel_Set3DDopplerLevel")(ch[k],fb(0.0f)); }
      else if(i&32) er[4]|=F("FMOD_Channel_SetSpeakerMix")(ch[k],fb(rnd(0,1)),fb(rnd(0,1)),fb(rnd(0,1)),fb(rnd(0,1)),fb(rnd(0,1)),fb(rnd(0,1)),fb(rnd(0,1)),fb(rnd(0,1)));
      else er[5]|=F("FMOD_Channel_SetPan")(ch[k],fb(i%7?rnd(-1,1):0.0f)); }
    if(i%6==0){ static const float lo[]={-10000,-10000,0.1f,0.1f,-10000,0,-10000,0,0,0,20,-10000},hi[]={0,0,20,2,1000,0.3f,2000,0.1f,100,100,20000,0}; int q=(i/6)%12; er[7]|=F("FMOD_DSP_SetParameter")(dsp,q,fb(rnd(lo[q],hi[q]))); }
    F("FMOD_System_Update")(s); }
  printf("errs"); for(i=0;i<8;i++) printf(" %d",er[i]); printf("\n");
  CK(F("FMOD_System_Release")(s)); return 0; }
