// Spike-64K: 100% From-Scratch Single-File C++20 Chess Engine + Self-Play Micro-NNUE
#pragma GCC optimize("O3")
#include<bits/stdc++.h>
#if defined(__x86_64__)&&defined(__GNUC__)
#define X6
#include<immintrin.h>
#define TC __attribute__((target_clones("default","arch=x86-64-v3")))
#else
#define TC
#endif
#define AI __attribute__((always_inline)) inline
using namespace std;
using u8=uint8_t;using u16=uint16_t;using u32=unsigned;using u64=uint64_t;
using i16=short;using i64=long long;
#define F(i,n) for(int i=0;i<(n);++i)
#define RT return
#define Z(x) memset(&(x),0,sizeof(x))
#define B1(s) (1ull<<(s))
#define CL clamp
#define EI else if

const char*ND=R"~()~";
const char*SP="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
constexpr u64 F1=0x0101010101010101ull;
constexpr int P=0,N=1,BI=2,R=3,Q=4,K=5,NO=6,MP=128,INF=32000,MATE=30000,MTH=29000;
constexpr i16 NOEV=-32768;
constexpr int SV[7]={100,320,330,500,900,20000,0};
constexpr u16 FQ=0,FD=1,FK=2,FQC=3,FC=4,FE=5;

u16 mk(int f,int t,u16 fl){RT f|(t<<6)|(fl<<12);}
int mf(u16 m){RT m&63;}
int mt(u16 m){RT(m>>6)&63;}
u16 mfl(u16 m){RT m>>12;}
bool mcap(u16 m){RT(mfl(m)&4)!=0;}
bool mpr(u16 m){RT(mfl(m)&8)!=0;}
bool mtact(u16 m){RT(mfl(m)&12)!=0;}
int mppc(u16 m){RT N+(mfl(m)&3);}
AI int plsb(u64&b){int s=countr_zero(b);b&=b-1;RT s;}
AI int pcnt(u64 b){RT popcount(b);}

string muci(u16 m){
 if(!m)RT"0000";
 int f=mf(m),t=mt(m);
 string s{char('a'+(f&7)),char('1'+(f>>3)),char('a'+(t&7)),char('1'+(t>>3))};
 if(mpr(m))s+="nbrq"[mfl(m)&3];
 RT s;
}

u64 KA[64],NA[64],PA[2][64],DM[64],AM[64],FA[8][64],ZP[2][6][64],ZC[16],ZE[8],ZS;
u8 FRA[8][64],CM[64];
int LMR[64][64];
bool AVX;

void init(){
#ifdef X6
 AVX=__builtin_cpu_supports("avx2");
#endif
 memset(CM,15,64);CM[0]=13;CM[4]=12;CM[7]=14;CM[56]=7;CM[60]=3;CM[63]=11;
 u64 sd=0x517cc1b727220a95ull;
 auto nx=[&]{sd+=0x9e3779b97f4a7c15ull;u64 z=sd;z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;RT z^(z>>31);};
 F(c,2)F(p,6)F(s,64)ZP[c][p][s]=nx();
 F(i,16)ZC[i]=nx();
 F(i,8)ZE[i]=nx();
 ZS=nx();
 F(f,8)F(o,64){
  u8 oo=o<<1,a=0;
  for(int x=f+1;x<8;++x){a|=1u<<x;if(oo&(1u<<x))break;}
  for(int x=f-1;x>=0;--x){a|=1u<<x;if(oo&(1u<<x))break;}
  FRA[f][o]=a;
 }
 F(r,8)F(o,64){
  u64 a=0;auto h=[&](int y){RT y>0&&y<7&&(o&(1<<(6-y)));};
  for(int y=r+1;y<8;++y){a|=B1(y*8);if(h(y))break;}
  for(int y=r-1;y>=0;--y){a|=B1(y*8);if(h(y))break;}
  FA[r][o]=a;
 }
 const int kd[8][2]={{2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};
 F(sq,64){
  int r=sq>>3,f=sq&7;
  for(auto&d:kd){int y=r+d[0],x=f+d[1];if((y|x)>=0&&y<8&&x<8)NA[sq]|=B1(y*8+x);}
  for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)if(y||x){int a=r+y,b=f+x;if((a|b)>=0&&a<8&&b<8)KA[sq]|=B1(a*8+b);}
  u64 m=B1(sq);
  PA[0][sq]=((m&~F1)<<7)|((m&~(F1<<7))<<9);
  PA[1][sq]=((m&~F1)>>9)|((m&~(F1<<7))>>7);
  F(s2,64){int r2=s2>>3,f2=s2&7;if(r2-f2==r-f)DM[sq]|=B1(s2);if(r2+f2==r+f)AM[sq]|=B1(s2);}
 }
 for(int d=1;d<64;++d)for(int m=1;m<64;++m)LMR[d][m]=lround(0.75+log(d)*log(m)/2.25);
}

AI u64 ratt(int sq,u64 occ){
 int r=sq>>3,f=sq&7;
 u64 ro=((occ>>(r*8))>>1)&63,fo=(((occ>>f)&F1)*0x0080402010080400ull)>>58;
 RT(u64(FRA[f][ro])<<(r*8))|(FA[r][fo]<<f);
}
AI u64 batt(int sq,u64 occ){
 int f=sq&7;
 u64 d=(((occ&DM[sq])*F1)>>57)&63,a=(((occ&AM[sq])*F1)>>57)&63;
 RT(DM[sq]&(u64(FRA[f][d])*F1))|(AM[sq]&(u64(FRA[f][a])*F1));
}

bool non=0,npw=0;int nkb=1,nH=64,nqa=128,nqb=64,nsc=400,nsa=0,nsab=0;
vector<i16>nfw,nfb,now_;int nob[8]{};
int kbuk(int k,int s){
// @KB_MULTI_START
 if(nkb>1){
  int rk=s?k^56:k,r=rk>>3,f=rk&7;
  if(nkb==2)RT r>=2;
  if(f>=4)f=7-f;
  RT r<2?(f>=2):(r<4?2:3);
 }
// @KB_MULTI_END
 (void)k;(void)s;RT 0;
}
int nfi(int s,int k,int c,int p,int sq){
 RT kbuk(k,s)*768+(c!=s)*384+p*64+((s?sq^56:sq)^((k&7)>=4?7:0));
}
bool nload(){
 size_t len=strlen(ND);if(len<20)RT 0;
 size_t p=0;
 auto r1=[&]{while(p<len&&u8(ND[p])<=32)++p;RT p<len?int(u8(ND[p++]))-33:0;};
 auto r2=[&]{int a=r1();RT a*93+r1();};
 auto r4=[&]{u32 v=0;F(i,5)v=v*93+r1();RT v;};
 u8 fl=r1();npw=fl&1;nkb=r1();nH=r2();nqa=r2();nqb=r2();int sft=r1(),sout=r1();nsc=r2();
 if(nkb<1||nkb>4||nH<16||nH>256)RT 0;
 F(i,8)nob[i]=int(r4())-1000000000;
 int sb=0,fr[2048]{},cm[2049]{},zr=0,nx=-1;u16 lt[4096];u32 x=0;
 auto init_s=[&]{
  sb=r2()-4096;int ns=r2();cm[0]=0;zr=0;nx=-1;
  F(s,ns){int f=r1();if(f>=46)f=(f-46)*93+r1();fr[s]=f;cm[s+1]=cm[s]+f;for(int k=cm[s];k<cm[s+1];++k)lt[k]=s;}
  x=r4();
 };
 auto rs=[&]{
  u32 sl=x&4095;int s=lt[sl];
  x=fr[s]*(x>>12)+(sl-cm[s]);
  while(x<(1u<<23))x=x*93+r1();
  RT s;
 };
 auto dec=[&]{
  if(zr){--zr;RT 0;}
  int s=nx>=0?nx:rs();nx=-1;
  if(s<2){int pw=1;while(s<2){zr+=(s+1)*pw;pw<<=1;s=rs();}nx=s;--zr;RT 0;}
  RT s-2+sb;
 };
 init_s();
 int oi=npw?nH:2*nH;
 nfw.assign(size_t(nkb)*768*nH,0);nfb.assign(nH,0);now_.assign(size_t(8)*oi,0);
 F(bk,nkb)F(h,nH)F(pc,12){
  int g[8][8];
  F(r,8)F(f,8){
   int pr=(r|f)==0?0:(r==0?g[0][f-1]:(f==0?g[r-1][0]:(g[r][f-1]+g[r-1][f])>>1));
   g[r][f]=pr+dec();
   nfw[(size_t(bk)*768+pc*64+r*8+f)*nH+h]=g[r][f]*sft;
  }
 }
// @KB_MULTI_START
 for(int bk=1;bk<nkb;++bk)F(i,768*nH)nfw[size_t(bk)*768*nH+i]+=nfw[i];
// @KB_MULTI_END
 init_s();
 for(auto&v:nfb)v=dec()*sft;
 for(auto&v:now_)v=dec()*sout;
 nsa=(nqa&(nqa-1))|(nqb&(nqb-1))?0:countr_zero(u32(nqa));nsab=nsa+countr_zero(u32(nqb));
 RT non=1;
}

#ifdef X6
#define V __m256i
#define AT static inline __attribute__((target("avx2")))
#define LD(p) _mm256_load_si256((const V*)(p))
#define LU(p) _mm256_loadu_si256((const V*)(p))
#define ST(p,x) _mm256_store_si256((V*)(p),x)
#define A16 _mm256_add_epi16
#define S16 _mm256_sub_epi16
#define MN16 _mm256_min_epi16
#define MX16 _mm256_max_epi16
#define ML16 _mm256_mullo_epi16
#define MD16 _mm256_madd_epi16
#define A32 _mm256_add_epi32
AT void a0(i16*a,const i16*w,int n){
 for(int i=0;i<n;i+=16)ST(a+i,A16(LD(a+i),LU(w+i)));
}
AT void a1(i16*d,const i16*s,const i16*a,const i16*b,int n){
 for(int i=0;i<n;i+=16)ST(d+i,S16(A16(LD(s+i),LU(a+i)),LU(b+i)));
}
AT void a2(i16*d,const i16*s,const i16*a,const i16*b,const i16*c,int n){
 for(int i=0;i<n;i+=16)ST(d+i,S16(S16(A16(LD(s+i),LU(a+i)),LU(b+i)),LU(c+i)));
}
// @SCRELU_START
AT i64 asc(const i16*u,const i16*t,const i16*wu,const i16*wt,int n,int q){
 V z=_mm256_setzero_si256(),m=_mm256_set1_epi16(q),a=z;
 for(int i=0;i<n;i+=16){
  V x=MN16(MX16(LD(u+i),z),m),y=MN16(MX16(LD(t+i),z),m);
  a=A32(a,A32(MD16(ML16(x,LU(wu+i)),x),MD16(ML16(y,LU(wt+i)),y)));
 }
 alignas(32)int o[8];ST(o,a);i64 s=0;F(k,8)s+=o[k];RT s;
}
// @SCRELU_END
// @PW_START
AT i64 apw(const i16*u,const i16*t,const i16*wu,const i16*wt,int h,int q){
 V z=_mm256_setzero_si256(),m=_mm256_set1_epi16(q),a=z;
 for(int i=0;i<h;i+=16){
  V u0=MN16(MX16(LD(u+i),z),m),u1=MN16(MX16(LD(u+h+i),z),m);
  V t0=MN16(MX16(LD(t+i),z),m),t1=MN16(MX16(LD(t+h+i),z),m);
  a=A32(a,A32(MD16(ML16(u0,LU(wu+i)),u1),MD16(ML16(t0,LU(wt+i)),t1)));
 }
 alignas(32)int o[8];ST(o,a);i64 s=0;F(k,8)s+=o[k];RT s;
}
// @PW_END
#endif

struct Board{
 u64 bb[2][6]{},occ[2]{},all=0,h=0,ph=0,nph[2]{},mh=0;
 u8 ml[64],side=0,cas=0,ep=64,hm=0;u16 fm=1;

 void clr(){Z(*this);memset(ml,NO,64);ep=64;fm=1;}
 AI int ksq(int c)const{RT countr_zero(bb[c][K]);}
 AI bool has_np(int c)const{RT(bb[c][N]|bb[c][BI]|bb[c][R]|bb[c][Q])!=0;}
 AI bool att(int sq,int by)const{
  if((PA[by^1][sq]&bb[by][P])|(NA[sq]&bb[by][N])|(KA[sq]&bb[by][K]))RT 1;
  u64 rq=bb[by][R]|bb[by][Q],bq=bb[by][BI]|bb[by][Q];
  RT(rq&&(ratt(sq,all)&rq))||(bq&&(batt(sq,all)&bq));
 }
 AI bool chk(int c)const{RT att(ksq(c),c^1);}
 AI void xr(int c,int p,int sq){
  u64 m=B1(sq),z=ZP[c][p][sq];
  bb[c][p]^=m;occ[c]^=m;all^=m;h^=z;
  if(p==P)ph^=z;else{nph[c]^=z;if(p==N||p==BI||p==K)mh^=z;}
 }
 AI void put(int c,int p,int sq){xr(c,p,sq);ml[sq]=p;}
 AI void rem(int c,int p,int sq){xr(c,p,sq);ml[sq]=NO;}
 bool fen(const string&fs){
  clr();istringstream ss(fs);string bs,sd,cs,es;
  if(!(ss>>bs>>sd))RT 0;
  int r=7,f=0;
  for(char ch:bs){
   if(ch=='/'){if(f!=8||!r)RT 0;--r;f=0;}
   else if(ch>='1'&&ch<='8'){f+=ch-'0';if(f>8)RT 0;}
   else{
    if(f>=8)RT 0;
    const char*pt=strchr("pnbrqk",tolower(u8(ch)));if(!pt)RT 0;
    put(ch<'a'?0:1,pt-"pnbrqk",r*8+f);++f;
   }
  }
  if(r||f!=8)RT 0;
  if(sd=="w")side=0;else if(sd=="b")side=1;else RT 0;
  if(pcnt(bb[0][K])!=1||pcnt(bb[1][K])!=1||pcnt(occ[0])>16||pcnt(occ[1])>16)RT 0;
  if((bb[0][P]|bb[1][P])&((255ull<<56)|255))RT 0;
  if(chk(side^1))RT 0;
  if(ss>>cs)for(char ch:cs){const char*q=strchr("KQkq",ch);if(q)cas|=1<<(q-"KQkq");}
  constexpr u8 ck[6]={4,7,0,60,63,56},cp_[6]={K,R,R,K,R,R},cm_[6]={3,1,2,12,4,8};
  F(i,6)if(!(bb[i>=3][cp_[i]]&B1(ck[i])))cas&=~cm_[i];
  if(ss>>es&&es.size()==2){
   int ef=es[0]-'a',er=es[1]-'1';
   if(ef>=0&&ef<8&&(side?er==2:er==5)){
    int sq=er*8+ef,ps=side?sq+8:sq-8;
    if(!(all&B1(sq))&&(bb[side^1][P]&B1(ps)))ep=sq;
   }
  }
  int a=0,b=1;if(ss>>a)hm=CL(a,0,255);if(ss>>b)fm=CL(b,1,9999);
  h^=ZC[cas];if(ep<64)h^=ZE[ep&7];if(side)h^=ZS;
  RT 1;
 }
 AI bool make(u16 m){
  int us=side,th=us^1,f=mf(m),t=mt(m);u16 fl=mfl(m);
  int pc=ml[f],cp=fl==FE?P:ml[t];
  if(ep<64){h^=ZE[ep&7];ep=64;}
  h^=ZC[cas];rem(us,pc,f);
  if(fl==FE)rem(th,P,us?t+8:t-8);else if(cp!=NO)rem(th,cp,t);
  put(us,mpr(m)?mppc(m):pc,t);
  if(fl==FD){ep=us?f-8:f+8;h^=ZE[ep&7];}
  else if(fl==FK||fl==FQC){int k=fl==FK;rem(us,R,(us?56:0)+(k?7:0));put(us,R,(us?56:0)+(k?5:3));}
  cas&=CM[f]&CM[t];h^=ZC[cas];
  hm=(pc==P||cp!=NO)?0:hm+1;
  if(us)++fm;
  side=th;h^=ZS;
  RT!chk(us);
 }
 void make_null(){if(ep<64){h^=ZE[ep&7];ep=64;}side^=1;h^=ZS;}
 AI bool insuff()const{
  if(bb[0][P]|bb[1][P]|bb[0][R]|bb[1][R]|bb[0][Q]|bb[1][Q])RT 0;
  u64 bn=bb[0][N]|bb[1][N],bs=bb[0][BI]|bb[1][BI];
  int m0=pcnt(bb[0][N]|bb[0][BI]),m1=pcnt(bb[1][N]|bb[1][BI]);
  if(m0+m1<=1||(m0==2&&!m1&&!bb[0][BI])||(m1==2&&!m0&&!bb[1][BI]))RT 1;
  constexpr u64 LS=0x55AA55AA55AA55AAull;
  RT!bn&&(!(bs&LS)||!(bs&~LS));
 }
 bool eq(const Board&o)const{RT side==o.side&&cas==o.cas&&!memcmp(bb,o.bb,sizeof(bb));}
};

struct ML{u16 m[256];int n=0;void push(u16 x){m[n++]=x;}};

TC void gen(const Board&b,ML&l,bool tc){
 int us=b.side,th=us^1;u64 own=b.occ[us],opp=b.occ[th],occ=b.all,emp=~occ,pw=b.bb[us][P];
 constexpr u64 NA_=~F1,NH_=~(F1<<7);
 auto ep=[&](u64 x,int d,bool c){
  while(x){int t=plsb(x),f=t-d,k=c?12:8;l.push(mk(f,t,k+3));
   if(!tc){l.push(mk(f,t,k));l.push(mk(f,t,k+2));l.push(mk(f,t,k+1));}}
 };
 auto sh=[&](u64 x,int d){RT d>0?(x<<d):(x>>-d);};
 u64 prm=us?255ull<<8:255ull<<48,pr=pw&prm,nm=pw&~prm;
 int up=us?-8:8,dl=us?-9:7,dr=us?-7:9;
 u64 s1=sh(nm,up)&emp;
 if(!tc){
  u64 s2=sh(s1&(us?255ull<<40:255ull<<16),up)&emp,t1=s1;
  while(t1){int t=plsb(t1);l.push(mk(t-up,t,FQ));}
  while(s2){int t=plsb(s2);l.push(mk(t-2*up,t,FD));}
 }
 u64 cl=sh(nm&NA_,dl)&opp,cr=sh(nm&NH_,dr)&opp;
 while(cl){int t=plsb(cl);l.push(mk(t-dl,t,FC));}
 while(cr){int t=plsb(cr);l.push(mk(t-dr,t,FC));}
 if(pr){ep(sh(pr,up)&emp,up,0);ep(sh(pr&NA_,dl)&opp,dl,1);ep(sh(pr&NH_,dr)&opp,dr,1);}
 if(b.ep<64){u64 ea=PA[th][b.ep]&pw;while(ea)l.push(mk(plsb(ea),b.ep,FE));}
 auto em=[&](int f,u64 a){u64 c=a&opp;while(c)l.push(mk(f,plsb(c),FC));if(!tc){u64 q=a&emp;while(q)l.push(mk(f,plsb(q),FQ));}};
 for(u64 x=b.bb[us][N];x;){int f=plsb(x);em(f,NA[f]&~own);}
 for(u64 x=b.bb[us][BI];x;){int f=plsb(x);em(f,batt(f,occ)&~own);}
 for(u64 x=b.bb[us][R];x;){int f=plsb(x);em(f,ratt(f,occ)&~own);}
 for(u64 x=b.bb[us][Q];x;){int f=plsb(x);em(f,(ratt(f,occ)|batt(f,occ))&~own);}
 int ks=b.ksq(us);em(ks,KA[ks]&~own);
 if(!tc){
  int s=us?56:0,k0=s+4;u8 kr=us?4:1,qr=us?8:2;
  if((b.cas&kr)&&!(occ&(0x60ull<<s))&&!b.att(k0,th)&&!b.att(k0+1,th)&&!b.att(k0+2,th))l.push(mk(k0,k0+2,FK));
  if((b.cas&qr)&&!(occ&(0x0Eull<<s))&&!b.att(k0,th)&&!b.att(k0-1,th)&&!b.att(k0-2,th))l.push(mk(k0,k0-2,FQC));
 }
}

u16 parse_mv(const Board&b,string s){
 for(char&c:s)c=tolower(u8(c));
 ML l;gen(b,l,0);
 F(i,l.n)if(muci(l.m[i])==s){Board nb=b;if(nb.make(l.m[i]))RT l.m[i];}
 RT 0;
}

TC bool see_ge(const Board&b,u16 m,int thr){
 int f=mf(m),t=mt(m);u16 fl=mfl(m);
 int nv=mpr(m)?SV[mppc(m)]:SV[b.ml[f]];
 int v=(fl==FE?SV[P]:SV[b.ml[t]])-thr+(mpr(m)?SV[mppc(m)]-SV[P]:0);
 if(v<0)RT 0;
 if((v-=nv)>=0)RT 1;
 u64 occ=(b.all^B1(f))|B1(t);
 if(fl==FE)occ^=B1(b.side?t+8:t-8);
 u64 bq=b.bb[0][BI]|b.bb[1][BI]|b.bb[0][Q]|b.bb[1][Q],rq=b.bb[0][R]|b.bb[1][R]|b.bb[0][Q]|b.bb[1][Q];
 u64 at=((PA[1][t]&b.bb[0][P])|(PA[0][t]&b.bb[1][P])|(NA[t]&(b.bb[0][N]|b.bb[1][N]))|(KA[t]&(b.bb[0][K]|b.bb[1][K]))|(batt(t,occ)&bq)|(ratt(t,occ)&rq))&occ;
 int stm=b.side^1;
 for(;;){
  u64 mn=at&b.occ[stm];if(!mn)break;
  int p=0;u64 bp=0;for(;p<=K;++p)if((bp=mn&b.bb[stm][p]))break;
  occ^=B1(countr_zero(bp));
  if(p==P||p==BI||p==Q)at|=batt(t,occ)&bq;
  if(p==R||p==Q)at|=ratt(t,occ)&rq;
  at&=occ;stm^=1;v=-v-1-SV[p];
  if(v>=0){if(p==K&&(at&b.occ[stm]))stm^=1;break;}
 }
 RT stm!=b.side;
}

// @FB_START
int eval_fb(const Board&b){
 constexpr int MG[6]={82,337,365,477,1025,0},EG[6]={94,281,297,512,936,0},PH[6]={0,1,1,2,4,0},PP[8]={0,-8,-4,4,14,28,52,0},CE[8]={-12,-4,4,10,10,4,-4,-12};
 int mg=0,eg=0,ph=0;
 F(c,2){int sg=c?-1:1;F(p,6)for(u64 x=b.bb[c][p];x;){
  int sq=plsb(x),r=c?(7-(sq>>3)):(sq>>3),f=sq&7;ph+=PH[p];
  int pm=MG[p],pe=EG[p];
  if(p==P){pm+=PP[r]+CE[f];pe+=PP[r]*2;}
  else if(p==N||p==BI){pm+=CE[r]+CE[f];pe+=(CE[r]+CE[f])/2;}
  else if(p==R&&r==6){pm+=20;pe+=24;}
  else if(p==K){pm+=(r?(-r*8):16)-CE[f];pe+=CE[r]+CE[f];}
  mg+=sg*pm;eg+=sg*pe;
 }}
 int p=min(ph,24),sc=(mg*p+eg*(24-p))/24;
 RT(b.side?-sc:sc)+12;
}
// @FB_END

struct Acc{alignas(64)i16 v[2][256];int ks[2];}nst[MP+4];
int nsp=0;
AI const i16*wp(int s,int k,int c,int p,int sq){RT&nfw[size_t(nfi(s,k,c,p,sq))*nH];}
TC void ref_s(const Board&b,int s){
 int k=b.ksq(s);nst[nsp].ks[s]=k;i16*a=nst[nsp].v[s];
 memcpy(a,&nfb[0],nH*2);
 F(c,2)F(p,6)for(u64 x=b.bb[c][p];x;){
  const i16*w=wp(s,k,c,p,plsb(x));
#ifdef X6
  if(AVX){a0(a,w,nH);continue;}
#endif
  F(i,nH)a[i]+=w[i];
 }
}
void refresh(const Board&b){nsp=0;if(non){ref_s(b,0);ref_s(b,1);}}
TC void npush(const Board&b,u16 m,int mv,int cp){
 if(!non)RT;
 int pr=nsp++,us=b.side^1,op=b.side,f=mf(m),t=mt(m);u16 fl=mfl(m);
 int pl=mpr(m)?mppc(m):mv;
 F(s,2){
  int nk=b.ksq(s),ok=nst[pr].ks[s];
  if(s==us&&mv==K&&(kbuk(nk,s)!=kbuk(ok,s)||((nk&7)>=4)!=((ok&7)>=4))){ref_s(b,s);continue;}
  nst[nsp].ks[s]=nk;
  i16*dv=nst[nsp].v[s],*sv=nst[pr].v[s];
  const i16*wa=wp(s,nk,us,pl,t),*ws=wp(s,nk,us,mv,f);
  auto da=[&](i16*d,const i16*sr,const i16*a,const i16*sb){
#ifdef X6
   if(AVX){a1(d,sr,a,sb,nH);RT;}
#endif
   F(i,nH)d[i]=sr[i]+a[i]-sb[i];
  };
  if(fl==FK||fl==FQC){
   da(dv,sv,wa,ws);
   int k=fl==FK,rf=(us?56:0)+(k?7:0),rt=(us?56:0)+(k?5:3);
   da(dv,dv,wp(s,nk,us,R,rt),wp(s,nk,us,R,rf));
  }EI(cp!=NO){
   const i16*wc=wp(s,nk,op,cp,fl==FE?(us?t+8:t-8):t);
#ifdef X6
   if(AVX){a2(dv,sv,wa,ws,wc,nH);continue;}
#endif
   F(i,nH)dv[i]=sv[i]+wa[i]-ws[i]-wc[i];
  }else da(dv,sv,wa,ws);
 }
}
void npop(){if(non&&nsp>0)--nsp;}
TC int neval(const Board&b){
// @FB_CALL_START
 if(!non)RT eval_fb(b);
// @FB_CALL_END
 int qa=nqa,qb=nqb,ob=CL((pcnt(b.all)-2)/4,0,7);
 const i16*u=nst[nsp].v[b.side],*t=nst[nsp].v[b.side^1];i64 sum=0;
// @PW_CALL_START
 if(npw){
  int hf=nH/2;const i16*wu=&now_[size_t(ob)*nH],*wt=wu+hf;
#ifdef X6
  if(AVX)sum=apw(u,t,wu,wt,hf,qa);else
#endif
  F(i,hf){int u0=CL<int>(u[i],0,qa),u1=CL<int>(u[hf+i],0,qa),t0=CL<int>(t[i],0,qa),t1=CL<int>(t[hf+i],0,qa);sum+=i64(u0*u1)*wu[i]+i64(t0*t1)*wt[i];}
 }else
// @PW_CALL_END
 {
// @SCRELU_CALL_START
  const i16*wu=&now_[size_t(ob)*(2*nH)],*wt=wu+nH;
#ifdef X6
  if(AVX)sum=asc(u,t,wu,wt,nH,qa);else
#endif
  F(i,nH){int vu=CL<int>(u[i],0,qa),vt=CL<int>(t[i],0,qa);sum+=i64(vu*vu)*wu[i]+i64(vt*vt)*wt[i];}
// @SCRELU_CALL_END
 }
 if(nsa){
  i64 q=(sum+(sum<0?qa-1:0))>>nsa,r=(q+nob[ob])*nsc;
  RT(r+(r<0?qa*qb-1:0))>>nsab;
 }
 RT((sum/qa+nob[ob])*nsc)/(qa*qb);
}

struct TTE{u64 key;u16 bm;i16 sc,ev;u8 d,ba;};
int s2tt(int s,int p){RT s>=MTH?s+p:(s<=-MTH?s-p:s);}
int sftt(int s,int p){RT s>=MTH?s-p:(s<=-MTH?s+p:s);}

vector<TTE>tte;size_t ttmk=0;u8 ttag=0,ggen=1;
void tt_rs(size_t mb){
 size_t n=max<size_t>(1024,max<size_t>(1,mb)*1048576/sizeof(TTE)),p=1024;
 while(p*2<=n)p*=2;
 tte.assign(p,{});for(size_t i=0;i<p;i+=256)tte[i].key=0;ttmk=p-1;ttag=0;ggen=1;
}
void tt_cl(){memset(&tte[0],0,tte.size()*sizeof(TTE));ttag=0;ggen=1;}
AI void pref(u64 h){__builtin_prefetch(&tte[h&ttmk],0,3);}
AI bool probe(u64 h,TTE&o){const TTE&s=tte[h&ttmk];if(s.key==((h&~255ull)|ggen)&&(s.ba&3)){o=s;RT 1;}RT 0;}
AI void store(u64 h,u16 bm,int sc,int ev,int d,u8 bd,int p){
 TTE&s=tte[h&ttmk];u64 k=(h&~255ull)|ggen;u8 dd=CL(d,0,255),ob=s.ba&3,oa=s.ba>>2;bool st=(s.key&255)!=ggen,sm=s.key==k&&ob;
 if(sm&&bd!=1&&dd+4<s.d){if(bm)s.bm=bm;s.ba=ob|(ttag<<2);RT;}
 if(!ob||st||oa!=ttag||sm||bd==1||dd+2>=s.d){
  if(bm||!sm)s.bm=bm;
  s.key=k;s.sc=s2tt(sc,p);s.ev=ev==NOEV?NOEV:CL(ev,-30000,30000);
  s.d=dd;s.ba=(bd&3)|(ttag<<2);
 }
}

using Clk=chrono::steady_clock;
template<class A_>void hv3(A_&a){for(auto&x:a)for(auto&y:x)for(auto&v:y)v/=2;}
int cap_p(const Board&b,u16 m){RT mfl(m)==FE?P:b.ml[mt(m)];}

constexpr int HM=16384,CS=16384,CM_=CS-1,CSC=256,CMX=CSC*32,PS=256,PM=PS-1;
u64 nodes=0,maxn=~0ull,hst[1024]{},rn[4096]{};
int sel=0,cont=15,maxd=64,hlen=0,pvl[MP]{},evs[MP]{},mp[MP]{},mto[MP]{},nmp_p=0,isc=-INF;
i64 soft=1ll<<60,hard=1ll<<60;bool ft=0,stop=0;
Clk::time_point t0;
u16 pv[MP][MP]{},excl[MP]{},ibm=0;u8 dext[MP]{};vector<u16>alw;
AI void ph_(u64 h){hst[hlen++]=h;pref(h);}
struct{
 u16 kil[MP][2],cmv[64][64];
 int hi[2][64][64],chi[6][64][6];
 i16 ch1[6][64][64],phi[PS][6][64],pc[2][CS],npc[2][2][CS],mc[2][CS],cc1[2][6][64],cc2[2][6][64];
}T{};

void reset(){if(!++ggen)tt_cl();Z(T);}
i64 elms(){RT chrono::duration_cast<chrono::milliseconds>(Clk::now()-t0).count();}
AI bool chk_lim(){if(stop)RT 1;if(!(nodes&511)&&(nodes>=maxn||elms()>=hard)){stop=1;RT 1;}RT 0;}
AI bool is_rep(const Board&b,int ply){
 int lim=min<int>(b.hm,hlen-1),rp=0;
 for(int k=2;k<=lim;k+=2)if(hst[hlen-1-k]==b.h&&(++rp>=2||k<=ply))RT 1;
 RT 0;
}
AI int raw_ev(const Board&b){int s=neval(b);RT b.hm>12?s*max(100,200-int(b.hm))/200:s;}
AI int cdel(const Board&b,int p){
 int s=b.side,d=T.pc[s][b.ph&CM_]+(T.npc[s][0][b.nph[0]&CM_]+T.npc[s][1][b.nph[1]&CM_])*3/4+T.mc[s][b.mh&CM_]/2;
 if(p>=1&&mp[p-1]!=NO)d+=T.cc1[s][mp[p-1]][mto[p-1]]/2;
 if(p>=2&&mp[p-2]!=NO)d+=T.cc2[s][mp[p-2]][mto[p-2]]/3;
 RT d/CSC;
}
AI int ce(const Board&b,int r,int p){RT CL(r+cdel(b,p),-MTH+100,MTH-100);}
void uc(i16&sl,int sd,int w){sl=CL((sl*(256-w)+sd*w)/256,-CMX,CMX);}
void upd_c(const Board&b,int p,int d,int df){
 int s=b.side,w=min(16,(d*d+2*d+1)/4),sd=CL(df*CSC,-CMX,CMX);
 uc(T.pc[s][b.ph&CM_],sd,w);uc(T.npc[s][0][b.nph[0]&CM_],sd,w);uc(T.npc[s][1][b.nph[1]&CM_],sd,w);uc(T.mc[s][b.mh&CM_],sd,w);
 if(p>=1&&mp[p-1]!=NO)uc(T.cc1[s][mp[p-1]][mto[p-1]],sd,w);
 if(p>=2&&mp[p-2]!=NO)uc(T.cc2[s][mp[p-2]][mto[p-2]],sd,w);
}
AI int draw_sc(const Board&b,int p){
 int n=pcnt(b.all),c=n<=10?0:(n>=22?cont:cont*(n-10)/12),j=(nodes&2)?1:-1;
 RT(p&1)?c+j:-c+j;
}
void uh(int&e,int b){e+=b-e*abs(b)/HM;}
void uh16(i16&e,int b){e=CL(e+b-e*abs(b)/HM,-HM,HM);}
int gch(int p,int t){RT p>=1&&mp[p-1]!=NO?T.ch1[mp[p-1]][mto[p-1]][t]:0;}
void uch(int p,int t,int b){if(p>=1&&mp[p-1]!=NO)uh16(T.ch1[mp[p-1]][mto[p-1]][t],b);}
int gph(const Board&b,int p,int t){RT p<6?T.phi[b.ph&PM][p][t]:0;}
void uph(const Board&b,int p,int t,int x){if(p<6)uh16(T.phi[b.ph&PM][p][t],x);}

AI int sc_mv(const Board&b,u16 m,u16 tm,int ply,u16 pr){
 if(m==tm)RT 2000000;
 if(mpr(m)){int p=mppc(m);RT p==Q?1500000+(mcap(m)?50000:0):(p==N?750000:-600000);}
 if(mcap(m)){
  int a=b.ml[mf(m)],v=cap_p(b,m),ch=a<6&&v<6?T.chi[a][mt(m)][v]:0;
  int mv=SV[v]*16-SV[a]+ch/8;RT see_ge(b,m,0)?1000000+mv:-100000+mv;
 }
 if(ply<MP){if(m==T.kil[ply][0])RT 900000;if(m==T.kil[ply][1])RT 850000;}
 if(pr&&m==T.cmv[mf(pr)][mt(pr)])RT 800000;
 RT T.hi[b.side][mf(m)][mt(m)]+gch(ply,mt(m))+gph(b,b.ml[mf(m)],mt(m));
}
AI u16 pick(ML&l,int*sc,int i){
 int bi=i,bs=sc[i];for(int j=i+1;j<l.n;++j)if(sc[j]>bs){bs=sc[j];bi=j;}
 if(bi!=i){swap(l.m[i],l.m[bi]);swap(sc[i],sc[bi]);}RT l.m[i];
}

TC int qs(const Board&b,int al,int bt,int ply,bool chk){
 if(chk_lim())RT 0;
 if(b.insuff())RT 0;
 if(is_rep(b,ply))RT draw_sc(b,ply);
 if(ply>=MP-1)RT ce(b,raw_ev(b),ply);
 if(ply>sel)sel=ply;
 ++nodes;
 u16 tm=0;TTE te{};bool ht=probe(b.h,te);
 if(ht){tm=te.bm;int ts=sftt(te.sc,ply),bd=te.ba&3;if(bd==1||(bd==2&&ts>=bt)||(bd==3&&ts<=al))RT ts;}
 int oa=al,raw=NOEV,st=-INF;
 if(!chk){
  raw=ht&&te.ev!=NOEV?te.ev:raw_ev(b);
  st=ce(b,raw,ply);
  if(st>=bt)RT st;
  if(st>al)al=st;
 }
 ML l;gen(b,l,!chk);int sc[256];
 F(i,l.n){
  u16 m=l.m[i];
  if(m==tm)sc[i]=2000000;
  EI(mpr(m))sc[i]=mppc(m)==Q?1500000:-500000;
  EI(mcap(m))sc[i]=1000000+SV[cap_p(b,m)]*16-SV[b.ml[mf(m)]];
  else sc[i]=T.hi[b.side][mf(m)][mt(m)];
 }
 int best=chk?-INF:st,leg=0;u16 bm=0;
 F(i,l.n){
  u16 m=pick(l,sc,i);
  if(!chk){
   if(mpr(m)&&mppc(m)!=Q)continue;
   if(st+SV[cap_p(b,m)]+(mpr(m)?800:0)+180<al||!see_ge(b,m,0))continue;
  }
  Board nb=b;int mv=b.ml[mf(m)],cp=cap_p(b,m);
  if(!nb.make(m))continue;
  ++leg;npush(nb,m,mv,cp);ph_(nb.h);
  int s=-qs(nb,-bt,-al,ply+1,nb.chk(nb.side));
  --hlen;npop();if(stop)RT 0;
  if(s>best){best=s;bm=m;if(s>al){al=s;if(s>=bt)break;}}
 }
 if(chk&&!leg)RT-MATE+ply;
 if(b.hm>=100)RT draw_sc(b,ply);
 store(b.h,bm,best,raw,0,best>=bt?2:(best>oa?1:3),ply);
 RT best;
}

TC int ab(const Board&b,int d,int ply,int al,int bt,bool cnull,bool cut,u16 pr){
 if(ply<MP)pvl[ply]=0;
 if(ply>sel)sel=ply;
 if(chk_lim())RT 0;
 bool rt=!ply,ipv=bt-al>1;u16 ex=excl[ply];
 if(!rt){
  if(b.insuff())RT 0;
  if(is_rep(b,ply))RT draw_sc(b,ply);
  int ra=max(al,-MATE+ply),rb=min(bt,MATE-ply-1);if(ra>=rb)RT ra;
 }
 if(ply>=MP-1)RT ce(b,raw_ev(b),ply);
 bool chk=b.chk(b.side);if(chk)++d;
 if(d<=0)RT qs(b,al,bt,ply,0);
 ++nodes;
 u16 tm=0;TTE te{};bool ht=0;
 if(!ex&&probe(b.h,te)){
  ht=1;tm=te.bm;
  if(!ipv&&te.d>=d){int ts=sftt(te.sc,ply),bd=te.ba&3;if(bd==1||(bd==2&&ts>=bt)||(bd==3&&ts<=al))RT ts;}
 }
 int raw=chk?-INF:(ht&&te.ev!=NOEV?te.ev:raw_ev(b));
 int sev=chk?-INF:ce(b,raw,ply);
 evs[ply]=sev;dext[ply]=ply?dext[ply-1]:0;
 bool imp=!chk&&ply>=2&&evs[ply-2]!=-INF&&sev>evs[ply-2];

 if(!ipv&&!chk&&!ex){
  if(d<=7&&abs(bt)<MTH){int mg=75*d-(imp?24:0);if(sev-mg>=bt)RT sev-mg;}
  if(d<=2&&sev+240*d<=al){int q=qs(b,al,bt,ply,0);if(q<=al)RT q;}
  bool tn=!(ht&&(te.ba&3)==3&&sftt(te.sc,ply)<bt);
  if(cnull&&tn&&d>=3&&ply>=nmp_p&&sev>=bt&&b.has_np(b.side)){
   int r=3+d/3+min(3,(sev-bt)/200),nd=max(0,d-1-r);
   mp[ply]=NO;Board nb=b;nb.make_null();ph_(nb.h);
   int s=-ab(nb,nd,ply+1,-bt,-bt+1,0,!cut,0);--hlen;
   if(stop)RT 0;
   if(s>=bt){
    int ret=s>=MTH?bt:s;if(d<14||nmp_p>0)RT ret;
    nmp_p=ply+3*nd/4;int v=ab(b,nd,ply,bt-1,bt,0,0,pr);nmp_p=0;
    if(stop)RT 0;
    if(v>=bt)RT ret;
   }
  }
  if(d>=5&&abs(bt)<MTH){
   int pb=min(MTH-1,bt+200),pd=d-4;ML cs;gen(b,cs,1);
   F(i,cs.n){
    u16 cm=cs.m[i];if(!see_ge(b,cm,pb-sev))continue;
    Board nb=b;int mv=b.ml[mf(cm)],cp=cap_p(b,cm);
    if(!nb.make(cm))continue;
    mp[ply]=mv;mto[ply]=mt(cm);npush(nb,cm,mv,cp);ph_(nb.h);
    int ps=-qs(nb,-pb,-pb+1,ply+1,nb.chk(nb.side));
    if(ps>=pb)ps=-ab(nb,pd,ply+1,-pb,-pb+1,1,!cut,cm);
    --hlen;npop();
    if(stop)RT 0;
    if(ps>=pb)RT ps;
   }
  }
 }
 if(d>=4&&!tm&&!ex)--d;

 ML l;gen(b,l,0);int sc[256];
 F(i,l.n)sc[i]=sc_mv(b,l.m[i],tm,ply,pr);
 int oa=al,best=-INF,leg=0,qc=0,cc=0;u16 bm=0;bool ttc=tm&&mtact(tm);
 pair<u16,int>qt[64];struct{int a,t,v;}ct[32];
 bool fpb=!ipv&&!chk&&d<=3&&abs(al)<MTH&&sev+110*d<=al;

 F(i,l.n){
  u16 m=pick(l,sc,i);
  if(m==ex||(rt&&!alw.empty()&&find(alw.begin(),alw.end(),m)==alw.end()))continue;
  bool iq=!mtact(m),iqp=mpr(m)&&mppc(m)==Q;
  if(leg&&best>-MTH&&!chk){
   if(iq){
    if((!ipv&&d<=4&&leg>=max(2,(3+d*d)/(imp?1:2)))||(fpb&&sc[i]<800000)||(d<=5&&sc[i]<800000&&!see_ge(b,m,-60*d))||(!ipv&&d<=4&&sc[i]<-2048*d))continue;
   }EI(d<=5&&!iqp&&!see_ge(b,m,-100*d))continue;
  }
  int ext=0;
  if(!rt&&d>=8&&m==tm&&!ex&&ht&&te.d>=d-3&&((te.ba&3)==1||(te.ba&3)==2)){
   int ts=sftt(te.sc,ply);
   if(abs(ts)<MTH-100){
    int sb=max(-MTH+1,ts-d*2);excl[ply]=m;
    int ss=ab(b,(d-1)/2,ply,sb-1,sb,1,cut,pr);excl[ply]=0;
    if(ply<MP)pvl[ply]=0;
    if(stop)RT 0;
    if(ss<sb){ext=1;if(!ipv&&ss<sb-25&&dext[ply]<6){ext=2;++dext[ply];}}
    EI(sb>=bt)RT sb;EI(ts>=bt)ext=-1;
   }
  }
  int a=b.ml[mf(m)],v=cap_p(b,m);
  int qh=iq?T.hi[b.side][mf(m)][mt(m)]+gch(ply,mt(m))+gph(b,a,mt(m)):0;
  Board nb=b;if(!nb.make(m))continue;
  mp[ply]=a;mto[ply]=mt(m);npush(nb,m,a,v);ph_(nb.h);++leg;
  u64 n0=nodes;bool gc=nb.chk(nb.side);int nd=max(0,d-1+ext),s;
  if(leg==1)s=-ab(nb,nd,ply+1,-bt,-al,1,!ipv&&!cut,m);
  else{
   int r=0;bool lok=iq||(mpr(m)&&!iqp&&!mcap(m));
   if(d>=3&&leg>=3&&lok&&!chk&&!gc){
    r=LMR[min(d,63)][min(leg,63)]-(ipv?1:(cut?-1:0))-imp+ttc-(sc[i]>=800000)-CL(qh/6000,-2,2);
    r=CL(r,0,max(0,nd-1));
   }
   s=-ab(nb,nd-r,ply+1,-al-1,-al,1,1,m);
   if(s>al&&r>0){int rd=max(1,nd+(s>best+40+2*nd)-(s<best+nd));s=-ab(nb,rd,ply+1,-al-1,-al,1,!cut,m);}
   if(s>al&&s<bt)s=-ab(nb,nd,ply+1,-bt,-al,1,0,m);
  }
  --hlen;npop();
  if(rt)rn[(mf(m)<<6)|mt(m)]+=nodes-n0;
  if(stop)RT 0;
  if(s>best){
   best=s;bm=m;
   if(s>al){
    al=s;if(rt){ibm=m;isc=s;}
    if(ipv&&ply<MP){
     pv[ply][0]=m;int cl=ply+1<MP?min(pvl[ply+1],MP-ply-2):0;
     if(cl>0)memcpy(&pv[ply][1],&pv[ply+1][0],cl*2);
     pvl[ply]=1+cl;
    }
    if(s>=bt){
     int bon=min(2000,d*d*16);
     if(iq){
      if(ply<MP&&T.kil[ply][0]!=m){T.kil[ply][1]=T.kil[ply][0];T.kil[ply][0]=m;}
      if(pr)T.cmv[mf(pr)][mt(pr)]=m;
      uh(T.hi[b.side][mf(m)][mt(m)],bon);uch(ply,mt(m),bon);uph(b,a,mt(m),bon);
      F(k,qc){u16 qm=qt[k].first;uh(T.hi[b.side][mf(qm)][mt(qm)],-bon);uch(ply,mt(qm),-bon);uph(b,qt[k].second,mt(qm),-bon);}
     }EI(mcap(m)&&a<6&&v<6){
      uh(T.chi[a][mt(m)][v],bon);F(k,cc)uh(T.chi[ct[k].a][ct[k].t][ct[k].v],-bon);
     }
     break;
    }
   }
  }
  if(iq&&qc<64)qt[qc++]={m,a};EI(mcap(m)&&a<6&&v<6&&cc<32)ct[cc++]={a,mt(m),v};
 }
 if(!leg)RT ex?al:(chk?-MATE+ply:0);
 if(!rt&&b.hm>=100)RT draw_sc(b,ply);
 if(!ex){
  u8 bd=best>=bt?2:(best>oa?1:3);
  store(b.h,bm,best,chk?NOEV:raw,d,bd,ply);
  if(!chk&&!(bm&&mtact(bm))&&abs(best)<MTH&&(bd==1||(bd==2&&best>sev)||(bd==3&&best<sev)))upd_c(b,ply,d,best-sev);
 }
 RT best;
}

TC u16 go(const Board&b,const vector<u64>&gh){
 nodes=sel=0;t0=Clk::now();stop=0;
 hv3(T.hi);hv3(T.chi);hv3(T.ch1);hv3(T.phi);
 Z(T.kil);Z(excl);for(int&p:mp)p=NO;Z(dext);nmp_p=0;Z(rn);
 hlen=0;for(u64 x:gh)if(hlen<900)hst[hlen++]=x;
 refresh(b);ttag=(ttag+1)&63;
 ML raw,leg;gen(b,raw,0);
 F(i,raw.n){
  u16 m=raw.m[i];
  if(!alw.empty()&&find(alw.begin(),alw.end(),m)==alw.end())continue;
  Board nb=b;if(nb.make(m))leg.push(m);
 }
 if(!leg.n)RT 0;
 u16 best=leg.m[0],pbm=0;int bsc=0,psc=0,stab=0,md=(leg.n==1&&!ft&&soft<(1ll<<59))?1:((leg.n==1&&maxd>4)?4:min(maxd,MP-2));
 for(int d=1;d<=md;++d){
  sel=0;ibm=0;isc=-INF;int sc;
  if(d>=5&&abs(psc)<MTH-100){
   int dl=14,a=max(-INF,psc-dl),bt=min(INF,psc+dl),dd=d;
   for(;;){
    sc=ab(b,dd,0,a,bt,1,0,0);if(stop)break;
    if(sc<=a){bt=(a+bt)/2;a=max(-INF,sc-dl);dd=d;}
    EI(sc>=bt){bt=min(INF,sc+dl);if(dd>1)--dd;}else break;
    dl+=dl/2+12;if(dl>1200){a=-INF;bt=INF;}
   }
  }else sc=ab(b,d,0,-INF,INF,1,0,0);
  if(stop&&d>1){if(ibm&&isc>bsc){best=ibm;bsc=isc;}break;}
  if(pvl[0]>0&&pv[0][0])best=pv[0][0];
  if(best==pbm)++stab;else{stab=0;pbm=best;}
  int dr=psc-sc;bsc=psc=sc;i64 el=elms();
  cout<<"info depth "<<d<<" seldepth "<<sel<<" score ";
  if(abs(sc)>=MTH){int mv=(MATE-abs(sc)+1)/2;cout<<"mate "<<(sc>0?mv:-mv);}else cout<<"cp "<<sc;
  cout<<" nodes "<<nodes<<" nps "<<nodes*1000/max(1ll,el)<<" time "<<el<<" pv";
  F(i,min(pvl[0],16))cout<<' '<<muci(pv[0][i]);
  cout<<endl;
  if(!ft&&soft<(1ll<<59)){
   double fr=nodes?double(rn[(mf(best)<<6)|mt(best)])/nodes:0.5;
   double scl=d>=7?CL(1.5-fr,0.55,1.35):1.0;
   if(stab>=5&&dr<=10)scl*=0.85;
   if(dr>=35)scl*=1.45;
   if(dr>=80)scl*=1.45;
   if(el>=min(hard,i64(soft*scl)))break;
  }
  if(sc>=MTH&&d>=6)break;
 }
 RT best;
}

int main(){
 ios::sync_with_stdio(0);cin.tie(0);
 init();nload();tt_rs(512);
 Board b,lb;b.fen(SP);vector<u64>gh{b.h},lgh;bool bok=1,hl=0,pond=0;
 string ln,pd;
 while(getline(cin,ln)){
  istringstream ss(ln);vector<string>tk;for(string w;ss>>w;)tk.push_back(move(w));
  if(tk.empty())continue;
  int n=tk.size();const string&c=tk[0];
  if(c=="uci")cout<<"id name Spike-64K\nid author Spike Team\noption name Hash type spin default 512 min 1 max 768\noption name Contempt type spin default 15 min -100 max 100\nuciok"<<endl;
  EI(c=="isready")cout<<"readyok"<<endl;
  EI(c=="ucinewgame"){reset();b.fen(SP);gh={b.h};bok=1;hl=0;pd.clear();pond=0;}
  EI(c=="setoption"&&n>=5&&tk[1]=="name"&&tk[3]=="value"){
   string nm=tk[2];for(char&ch:nm)ch=tolower(u8(ch));
   i64 v=strtoll(tk[4].c_str(),0,10);
   if(nm=="hash"&&v>0)tt_rs(CL(v,1ll,768ll));EI(nm=="contempt")cont=CL(v,-100ll,100ll);
  }EI(c=="position"){
   pd.clear();pond=0;int i=1;bool ok=0,br=0;Board pb;vector<u64>pgh;
   if(i<n&&tk[i]=="startpos"){ok=pb.fen(SP);++i;}
   EI(i<n&&tk[i]=="fen"){
    ++i;string fn;while(i<n&&tk[i]!="moves"){if(!fn.empty())fn+=' ';fn+=tk[i++];}
    ok=pb.fen(fn);br=ok&&(i>=n||tk[i]!="moves");
   }
   if(ok){
    pgh={pb.h};
    if(br&&hl){
     ML l;gen(lb,l,0);
     F(k,l.n){Board nb=lb;if(nb.make(l.m[k])&&nb.eq(pb)){nb.hm=pb.hm;nb.fm=pb.fm;pb=nb;pgh=lgh;pgh.push_back(pb.h);break;}}
    }
    if(i<n&&tk[i]=="moves"){++i;while(i<n){u16 mv=parse_mv(pb,tk[i++]);if(!mv||!pb.make(mv)){ok=0;break;}pgh.push_back(pb.h);}}
   }
   bok=ok;if(ok){b=pb;gh=move(pgh);}
  }EI(c=="go"){
   if(!bok){cout<<"bestmove 0000"<<endl;continue;}
   maxd=64;maxn=~0ull;soft=hard=1ll<<60;ft=0;
   i64 wt=-1,bt=-1,wi=0,bi=0,mt=-1,mtg=-1;bool inf=0,ip=0,col=0;alw.clear();
   auto pi=[](const string&s)->i64{RT max(0ll,strtoll(s.c_str(),0,10));};
   for(int i=1;i<n;++i){
    const string&t=tk[i];
    if(t=="searchmoves"){col=1;continue;}
    if(col){if(u16 m=parse_mv(b,t)){alw.push_back(m);continue;}col=0;}
    auto nx=[&]{RT i+1<n?pi(tk[++i]):0;};
    if(t=="depth")maxd=nx();EI(t=="nodes")maxn=nx();EI(t=="movetime")mt=nx();
    EI(t=="wtime")wt=nx();EI(t=="btime")bt=nx();EI(t=="winc")wi=nx();
    EI(t=="binc")bi=nx();EI(t=="movestogo")mtg=nx();
    EI(t=="infinite")inf=1;EI(t=="ponder")ip=1;
   }
   constexpr i64 OVH=40;
   if(inf||ip){soft=hard=150;ft=1;}
   EI(mt>=0){soft=hard=max(5ll,mt-OVH);ft=1;}
   EI(wt>=0||bt>=0){
    i64 mt_=b.side?(bt>=0?bt:5000):(wt>=0?wt:5000),mi=b.side?bi:wi;
    i64 us=max(5ll,mt_-OVH),dv=CL(mtg>0?mtg:28ll,2ll,40ll),bs=us/dv+mi*3/4;
    i64 hc=mt_<600?max(5ll,us/6):us*72/100;
    soft=max(4ll,min(bs,us*50/100));
    hard=max(soft,min(bs*3,hc));
   }
   u16 bm=go(b,gh);
   if(bm){Board af=b;if(af.make(bm)){lb=af;lgh=gh;lgh.push_back(af.h);hl=1;}}
   string ms=muci(bm);
   if(inf||ip){pd=ms;pond=ip;}else cout<<"bestmove "<<ms<<endl;
  }EI(!pd.empty()&&(c=="stop"||(c=="ponderhit"&&pond))){cout<<"bestmove "<<pd<<endl;pd.clear();pond=0;}
  EI(c=="eval"){refresh(b);cout<<"static eval: "<<neval(b)<<" cp"<<endl;}
  EI(c=="quit")break;
 }
}
