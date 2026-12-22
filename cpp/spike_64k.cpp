// Spike-64K: 100% From-Scratch Single-File C++20 Chess Engine + Self-Play Micro-NNUE
#pragma GCC optimize("O3")
#include<algorithm>
#include<chrono>
#include<cmath>
#include<cstdint>
#include<cstring>
#include<iostream>
#include<sstream>
#include<vector>
#if __x86_64__&&__GLIBC__&&__GNUC__>10
#define TC __attribute__((target_clones("default","arch=x86-64-v3")))
#else
#define TC
#endif
#define AI __attribute__((always_inline)) inline
#define RS __restrict__
using namespace std;
using u8=uint8_t;using u16=uint16_t;using u32=unsigned;using u64=uint64_t;
using i16=short;using i64=long long;
// <bit> algorithms are C++20; these fallbacks keep a plain g++ -O2 build (gnu++17 default) working, with identical semantics.
inline int zz0(u64 x){return x?__builtin_ctzll(x):64;}
inline int zzp(u64 x){return __builtin_popcountll(x);}
inline u32 zzrr(u32 x,unsigned s){return s?(x>>s)|(x<<(32-s)):x;}
inline u64 zzrr(u64 x,unsigned s){return s?(x>>s)|(x<<(64-s)):x;}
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
AI int plsb(u64&b){int s=zz0(b);b&=b-1;RT s;}
AI int pcnt(u64 b){RT zzp(b);}

string muci(u16 m){
 if(!m)RT"0000";
 int f=mf(m),t=mt(m);
 string s{char('a'+(f&7)),char('1'+(f>>3)),char('a'+(t&7)),char('1'+(t>>3))};
 if(mpr(m))s+="nbrq"[mfl(m)&3];
 RT s;
}

u64 KA[64],NA[64],PA[2][64],DM[64],AM[64],BM[64],RM[64],FA[8][64],ZP[2][6][64],ZC[16],ZE[8],ZS;
u8 FRA[8][64],CM[64];
int LG[256];

void init(){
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
  BM[sq]=DM[sq]|AM[sq];RM[sq]=(255ull<<(r*8))|(F1<<f);
 }
 for(int i=1;i<256;++i)LG[i]=lround(log(i)*1024);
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

// Compiles as it is, without a net. PLAIN selects the older net type (tools/pack_64k.py --spkm) instead of the one with a hidden layer.
// @NET_CONST_START
constexpr int NKB=1,NH=64,NQA=128,NQB=64,NSC=400,NSA=7,NSAB=13,NPW=0,NSFT=1,NSOUT=1;
int nob[8]{};
constexpr int NMH=16;
// @NET_CONST_END
constexpr int NOI=NPW?NH:2*NH;
bool non=0;
alignas(32)i16 nfw[NKB*768*NH],nfb[NH];
// @PLAIN_START
#ifdef PLAIN
alignas(32)i16 now_[8*NOI];
#endif
// @PLAIN_END
// @MLP_START
#ifndef PLAIN
// Hidden layer inputs: 2*NH activations, NDF counts. Output layer inputs: the same, then the NMH hidden units.
constexpr int NDF=96,NI=2*NH+NDF,NZ=NI+NMH;
typedef i16 VH __attribute__((vector_size(32)));
typedef char VB __attribute__((vector_size(32)));
alignas(32)i16 nw[8*NZ];int nlb[NMH];
alignas(32)signed char nm[NI*NMH];
AI int nmi(int i,int j){RT(i/2*NMH+(j&~15))*2+j%16*2+i%2;}
#endif
// @MLP_END
AI int kbuk(int k,int s){
// @KB_MULTI_START
 if(NKB>1){
  int rk=s?k^56:k,r=rk>>3,f=rk&7;
  if(NKB==2)RT r>=2;
  if(f>=4)f=7-f;
  RT r<2?(f>=2):(r<4?2:3);
 }
// @KB_MULTI_END
 (void)k;(void)s;RT 0;
}
AI int nfi(int s,int k,int c,int p,int sq){
 RT kbuk(k,s)*768+(c!=s)*384+p*64+((s?sq^56:sq)^((k&7)>=4?7:0));
}
// @MLP_START
#ifndef PLAIN
// The net is a sequence of adaptive binary decisions: six models mixed as logits drive one rANS state over Base125 digits.
// Integers only, so every compiler decodes the same bits. The encoder is net_walk() in tools/pack_64k.py.
int cP[6][1<<20],cN[6][1<<20],cW[1500][6],sg[4096],lo[4096],cE[1200*NH],cX[(NZ+1)*(8+NMH)];
bool nload(){
// @FB_CALL_START
 if(!*ND)RT 0;
// @FB_CALL_END
 int c[6]{},C[256];u64 x=0;i64 y=1<<29;const char*D=ND;
 auto nx=[&]{while(*D==13)++D;x=x*125+*D-1-(*D>13);++D;};
 F(i,6)nx();
 F(i,2048){sg[2048+i]=min<i64>(y>>14,65504);sg[2048-i]=65536-sg[2048+i];y+=y*((1<<30)-y)>>38;}
 for(int i=1,j=0;i<4096;++i)while(j<4096&&(j<=sg[i]>>4||i>4094))lo[j++]=i-2048;
 auto bit=[&](int n){
  int s[6],b,q,r=x&65535;i64 a=0;
  F(i,6)a+=i64(cW[n][i]+11000)*(s[i]=lo[(cP[i][n<<9|c[i]]>>10)+2048]);
  q=sg[CL(int(a>>16),-2047,2047)+2048];b=r<q;
  x=(x>>16)*(b?q:65536-q)+(b?r:r-q);
  while(!(x>>32))nx();
  F(i,6){int k=n<<9|c[i],&t=cP[i][k];cW[n][i]+=s[i]*((b<<16)-q)>>14;t+=((b<<22)-(1<<21)-t)*2/(2*cN[i][k]+++3);}
  RT b;
 };
 auto val=[&](int n){
  n*=300;if(!bit(n))RT 0;
  int s=bit(n+1),a=1,k=0;
  while(bit(n+2+k))++k;
  F(i,k)a+=a+bit(n+16+min(a,31)+32*min(k,7));
  RT s?a:-a;
 };
 auto cl=[](int v,int l){RT CL(v,-l,l)+l;};
 auto sq=[](int v){RT int(sqrt(v));};
 auto av=[](int&m,int v,int l){m+=(min(abs(v),l)*16-m)>>3;};
 for(auto&v:nfb)v=val(4);
 for(int&v:nob)v=val(4);
 for(int&v:C)v=60;
 F(i,768){
  int k=i/64,r=i/8%8,f=i%8,g=r==!(k%6),b=!f+2*g,ro=60;
  if(k%6?k==5&&f>3:r%7==0)continue;
  F(h,NH){
   i16*w=nfw+i*NH+h;int*e=cE+(i+400)*NH+h;
   auto E=[&](int o){RT e[-o*NH];};
   auto A=[&](int o){RT abs(E(o));};
   int l=f?w[-NH]:0,u=g?0:w[-8*NH],p=b?l+u:(l+u+1)>>1;
   c[0]=cl(E(1),2)*5+cl(E(8),2)+25*b;
   c[1]=b?0:cl(l+u-2*w[-9*NH],40);
   c[2]=sq(C[h]*2)*4+b;
   c[3]=cl(E(64),3)*7+cl(E(384),3);
   c[4]=sq(((A(1)+A(8))*3+(A(2)+A(7)+A(9)+A(16))*2+(A(64)+A(384))*4)*4+(C[h]+ro)*2);
   c[5]=cl(p,30)+64*cl(E(128),1);
   *w=p+(*e=val(0));av(C[h],*e,40);av(ro,*e,40);
  }
 }
 // One row per input: its weights to the 8 output buckets (as differences), then to the hidden units. Last row: hidden biases.
 for(int&v:C)v=60;
 F(i,NZ+1){
  int t=(i>=2*NH)+(i>=NI),o=i<2*NH?i/NH*NH:i<NI?(i-2*NH)/(NDF/2)*(NDF/2):0,ro=60;
  F(j,8+NMH)if(j<8?i<NZ:i<NI||i==NZ){
   int*X=cX+i*(8+NMH)+j,z=o?X[-o*(8+NMH)]:0,g=j>7;
   c[0]=sq(C[j]*2)*4+t;
   c[1]=sq(ro*2)*4+t;
   c[2]=cl(z,60)+128*!!o;
   c[3]=min(sq(C[j]*ro/160),127)*4+t;
   c[4]=sq(abs(z)*16+ro)*4+!!o;
   c[5]=g?j:cl(j?X[-1]:0,30)+(j?100:164);
   *X=val((i==NZ)*2+1+g);av(C[j],*X,100);av(ro,*X,100);
   if(!g)nw[j*NZ+i]=*X+(j?nw[(j-1)*NZ+i]:0);
   EI(i<NI)nm[nmi(i,j-8)]=*X;
   else nlb[j-8]=*X*8;
  }
 }
 RT non=1;
}
#endif
// @MLP_END
// @PLAIN_START
#ifdef PLAIN
bool nload(){
 vector<u8>D;for(const char*q=ND;*q;++q){u8 c=u8(*q);if(c&&c!=13)D.push_back(c<13?c-1:c-2);}
 u32 p=0,len=u32(D.size());if(len<20)RT 0;
 auto r1=[&]{RT p<len?int(D[p++]):0;};
 auto r2=[&]{int a=r1();RT a*125+r1();};
 auto rn=[&](int n){u32 v=0;F(i,n)v=v*125+r1();RT v;};
 // Codec 4f: 6 causal FT activity-context rANS streams + fb/ow_diff stream, Base125
 static int sb[6],fr[6][2048],cm[6][2048],zr[6],nx[6];static u16 lt[6][4096];static u32 x[6],dp[6],de[6];
 auto init_s=[&](int k){
  sb[k]=r2()-4096;int ns=r2(),c=0;zr[k]=0;nx[k]=-1;
  for(int s=0;s<ns;){
   int f=r1();
   if(f==124){s+=r1()+1;continue;}
   if(f>=64)f=(f-64)*125+r1()+64;
   fr[k][s]=f;cm[k][s]=c;
   while(f--)lt[k][c++]=s;
   ++s;
  }
  x[k]=rn(4);u32 nd=rn(3);dp[k]=p;de[k]=p=min(p+nd,len);
 };
 auto rs=[&](int k){
  u32 sl=x[k]&4095;int s=lt[k][sl];
  x[k]=fr[k][s]*(x[k]>>12)+(sl-cm[k][s]);
  while(x[k]<(1u<<19))x[k]=x[k]*125+(dp[k]<de[k]?D[dp[k]++]:0);
  RT s;
 };
 auto dec=[&](int k){
  if(zr[k]){--zr[k];RT 0;}
  int s=nx[k]>=0?nx[k]:rs(k);nx[k]=-1;
  if(s<2){int pw=1;while(s<2){zr[k]+=(s+1)*pw;pw<<=1;s=rs(k);}nx[k]=s;--zr[k];RT 0;}
  RT s-2+sb[k];
 };
 F(k,6)init_s(k);
 F(bk,NKB)F(h,NH)F(pc,12){
  int g[8][8],e[8][8],r0=pc%6?0:1,r1_=pc%6?8:7,f1=pc==5?4:8;
  for(int r=r0;r<r1_;++r)F(f,f1){
   int a=f?abs(e[r][f-1]):0,u=r>r0?abs(e[r-1][f]):0,v=a+u;
   int kc=(!f||r==r0)?0:(!v?1:v<2?2:v<4?3:v<8?4:5);
   int pr=(!f&&r==r0)?0:(r==r0?g[r][f-1]:(!f?g[r-1][f]:(g[r][f-1]+g[r-1][f]+1)>>1));
   e[r][f]=dec(kc);g[r][f]=pr+e[r][f];
   nfw[(size_t(bk)*768+pc*64+r*8+f)*NH+h]=g[r][f]*NSFT;
  }
 }
// @KB_MULTI_START
 for(int bk=1;bk<NKB;++bk)F(i,768*NH)nfw[size_t(bk)*768*NH+i]+=nfw[i];
// @KB_MULTI_END
 init_s(0);
 for(auto&v:nfb)v=dec(0)*NSFT;
 for(auto&v:now_)v=dec(0)*NSOUT;
 for(int i=NOI;i<8*NOI;++i)now_[i]+=now_[i-NOI];
 RT non=1;
}
#endif
// @PLAIN_END

struct Board{
 u64 bb[2][6]{},occ[2]{},all=0,h=0,ph=0,nph[2]{},mh=0,jh=0;
 u8 ml[64],side=0,cas=0,ep=64,hm=0;

 void clr(){Z(*this);memset(ml,NO,64);ep=64;}
 AI int ksq(int c)const{RT zz0(bb[c][K]);}
 AI bool has_np(int c)const{RT(bb[c][N]|bb[c][BI]|bb[c][R]|bb[c][Q])!=0;}
 AI bool att(int sq,int by)const{
  if((PA[by^1][sq]&bb[by][P])|(NA[sq]&bb[by][N])|(KA[sq]&bb[by][K]))RT 1;
  u64 rq=bb[by][R]|bb[by][Q],bq=bb[by][BI]|bb[by][Q];
  RT((rq&RM[sq])&&(ratt(sq,all)&rq))||((bq&BM[sq])&&(batt(sq,all)&bq));
 }
 AI bool chk(int c)const{RT att(ksq(c),c^1);}
 AI void xr(int c,int p,int sq){
  u64 m=B1(sq),z=ZP[c][p][sq];
  bb[c][p]^=m;occ[c]^=m;all^=m;h^=z;
  if(p==P)ph^=z;else{nph[c]^=z;mh^=z&-u64((0x26u>>p)&1);jh^=z&-u64((0x38u>>p)&1);}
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
  int a=0;if(ss>>a)hm=CL(a,0,255);
  h^=ZC[cas];if(ep<64)h^=ZE[ep&7];if(side)h^=ZS;
  RT 1;
 }
 AI bool make(u16 m){
  int us=side,th=us^1,f=mf(m),t=mt(m);u16 fl=mfl(m);
  int pc=ml[f],cp=fl==FE?P:ml[t];
  if(ep<64){h^=ZE[ep&7];ep=64;}
  if(fl==FE)rem(th,P,us?t+8:t-8);else if(cp!=NO)rem(th,cp,t);
  if(mpr(m)){rem(us,pc,f);put(us,mppc(m),t);}
  else{
   u64 ft=B1(f)|B1(t),z=ZP[us][pc][f]^ZP[us][pc][t];
   bb[us][pc]^=ft;occ[us]^=ft;all^=ft;h^=z;
   if(pc==P)ph^=z;else{nph[us]^=z;mh^=z&-u64((0x26u>>pc)&1);jh^=z&-u64((0x38u>>pc)&1);}
   ml[f]=NO;ml[t]=pc;
   if(fl==FD){ep=us?f-8:f+8;h^=ZE[ep&7];}
   else if(fl==FK||fl==FQC){int k=fl==FK;rem(us,R,(us?56:0)+(k?7:0));put(us,R,(us?56:0)+(k?5:3));}
  }
  u8 nc=cas&CM[f]&CM[t];if(nc!=cas){h^=ZC[cas]^ZC[nc];cas=nc;}
  hm=(pc==P||cp!=NO)?0:hm+1;
  side=th;h^=ZS;
  RT!chk(us);
 }
 void make_null(){if(ep<64){h^=ZE[ep&7];ep=64;}side^=1;h^=ZS;}
 AI bool insuff()const{
  if(bb[0][P]|bb[1][P]|bb[0][R]|bb[1][R]|bb[0][Q]|bb[1][Q])RT 0;
  u64 bn=bb[0][N]|bb[1][N],bs=bb[0][BI]|bb[1][BI];
  int m0=pcnt(bb[0][N]|bb[0][BI]),m1=pcnt(bb[1][N]|bb[1][BI]);
  if(m0+m1<=1)RT 1;
  constexpr u64 LS=0x55AA55AA55AA55AAull;
  RT!bn&&(!(bs&LS)||!(bs&~LS));
 }
 bool eq(const Board&o)const{RT side==o.side&&cas==o.cas&&!memcmp(bb,o.bb,sizeof(bb));}
};

struct ML{u16 m[256];int n=0;void push(u16 x){m[n++]=x;}};

AI bool can_cas(const Board&b,int us,bool k){
 int s=us?56:0,k0=s+4,d=k?1:-1;
 RT(b.cas&(us?(k?4:8):(k?1:2)))&&!(b.all&((k?0x60ull:0x0Eull)<<s))&&!b.att(k0,us^1)&&!b.att(k0+d,us^1)&&!b.att(k0+2*d,us^1);
}
template<int MD>inline void gen(const Board&b,ML&l){
 int us=b.side,th=us^1;u64 opp=b.occ[th],occ=b.all,emp=~occ,pw=b.bb[us][P];
 constexpr u64 NA_=~F1,NH_=~(F1<<7);
 auto A=[&](int f,int t,u16 fl){l.push(mk(f,t,fl));};
 auto ep=[&](u64 x,int d,bool c){
  while(x){int t=plsb(x),f=t-d,k=c?12:8;
   if(MD!=2)A(f,t,k+3);
   if(MD!=1){A(f,t,k);A(f,t,k+2);A(f,t,k+1);}}
 };
 auto sh=[&](u64 x,int d){RT d>0?(x<<d):(x>>-d);};
 u64 prm=us?255ull<<8:255ull<<48,pr=pw&prm,nm=pw&~prm;
 int up=us?-8:8,dl=us?-9:7,dr=us?-7:9;
 if(MD!=1){
  u64 s1=sh(nm,up)&emp,s2=sh(s1&(us?255ull<<40:255ull<<16),up)&emp;
  while(s1){int t=plsb(s1);A(t-up,t,FQ);}
  while(s2){int t=plsb(s2);A(t-2*up,t,FD);}
 }
 if(MD!=2){
  u64 cl=sh(nm&NA_,dl)&opp,cr=sh(nm&NH_,dr)&opp;
  while(cl){int t=plsb(cl);A(t-dl,t,FC);}
  while(cr){int t=plsb(cr);A(t-dr,t,FC);}
  if(b.ep<64){u64 ea=PA[th][b.ep]&pw;while(ea)A(plsb(ea),b.ep,FE);}
 }
 if(pr){ep(sh(pr,up)&emp,up,0);ep(sh(pr&NA_,dl)&opp,dl,1);ep(sh(pr&NH_,dr)&opp,dr,1);}
 auto em=[&](int f,u64 a){
  if(MD!=2){u64 c=a&opp;while(c)A(f,plsb(c),FC);}
  if(MD!=1){u64 q=a&emp;while(q)A(f,plsb(q),FQ);}
 };
 for(u64 x=b.bb[us][N];x;){int f=plsb(x);em(f,NA[f]);}
 for(u64 x=b.bb[us][BI];x;){int f=plsb(x);if(MD!=1||(BM[f]&opp))em(f,batt(f,occ));}
 for(u64 x=b.bb[us][R];x;){int f=plsb(x);if(MD!=1||(RM[f]&opp))em(f,ratt(f,occ));}
 for(u64 x=b.bb[us][Q];x;){int f=plsb(x);
  u64 a=(MD!=1||(RM[f]&opp)?ratt(f,occ):0)|(MD!=1||(BM[f]&opp)?batt(f,occ):0);
  if(a)em(f,a);
 }
 int ks=b.ksq(us);em(ks,KA[ks]);
 if(MD!=1){
  int k0=(us?56:0)+4;
  if(can_cas(b,us,1))A(k0,k0+2,FK);
  if(can_cas(b,us,0))A(k0,k0-2,FQC);
 }
}
AI bool pseudo_ok(const Board&b,u16 m){
 if(!m)RT 0;
 int us=b.side,th=us^1,f=mf(m),t=mt(m);u16 fl=mfl(m);
 if(!(b.occ[us]&B1(f)))RT 0;
 int pc=b.ml[f];u64 tb=B1(t),occ=b.all;
 if(fl==FK||fl==FQC){int k0=(us?56:0)+4;bool k=fl==FK;RT pc==K&&f==k0&&t==k0+(k?2:-2)&&can_cas(b,us,k);}
 if(fl==FE)RT pc==P&&t==b.ep&&b.ep<64&&(PA[th][t]&B1(f));
 if(fl==6||fl==7)RT 0;
 bool cap=mcap(m),pr=mpr(m);
 if(cap?(!(b.occ[th]&tb)||b.ml[t]==K):(occ&tb)!=0)RT 0;
 if(pc==P){
  int up=us?-8:8;if(pr!=((f>>3)==(us?1:6)))RT 0;
  if(fl==FD)RT!cap&&!pr&&(f>>3)==(us?6:1)&&t==f+2*up&&!(occ&B1(f+up));
  RT cap?(PA[us][f]&tb)!=0:(t==f+up);
 }
 if(pr||fl==FD)RT 0;
 u64 a=pc==N?NA[f]:(pc==K?KA[f]:(pc==BI?batt(f,occ):(pc==R?ratt(f,occ):(ratt(f,occ)|batt(f,occ)))));
 RT(a&tb)!=0;
}

u16 parse_mv(const Board&b,string s){
 for(char&c:s)c=tolower(u8(c));
 ML l;gen<0>(b,l);
 F(i,l.n)if(muci(l.m[i])==s){Board nb=b;if(nb.make(l.m[i]))RT l.m[i];}
 RT 0;
}

inline bool see_ge(const Board&b,u16 m,int thr){
 int f=mf(m),t=mt(m);u16 fl=mfl(m);
 int nv=mpr(m)?SV[mppc(m)]:SV[b.ml[f]];
 int v=(fl==FE?SV[P]:SV[b.ml[t]])-thr+(mpr(m)?SV[mppc(m)]-SV[P]:0);
 if(v<0)RT 0;
 if((v-=nv)>=0)RT 1;
 u64 occ=(b.all^B1(f))|B1(t);
 if(fl==FE)occ^=B1(b.side?t+8:t-8);
 u64 bq=b.bb[0][BI]|b.bb[1][BI]|b.bb[0][Q]|b.bb[1][Q],rq=b.bb[0][R]|b.bb[1][R]|b.bb[0][Q]|b.bb[1][Q];
 u64 at=((PA[1][t]&b.bb[0][P])|(PA[0][t]&b.bb[1][P])|(NA[t]&(b.bb[0][N]|b.bb[1][N]))|(KA[t]&(b.bb[0][K]|b.bb[1][K]))|((bq&BM[t])?(batt(t,occ)&bq):0)|((rq&RM[t])?(ratt(t,occ)&rq):0))&occ;
 int stm=b.side^1;
 for(;;){
  u64 mn=at&b.occ[stm];if(!mn)break;
  int p=0;u64 bp=0;for(;p<=K;++p)if((bp=mn&b.bb[stm][p]))break;
  occ^=B1(zz0(bp));
  if((p==P||p==BI||p==Q)&&(bq&BM[t]))at|=batt(t,occ)&bq;
  if((p==R||p==Q)&&(rq&RM[t]))at|=ratt(t,occ)&rq;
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

// @MLP_START
#ifndef PLAIN
// Counts a tiny net cannot see for itself: mobility, who attacks whom, king pressure, pawn structure.
// 48 per side, side to move first, in the order of FINAL in train/fast_train.py.
typedef u64 V4 __attribute__((vector_size(32)));
AI void dfeat(const Board&b,u8*d){
 constexpr u64 FH=F1<<7,A1=~0ull,LS=0x55AA55AA55AA55AAull;
 u64 a[2][7]{},w2[2]{},kb[2],kr[2],oc=b.all;
 auto pa=[](u64 x){RT((x&~F1)<<7)|((x&~FH)<<9);};
 // Slider rays of a whole piece set at once. Lanes are the shifts 8,1,9,7: one vector goes up, the other down.
 constexpr V4 sh={8,1,9,7},ml={A1,~F1,~F1,~FH},mr={A1,~FH,~FH,~F1};
 V4 em=V4{~oc,~oc,~oc,~oc},p=em&ml,q=em&mr,p2=p&(p<<sh),q2=q&(q>>sh),p4=p2&(p2<<2*sh),q4=q2&(q2>>2*sh);
 auto sl=[&](u64 x,u64 y,u64&o,u64&z){
  V4 g={x,x,y,y},h=g;
  g|=p&(g<<sh);g|=p2&(g<<2*sh);g|=p4&(g<<4*sh);
  h|=q&(h>>sh);h|=q2&(h>>2*sh);h|=q4&(h>>4*sh);
  g=((g<<sh)&ml)|((h>>sh)&mr);
  o=g[0]|g[1];z=g[2]|g[3];
 };
 F(c,2){
  u64*A=a[c],y,z;const u64*w=b.bb[c];
  A[P]=c?((w[P]&~F1)>>9)|((w[P]&~FH)>>7):pa(w[P]);
  for(u64 x=w[N];x;)A[N]|=NA[plsb(x)];
  sl(w[R],w[BI],A[R],A[BI]);
  sl(w[Q],w[Q],y,z);A[Q]=y|z;
  sl(w[K],w[K],kr[c],kb[c]);
  A[K]=KA[b.ksq(c)];
  F(t,6){w2[c]|=A[6]&A[t];A[6]|=A[t];}
 }
 auto f=[&](u64 x){*d++=pcnt(x);};
 F(i,2){
  int c=b.side^i,e=!c,k=b.ksq(e),xr=c*56,s=0,t=0;
  const u64*A=a[c],*X=a[e],*o=b.bb[c],*v=b.bb[e];
  u64 nk=~X[6],rg=KA[k],m=~(b.occ[c]|X[P]);
  F(t,4)f(A[t+1]&m);
  m&=~(X[N]|X[BI]);f(A[R]&m);f(A[Q]&m&~X[R]);
  F(t,4)F(u,4)if(t!=u+1)f(A[t]&v[u+1]);
  F(u,3)f(A[6]&nk&v[u]);
  f(A[Q]&rg);f(w2[c]&~X[P]&rg);
  f(A[N]&NA[k]&nk);f(A[R]&kr[e]&nk);f(A[Q]&(kb[e]|kr[e])&nk);
  // Pawn terms: flip the board so that our pawns always move up.
  auto g=[&](u64 x){RT c?__builtin_bswap64(x):x;};
  auto dn=[](u64 x){x|=x>>8;x|=x>>16;RT x|x>>32;};
  auto sd=[](u64 x){RT((x&~F1)>>1)|((x&~FH)<<1);};
  auto ds=[](int x,int y){RT min(5,max(abs(x/8-y/8),abs(x%8-y%8)));};
  u64 p=g(o[P]),ep=g(v[P]),oo=g(oc),y=p<<8,q=p&~dn((ep|sd(ep))>>8),fl=(dn(p)&255)*F1,ef=(dn(ep)&255)*F1,r=g(o[R])&~fl,u=y&~oo&~g(X[P]);
  F(t,3)f(q&(255ull<<(24+t*8)));
  y|=y<<8;y|=y<<16;y|=y<<32;
  f((q<<8)&oo);f(p&~sd(fl));f(p&y);f(p&pa(p));f(p&((p&~FH)<<1));
  f(r&~ef);f(r&ef);*d++=pcnt(o[BI])>1;
  f(pa(u)&g(v[N]|v[BI]|v[R]|v[Q]));
  f((p<<8)&oo);
  for(q<<=8;q;){int j=plsb(q)^xr;s+=ds(j,b.ksq(c));t+=ds(j,k);}
  *d++=s;*d++=t;
  f(o[P]&((o[BI]&LS?LS:0)|(o[BI]&~LS?~LS:0)));
  F(t,5)f(o[t]);
 }
}
#endif
// @MLP_END
struct Acc{alignas(32)i16 v[2][(NH+15)&~15];int ks[2];}nst[MP+4];
int nsp=0;
AI const i16*wp(int s,int k,int c,int p,int sq){RT&nfw[size_t(nfi(s,k,c,p,sq))*NH];}
TC void ref_s(const Board&b,int s){
 int k=b.ksq(s);nst[nsp].ks[s]=k;i16*RS a=nst[nsp].v[s];
 memcpy(a,nfb,NH*2);
 F(c,2)F(p,6)for(u64 x=b.bb[c][p];x;){
  const i16*RS w=wp(s,k,c,p,plsb(x));
  F(i,NH)a[i]+=w[i];
 }
}
void refresh(const Board&b){nsp=0;if(non){ref_s(b,0);ref_s(b,1);}}
inline void npush(const Board&b,u16 m,int mv,int cp){
 if(!non)RT;
 int pr=nsp++,us=b.side^1,op=b.side,f=mf(m),t=mt(m);u16 fl=mfl(m);
 int pl=mpr(m)?mppc(m):mv;
 F(s,2){
  int nk=b.ksq(s),ok=nst[pr].ks[s];
  if(s==us&&mv==K&&(kbuk(nk,s)!=kbuk(ok,s)||((nk&7)>=4)!=((ok&7)>=4))){ref_s(b,s);continue;}
  nst[nsp].ks[s]=nk;
  i16*RS dv=nst[nsp].v[s];const i16*RS sv=nst[pr].v[s];
  const i16*RS wa=wp(s,nk,us,pl,t),*RS ws=wp(s,nk,us,mv,f);
  if(fl==FK||fl==FQC){
   int k=fl==FK,rf=(us?56:0)+(k?7:0),rt=(us?56:0)+(k?5:3);
   const i16*RS w1=wp(s,nk,us,R,rt),*RS w2=wp(s,nk,us,R,rf);
   F(i,NH)dv[i]=sv[i]+wa[i]-ws[i]+w1[i]-w2[i];
  }EI(cp!=NO){
   const i16*RS wc=wp(s,nk,op,cp,fl==FE?(us?t+8:t-8):t);
   F(i,NH)dv[i]=sv[i]+wa[i]-ws[i]-wc[i];
  }else F(i,NH)dv[i]=sv[i]+wa[i]-ws[i];
 }
}
AI void npop(){if(non&&nsp>0)--nsp;}
// @MLP_START
#ifndef PLAIN
// Hidden layer: 16-bit sums over 16 inputs at a time, which tools/pack_64k.py checks can never overflow.
#if __x86_64__&&__GLIBC__&&__GNUC__>10
__attribute__((target("avx2")))void hid(const u8*q,int*h){
 F(j,NMH)h[j]=nlb[j];
 for(int i=0;i<NI;i+=16){
  VH s[NMH/16]{};
  F(k,8){i16 v;memcpy(&v,q+i+2*k,2);F(g,NMH/16)s[g]+=(VH)__builtin_ia32_pmaddubsw256((VB)(v-VH{}),((VB*)nm)[(i/2+k)*(NMH/16)+g]);}
  F(g,NMH/16)F(j,16)h[g*16+j]+=s[g][j]*(i<2*NH?1:16);  // one flat loop over j would not vectorize
 }
}
__attribute__((target("default")))
#endif
void hid(const u8*q,int*h){F(j,NMH){h[j]=nlb[j];F(i,NI)h[j]+=q[i]*nm[nmi(i,j)]*(i<2*NH?1:16);}}
TC int neval(const Board&b){
// @FB_CALL_START
 if(!non)RT eval_fb(b);
// @FB_CALL_END
 int ob=CL((pcnt(b.all)-2)/4,0,7),y=0,h[NMH];
 const i16*RS w=nw+ob*NZ;
 alignas(32)i16 x[NZ];alignas(32)u8 q[NI];
 F(k,2){
  const i16*RS u=nst[nsp].v[b.side^k];
  F(i,NH){i16 v=u[i]<0?0:u[i]>32?32:u[i];x[k*NH+i]=v*=v;q[k*NH+i]=(v+4)>>3;}
 }
 dfeat(b,q+2*NH);
 F(i,NDF)x[2*NH+i]=q[2*NH+i]*128;
 hid(q,h);
 F(j,NMH)x[NI+j]=CL(h[j]>>2,0,1024);
 F(i,NZ)y+=x[i]*w[i];
 RT(y/8+nob[ob])*NSC/8192;
}
#endif
// @MLP_END
// @PLAIN_START
#ifdef PLAIN
TC int neval(const Board&b){
// @FB_CALL_START
 if(!non)RT eval_fb(b);
// @FB_CALL_END
 int ob=CL((pcnt(b.all)-2)/4,0,7);
 const i16*RS u=nst[nsp].v[b.side],*RS t=nst[nsp].v[b.side^1];
 int su=0,st=0;
// @PW_CALL_START
 if(NPW){
  constexpr int HF=NH/2;const i16*RS wu=&now_[size_t(ob)*NH],*RS wt=wu+HF;
  F(i,HF){
   i16 u0=u[i]<0?0:(u[i]>NQA?NQA:u[i]),u1=u[HF+i]<0?0:(u[HF+i]>NQA?NQA:u[HF+i]);
   i16 t0=t[i]<0?0:(t[i]>NQA?NQA:t[i]),t1=t[HF+i]<0?0:(t[HF+i]>NQA?NQA:t[HF+i]);
   su+=int(i16(u0*wu[i]))*int(u1);st+=int(i16(t0*wt[i]))*int(t1);
  }
 }else
// @PW_CALL_END
 {
// @SCRELU_CALL_START
  const i16*RS wu=&now_[size_t(ob)*(2*NH)],*RS wt=wu+NH;
  F(i,NH){
   i16 vu=u[i]<0?0:(u[i]>NQA?NQA:u[i]),vt=t[i]<0?0:(t[i]>NQA?NQA:t[i]);
   su+=int(i16(vu*wu[i]))*int(vu);st+=int(i16(vt*wt[i]))*int(vt);
  }
// @SCRELU_CALL_END
 }
 i64 sum=i64(su)+st;
// @NSA_SHIFT_START
 if(NSA){
  i64 q=(sum+(sum<0?NQA-1:0))>>NSA,r=(q+nob[ob])*NSC;
  RT(r+(r<0?NQA*NQB-1:0))>>NSAB;
 }
// @NSA_SHIFT_END
// @NSA_DIV_START
 RT((sum/NQA+nob[ob])*NSC)/(NQA*NQB);
// @NSA_DIV_END
}
#endif
// @PLAIN_END

struct TTE{u64 key;u16 bm;i16 sc,ev;u8 d,ba;};
int s2tt(int s,int p){RT s>=MTH?s+p:(s<=-MTH?s-p:s);}
int sftt(int s,int p){RT s>=MTH?s-p:(s<=-MTH?s+p:s);}

vector<TTE>tte;size_t ttmb=0,ttmk=0,tt_req=256;u8 ttag=0,ggen=1;bool tt_ok=0;
void tt_rs(size_t mb){
 vector<TTE>().swap(tte);ttmb=0;ttmk=0;
 auto set_sz=[&](size_t sz,size_t m){tte.assign(sz,{});ttmb=m;ttmk=(sz&(sz-1))?0:sz-1;ttag=0;ggen=1;};
 for(;;){
  try{set_sz(mb*1048576/sizeof(TTE),mb);RT;}
  catch(const bad_alloc&){vector<TTE>().swap(tte);if(mb<=16)break;mb=max<size_t>(16,mb/2);}
 }
 try{set_sz(65536,1);}catch(const bad_alloc&){set_sz(1,0);}
}
void tt_en(){if(!tt_ok){tt_rs(tt_req);tt_ok=1;}}
static_assert(sizeof(TTE)==16);
AI size_t tti(u64 h){RT ttmk?(h&ttmk):(u64(zzrr(u32(h),8))*ttmb)>>16;}
void tt_cl(){if(!tte.empty())memset(&tte[0],0,tte.size()*sizeof(TTE));ttag=0;ggen=1;}
#if defined(__GNUC__)||defined(__clang__)
AI void pref(u64 h){__builtin_prefetch(&tte[tti(h)],0,3);}
#else
AI void pref(u64){}
#endif
AI bool probe(u64 h,TTE&o){const TTE&s=tte[tti(h)];if(s.key==((h&~255ull)|ggen)){o=s;RT 1;}RT 0;}
// Remember a fresh static eval unless the slot holds something worth more.
AI void stev(u64 h,int ev){TTE&s=tte[tti(h)];if(!(s.ba&3)||s.d<2||s.ba>>3!=ttag||(s.key&255)!=ggen)s={(h&~255ull)|ggen,0,0,i16(ev),0,u8(ttag<<3)};}
AI void store(u64 h,u16 bm,int sc,int ev,int d,u8 bd,int p,bool pvn){
 TTE&s=tte[tti(h)];u64 k=(h&~255ull)|ggen;u8 dd=CL(d,0,255),ob=s.ba&3,oa=s.ba>>3;bool st=(s.key&255)!=ggen,sm=s.key==k&&ob;
 if(sm&&bd!=1&&dd+4<s.d){if(bm)s.bm=bm;s.ba=(s.ba&7)|(ttag<<3);RT;}
 if(!ob||st||oa!=ttag||sm||bd==1||dd+2>=s.d){
  if(bm||!sm)s.bm=bm;
  s.key=k;s.sc=s2tt(sc,p);s.ev=ev==NOEV?NOEV:CL(ev,-30000,30000);
  s.d=dd;s.ba=bd|(pvn<<2)|(ttag<<3);
 }
}

using Clk=chrono::steady_clock;
template<class A_>void hv3(A_&a,int k){for(auto&x:a)for(auto&y:x)for(auto&v:y)v=v*k/64;}
int cap_p(const Board&b,u16 m){RT mfl(m)==FE?P:b.ml[mt(m)];}

constexpr int HM9=16384,CS9=16384,CM9=CS9-1,CSC9=256,CMX9=CSC9*96,PS9=256,PM9=PS9-1;
u64 nodes=0,maxn=~0ull,hst[1024]{},rn[4096]{};
int sel=0,cont=15,maxd=64,hlen=0,pvl[MP]{},evs[MP]{},mp[MP]{},mto[MP]{},rdc[MP]{},cfc[MP+4]{},rdp=0,nmp_p=0,isc=-INF;
i64 soft=1ll<<60,hard=1ll<<60;bool ft=0,stop=0;
Clk::time_point t0;
u16 pv[MP][MP]{},excl[MP]{},ibm=0;bool tpv[MP]{};vector<u16>alw;
AI void ph_(u64 h){hst[hlen++]=h;pref(h);}
struct{
 u16 kil[MP][2],cmv[64][64];
 int hi[2][64][64],chi[2][6][64][6];
 i16 ch1[6][64][384],ch2[6][64][384],phi[PS9][6][64],pc[2][CS9],pkc[2][CS9],npc[2][2][CS9],mc[2][CS9],jc[2][CS9],cc1[6][64],cc2[6][64],ccp[6][64][6][64];
}T{};

void reset(){if(tt_ok&&!++ggen)tt_cl();Z(T);}
i64 elms(){RT chrono::duration_cast<chrono::milliseconds>(Clk::now()-t0).count();}
AI bool chk_lim(){if(stop)RT 1;if(nodes>=maxn||(!(nodes&511)&&elms()>=hard)){stop=1;RT 1;}RT 0;}
AI bool is_rep(const Board&b,int ply){
 int lim=min<int>(b.hm,hlen-1),rp=0;
 for(int k=2;k<=lim;k+=2)if(hst[hlen-1-k]==b.h&&(++rp>=2||k<=ply))RT 1;
 RT 0;
}
// Drawish endgame scale (/64): pawnless side ahead by at most a minor, or pure opposite-coloured bishops.
inline int egs_scale(const Board&b,int v){
 int w=v>0?b.side:!b.side,l=!w;
 auto np=[&](int x){RT pcnt(b.bb[x][N]|b.bb[x][BI])*3+pcnt(b.bb[x][R])*5+pcnt(b.bb[x][Q])*9;};
 int sw=np(w),sl=np(l);
 if(!b.bb[w][P]&&sw-sl<=3-!!b.bb[w][Q])RT sw<=3?4:8;
 constexpr u64 LT=0x55AA55AA55AA55AAull;
 if(sw==3&&sl==3&&b.bb[w][BI]&&b.bb[l][BI]&&!(b.bb[w][BI]&LT)!=!(b.bb[l][BI]&LT))RT 24;
 RT 64;
}
AI int raw_ev(const Board&b){
 int s=neval(b),mat=pcnt(b.bb[0][N]|b.bb[1][N]|b.bb[0][BI]|b.bb[1][BI])*3+pcnt(b.bb[0][R]|b.bb[1][R])*5+pcnt(b.bb[0][Q]|b.bb[1][Q])*9;
 // Calibrate the raw network score before applying search corrections.
 s=s*(/*@EVB 300 900*/591*16+mat*/*@EVM 0 120*/52)/16384;
 s=s*egs_scale(b,s)/64;
 RT b.hm>12?s*max(100,200-int(b.hm))/200:s;
}
AI u64 pkh(const Board&b){RT b.ph^ZP[0][K][b.ksq(0)]^ZP[1][K][b.ksq(1)];}
AI int cdel(const Board&b,int p){
 int s=b.side,o=s?56:0,d=T.pc[s][b.ph&CM9]*/*@CHA 0 128*/54+T.pkc[s][pkh(b)&CM9]*/*@CHB 0 128*/50+(T.npc[s][0][b.nph[0]&CM9]+T.npc[s][1][b.nph[1]&CM9])*/*@CHC 0 128*/59+T.mc[s][b.mh&CM9]*/*@CHD 0 128*/51+T.jc[s][b.jh&CM9]*/*@CHE 0 128*/44;
 if(p>=1&&mp[p-1]!=NO)d+=T.cc1[mp[p-1]][mto[p-1]^o]*/*@CHF 0 128*/59;
 if(p>=2&&mp[p-2]!=NO){
  d+=T.cc2[mp[p-2]][mto[p-2]^o]*/*@CHG 0 96*/11;
  if(mp[p-1]!=NO)d+=T.ccp[mp[p-2]][mto[p-2]^o][mp[p-1]][mto[p-1]^o]*/*@CHH 0 128*/35;
 }
 RT d/(CSC9*64);
}
AI int ce(const Board&b,int r,int p){RT CL(r+cdel(b,p),-MTH+100,MTH-100);}
void uc(i16&sl,int sd,int w){sl=CL((sl*(256-w)+sd*w)/256,-CMX9,CMX9);}
void upd_c(const Board&b,int p,int d,int df){
 int s=b.side,o=s?56:0,w=min(/*@CUX 8 80*/33,(d*d+2*d+1)/ /*@CUD 1 8*/1),sd=CL(df*CSC9,-CMX9,CMX9);
 uc(T.pc[s][b.ph&CM9],sd,w);uc(T.pkc[s][pkh(b)&CM9],sd,w);uc(T.npc[s][0][b.nph[0]&CM9],sd,w);uc(T.npc[s][1][b.nph[1]&CM9],sd,w);uc(T.mc[s][b.mh&CM9],sd,w);uc(T.jc[s][b.jh&CM9],sd,w);
 if(p>=1&&mp[p-1]!=NO)uc(T.cc1[mp[p-1]][mto[p-1]^o],sd,w);
 if(p>=2&&mp[p-2]!=NO){
  uc(T.cc2[mp[p-2]][mto[p-2]^o],sd,w);
  if(mp[p-1]!=NO)uc(T.ccp[mp[p-2]][mto[p-2]^o][mp[p-1]][mto[p-1]^o],sd,w);
 }
}
AI int draw_sc(const Board&b,int p){
 int n=pcnt(b.all),c=n<=10?0:(n>=22?cont:cont*(n-10)/12),j=(nodes&2)?1:-1;
 RT(p&1)?c+j:-c+j;
}
int fifty(const Board&b,int ply){
 if(b.chk(b.side)){
  ML l;gen<0>(b,l);
  F(i,l.n){Board nb=b;if(nb.make(l.m[i]))RT draw_sc(b,ply);}
  RT -MATE+ply;
 }
 RT draw_sc(b,ply);
}
void uh(int&e,int b){e+=b-e*abs(b)/HM9;}
void uh16(i16&e,int b){e=CL(e+b-e*abs(b)/HM9,-HM9,HM9);}
// Encode the moving piece and destination together. Mirror ranks for Black.
int gch(int p,int t,int s){
 int o=s?56:0,v=0;
 if(p>=1&&mp[p-1]!=NO)v=T.ch1[mp[p-1]][mto[p-1]^o][t^o]*/*@QH1 0 160*/70;
 if(p>=2&&mp[p-2]!=NO)v+=T.ch2[mp[p-2]][mto[p-2]^o][t^o]*/*@QH2 0 128*/50;
 if(p>=4&&mp[p-4]!=NO)v+=T.ch2[mp[p-4]][mto[p-4]^o][t^o]*/*@QH4 0 80*/14;
 RT v;
}
void uch(int p,int t,int bn,int s){
 int o=s?56:0;
 if(p>=1&&mp[p-1]!=NO)uh16(T.ch1[mp[p-1]][mto[p-1]^o][t^o],bn);
 if(p>=2&&mp[p-2]!=NO)uh16(T.ch2[mp[p-2]][mto[p-2]^o][t^o],bn);
 if(p>=4&&mp[p-4]!=NO)uh16(T.ch2[mp[p-4]][mto[p-4]^o][t^o],bn/2);
}
int gph(const Board&b,int p,int t){RT p<6?T.phi[b.ph&PM9][p][t]:0;}
void uph(const Board&b,int p,int t,int x){if(p<6)uh16(T.phi[b.ph&PM9][p][t],x);}
AI int qh(const Board&b,int p,u16 m){int a=b.ml[mf(m)],t=mt(m);RT(T.hi[b.side][mf(m)][t]*/*@QHM 0 160*/49+gch(p,a*64+t,b.side)+gph(b,a,t)*/*@QHP 0 160*/73)/64;}

AI u16 pick(ML&l,int*sc,int i,int&ms){
 int bi=i,bs=sc[i];for(int j=i+1;j<l.n;++j)if(sc[j]>bs){bs=sc[j];bi=j;}
 u16 m=l.m[bi];l.m[bi]=l.m[i];sc[bi]=sc[i];ms=bs;RT m;
}
struct MPick{
 const Board&b;u16 tm,km[3];int ply,st=0,i=0,ki=0,bn=0,bi=0;bool p7;
 ML l;int sc[256];u16 bm[128];int bs[128];
 AI MPick(const Board&b_,u16 tm_,int p_,u16 pr_):b(b_),tm(tm_),ply(p_){
  p7=(b_.bb[b_.side][P]&(b_.side?255ull<<8:255ull<<48))!=0;
  km[0]=p_<MP?T.kil[p_][0]:0;km[1]=p_<MP?T.kil[p_][1]:0;km[2]=pr_?T.cmv[mf(pr_)][mt(pr_)]:0;
  F(k,3)if(km[k]==tm||mtact(km[k])||(k>0&&km[k]==km[0])||(k>1&&km[k]==km[1]))km[k]=0;
 }
 AI u16 next(int&ms,bool sq){
  for(;;){
   if(st==0){st=1;if(tm&&pseudo_ok(b,tm)){ms=2000000;RT tm;}}
   EI(st==1){
    l.n=0;gen<1>(b,l);i=0;int w=0;
    F(j,l.n){
     u16 m=l.m[j];if(m==tm)continue;
     int s;
     if(mpr(m))s=1500000+(mcap(m)?50000:0);
     else{int a=b.ml[mf(m)],v=cap_p(b,m),ch=a<6&&v<6?T.chi[b.side][a][mt(m)][v]:0;s=1000000+SV[v]*16-SV[a]+ch/8;}
     l.m[w]=m;sc[w++]=s;
    }
    l.n=w;st=2;
   }EI(st==2){
    while(i<l.n){
     int s;u16 m=pick(l,sc,i++,s);
     if(s>=1500000||see_ge(b,m,0)){ms=s;RT m;}
     if(bn<128){bm[bn]=m;bs[bn++]=s-1100000;}
    }
    st=3;
   }EI(st==3){
    while(!sq&&ki<3){u16 m=km[ki++];if(m&&pseudo_ok(b,m)){ms=950000-ki*50000;RT m;}}
    st=4;
   }EI(st==4){
    if(sq&&!p7){st=6;continue;}
    l.n=0;gen<2>(b,l);i=0;int w=0;
    // Order escapes from cheaper attackers ahead of moves into their reach.
    int op=b.side^1;u64 pw=b.bb[op][P];
    u64 pa=op?((pw&~F1)>>9)|((pw&~(F1<<7))>>7):((pw&~F1)<<7)|((pw&~(F1<<7))<<9);
    u64 ma=pa;
    for(u64 x=b.bb[op][N];x;)ma|=NA[plsb(x)];
    for(u64 x=b.bb[op][BI];x;)ma|=batt(plsb(x),b.all);
    u64 ra=ma;
    for(u64 x=b.bb[op][R];x;)ra|=ratt(plsb(x),b.all);
    u64 danger[6]={0,pa,pa,ma,ra,0};
    F(j,l.n){
     u16 m=l.m[j];if(m==tm||m==km[0]||m==km[1]||m==km[2])continue;
     int s;
     if(mpr(m))s=mppc(m)==N?750000:-600000;
     else{
      int pc=b.ml[mf(m)];
      s=qh(b,ply,m);
      s+=(bool(danger[pc]&B1(mf(m)))-bool(danger[pc]&B1(mt(m))))*SV[pc]*/*@DGW 0 24*/7;
     }
     l.m[w]=m;sc[w++]=s;
    }
    l.n=w;st=5;
   }EI(st==5){
    while(i<l.n){
     int s;u16 m=pick(l,sc,i++,s);
     if(sq&&!mpr(m)){if(!p7){st=6;break;}continue;}
     ms=s;RT m;
    }
    st=6;
   }EI(st==6){
    if(bi<bn){ms=bs[bi];RT bm[bi++];}
    RT 0;
   }
  }
 }
};

TC int qs(const Board&b,int al,int bt,int ply,bool chk){
 if(chk_lim())RT 0;
 if(b.hm>=100)RT fifty(b,ply);
 if(b.insuff())RT 0;
 if(is_rep(b,ply))RT draw_sc(b,ply);
 if(ply>=MP-1)RT ce(b,raw_ev(b),ply);
 if(ply>sel)sel=ply;
 ++nodes;
 u16 tm=0;TTE te{};bool ht=probe(b.h,te);int bd=0,ts=0;
 if(ht){tm=te.bm;ts=sftt(te.sc,ply);bd=te.ba&3;if(bd==1||(bd==2&&ts>=bt)||(bd==3&&ts<=al))RT ts;}
 int oa=al,raw=NOEV,st=-INF;
 if(!chk){
  if(ht&&te.ev!=NOEV)raw=te.ev;else{raw=raw_ev(b);if(!ht)stev(b.h,raw);}
  st=ce(b,raw,ply);
  if(bd&&abs(ts)<MTH&&(bd==2?ts>st:ts<st))st=ts;
  if(st>=bt)RT abs(st)<MTH?(st+bt)/2:st;
  if(st>al)al=st;
 }
 ML l;if(chk)gen<0>(b,l);else gen<1>(b,l);int sc[256];
 F(i,l.n){
  u16 m=l.m[i];
  if(m==tm)sc[i]=2000000;
  EI(mpr(m))sc[i]=mppc(m)==Q?1500000:-500000;
  EI(mcap(m))sc[i]=1000000+SV[cap_p(b,m)]*16-SV[b.ml[mf(m)]];
  else sc[i]=qh(b,ply,m);
 }
 int best=chk?-INF:st,leg=0;u16 bm=0;
 F(i,l.n){
  int dm;u16 m=pick(l,sc,i,dm);
  if(best>-MTH){
   if(chk){if(!mtact(m))continue;}
   else{
    if(mpr(m)&&mppc(m)!=Q)continue;
    int fv=st+SV[cap_p(b,m)]+(mpr(m)?800:0)+/*@QSF 40 300*/163;
    if(fv<=al){best=max(best,fv);continue;}
   }
   if(!see_ge(b,m,/*@QSE -100 60*/-5))continue;
  }
  Board nb=b;int mv=b.ml[mf(m)],cp=cap_p(b,m);
  if(!nb.make(m))continue;
  ++leg;mp[ply]=mv;mto[ply]=mt(m);ph_(nb.h);npush(nb,m,mv,cp);
  int s=-qs(nb,-bt,-al,ply+1,nb.chk(nb.side));
  --hlen;npop();if(stop)RT 0;
  if(s>best){best=s;if(s>al){bm=m;al=s;if(s>=bt)break;}}
 }
 if(chk&&!leg)RT-MATE+ply;
 store(b.h,bm,best,raw,0,best>=bt?2:(best>oa?1:3),ply,te.ba&4);
 RT best;
}

// Alpha-beta. cn: null move allowed, cut: expected fail-high node, chk: side to move is in check, pr: previous move.
// Direct check by m? Discovered checks are ignored.
AI bool dck(const Board&b,u16 m){
 int t=mt(m),k=b.ksq(!b.side),p=mpr(m)?mppc(m):b.ml[mf(m)];u64 z=B1(k),o=b.all^B1(mf(m));
 if(p==P)RT PA[b.side][t]&z;
 if(p==N)RT NA[t]&z;
 RT(p!=R&&(BM[t]&z)&&p<K&&(batt(t,o)&z))||(p!=BI&&(RM[t]&z)&&p<K&&(ratt(t,o)&z));
}
TC int ab(const Board&b,int d,int ply,int al,int bt,bool cn,bool cut,bool chk,u16 pr){
 if(ply<MP)pvl[ply]=0;
 if(ply>sel)sel=ply;
 if(chk_lim())RT 0;
 bool rt=!ply,ipv=bt-al>1;u16 ex=excl[ply];
 if(!rt){
  if(b.hm>=100)RT fifty(b,ply);
  if(b.insuff())RT 0;
  if(is_rep(b,ply))RT draw_sc(b,ply);
  int ra=max(al,-MATE+ply),rb=min(bt,MATE-ply-1);if(ra>=rb)RT ra;
 }
 if(ply>=MP-1)RT ce(b,raw_ev(b),ply);
 if(d<=0)RT qs(b,al,bt,ply,chk);
 ++nodes;cfc[ply+2]=0;
 u16 tm=0;TTE te{};bool ht=!ex&&probe(b.h,te);int tb=0,tv=0;
 if(!ex)tpv[ply]=ipv||(ht&&te.ba&4);
 if(ht){
  tm=te.bm;tb=te.ba&3;tv=sftt(te.sc,ply);
  if(!ipv&&te.d>=d&&(tb==1||(tb==2&&tv>=bt)||(tb==3&&tv<=al))){
   if(tv>=bt&&tm&&!mtact(tm))uh(T.hi[b.side][mf(tm)][mt(tm)],min(1600,/*@TTB 0 300*/129*d));
   RT tv;
  }
 }
 // Static evaluation: raw net score, corrected score, then the TT score when its bound is tighter.
 int raw=NOEV,sev=ex?evs[ply]:-INF;
 if(!chk&&!ex){if(ht&&te.ev!=NOEV)raw=te.ev;else{raw=raw_ev(b);if(!ht)stev(b.h,raw);}sev=ce(b,raw,ply);}
 evs[ply]=sev;int ev=sev;
 if(!chk&&tb&&abs(tv)<MTH&&(tb==1||(tb==2?tv>ev:tv<ev)))ev=tv;
 bool wors=0,imp=!chk&&ply>1&&sev>(evs[ply-2]>-INF||ply<4?evs[ply-2]:evs[ply-4]);
 if(!rt){
  int pe=evs[ply-1],lr=rdc[ply-1];rdc[ply-1]=0;
  if(!chk&&!ex&&pe>-INF&&pr){
   // Reward the previous quiet move for lowering the opposing evaluation.
   if(!mtact(pr))uh(T.hi[b.side^1][mf(pr)][mt(pr)],CL(-/*@EGM 0 12*/4*(sev+pe),-/*@EGX 200 2000*/860,/*@EGY 200 2000*/731));
   // Revisit the reduction that led here now that both evaluations are known.
   wors=sev>-pe;
   if(lr>2&&!wors)++d;
   if(lr>0&&d>1&&sev+pe>/*@HSD 10 200*/37)--d;
  }
 }

 if(!ipv&&!chk&&!ex&&abs(bt)<MTH){
  if(ev+/*@RZB 50 500*/142+/*@RZM 10 200*/58*d*d<=al){int q=qs(b,al,bt,ply,0);if(q<=al)RT q;}
  int mg=/*@RFM 20 100*/55*d-(imp?/*@RFI 0 100*/41:0)-(wors?/*@RFW 0 50*/14:0);
  if(d<=/*@RFD 6 14*/9&&!tpv[ply]&&ev-mg>=bt)RT bt+(ev-bt)*/*@RFB 0 64*/37/64;
  if(cn&&d>=2&&ply>=nmp_p&&ev>=bt&&sev>=bt+/*@NMB -50 200*/37-/*@NMD 0 40*/1*d&&b.has_np(b.side)){
   int r=/*@NMR 2 6*/2+d/3+min(3,(ev-bt)/ /*@NME 60 400*/160),nd=max(0,d-1-r);
   mp[ply]=NO;Board nb=b;nb.make_null();ph_(nb.h);
   int s=-ab(nb,nd,ply+1,-bt,-bt+1,0,!cut,0,0);--hlen;
   if(stop)RT 0;
   if(s>=bt){
    int ret=s>=MTH?bt:s;if(d<14||nmp_p>0)RT ret;
    nmp_p=ply+3*nd/4;int v=ab(b,nd,ply,bt-1,bt,0,0,0,pr);nmp_p=0;
    if(stop)RT 0;
    if(v>=bt)RT ret;
   }
  }
  int pb=bt+/*@PCB 50 300*/159-(imp?/*@PCI 0 100*/38:0);
  if(d>=5&&!(tb&&te.d>=d-3&&tv<pb)){
   ML cs;gen<1>(b,cs);
   F(i,cs.n){
    u16 cm=cs.m[i];if(!see_ge(b,cm,pb-sev))continue;
    Board nb=b;int mv=b.ml[mf(cm)],cp=cap_p(b,cm);
    if(!nb.make(cm))continue;
    mp[ply]=mv;mto[ply]=mt(cm);ph_(nb.h);npush(nb,cm,mv,cp);
    bool gc=nb.chk(nb.side);
    int ps=-qs(nb,-pb,-pb+1,ply+1,gc);
    if(ps>=pb)ps=-ab(nb,d-4,ply+1,-pb,-pb+1,1,!cut,gc,cm);
    --hlen;npop();
    if(stop)RT 0;
    if(ps>=pb){store(b.h,cm,ps,raw,d-3,2,ply,tpv[ply]);RT ps;}
   }
  }
 }
 if(d>=/*@IIR 2 8*/8&&!tm&&!ex)--d;

 MPick mpk(b,tm,ply,pr);
 int oa=al,best=-INF,mc=0,leg=0,qc=0,cc=0,ms=0;u16 bm=0;bool ttc=tm&&mtact(tm),np=b.has_np(b.side),sq=0;
 pair<u16,int>qt[64];struct{int a,t,v;}ct[32];
 int bon=min(/*@HBX 800 4000*/1664,d*/*@HBM 60 400*/199),mal=min(/*@HMX 800 4000*/1860,d*/*@HMM 60 400*/285),cu=abs(raw-sev);

 while(u16 m=mpk.next(ms,sq)){
  if(m==ex||(rt&&!alw.empty()&&find(alw.begin(),alw.end(),m)==alw.end()))continue;
  ++mc;
  bool iq=!mtact(m);
  int a=b.ml[mf(m)],t=mt(m),v=cap_p(b,m),nd=d-1,ext=0;
  int hh=iq?qh(b,ply,m):(a<6&&v<6?T.chi[b.side][a][t][v]:0);
  // Reduction in 1/1024 plies.
  int r=/*@LMB 0 2048*/418+LG[min(d,255)]*LG[min(mc,255)]/ /*@LMD 1400 3600*/2708;
  r+=(cut?/*@LMC 0 4000*/1504+(tm?0:/*@LMN 0 2000*/383):0)+(imp?0:/*@LMI 0 2000*/676)+(ttc?/*@LMT 0 2000*/771:0)+(cfc[ply+1]>2?/*@LMF 0 2000*/1076:0)
   -(tpv[ply]?/*@LMP 0 3000*/633+(ipv?/*@LMV 0 2000*/178:0)+(tb&&tv>al?/*@LMX 0 2000*/279:0)+(ht&&te.d>=d?/*@LMY 0 2000*/343:0):0)-(chk?/*@LMK 0 2000*/924:0)-(iq&&ms>=800000?/*@LMQ 0 2000*/736:0)+(al>oa?/*@LMA 0 2000*/603:0)-(chk?0:min(cu,100)*/*@LMU 0 40*/14)-hh*128/(iq?/*@LMH 300 2000*/1032:/*@LMJ 300 2000*/959);
  if(!rt&&np&&best>-MTH){
   int ld=max(0,nd-r/1024);
   if(iq&&!dck(b,m)){
    if(mc>(/*@LPB 1 10*/5+d*d)/(2-imp)){sq=1;continue;}
    if(hh<-/*@HPM 1000 8000*/4186*d)continue;
    if(!chk&&ld<9&&sev+/*@FPB 0 250*/73+/*@FPM 20 150*/87*ld<=al){sq=1;continue;}
    if(!see_ge(b,m,-/*@SQM 5 60*/18*ld*ld))continue;
   }else{
    if(!chk&&ld<7&&sev+/*@FCB 0 400*/166+/*@FCM 20 200*/100*ld+SV[v]+hh/64<=al&&!mpr(m))continue;
    if(!see_ge(b,m,-/*@SCM 30 200*/106*d))continue;
   }
  }
  if(!rt&&m==tm&&!ex&&d>=/*@SED 4 9*/5&&te.d>=d-3&&tb&&tb<3&&abs(tv)<MTH-100&&ply<2*rdp){
   int sb=tv-d*/*@SEM 4 48*/19/16;excl[ply]=m;
   int ss=ab(b,(d-1)/2,ply,sb-1,sb,1,cut,chk,pr);excl[ply]=0;
   if(ply<MP)pvl[ply]=0;
   if(stop)RT 0;
   if(ss<sb)ext=1+(!ipv&&ss<sb-/*@SE2 2 60*/13)+(!ipv&&iq&&ss<sb-/*@SE3 20 200*/69);
   EI(ss>=bt&&abs(ss)<MTH)RT ss;
   EI(tv>=bt)ext=-2;
   EI(cut)ext=-1;
  }
  Board nb=b;if(!nb.make(m)){--mc;continue;}
  mp[ply]=a;mto[ply]=t;ph_(nb.h);npush(nb,m,a,v);++leg;
  u64 n0=nodes;bool gc=nb.chk(nb.side);int s=0;nd+=ext;
  if(d>1&&mc>1+rt){
   if(gc)r-=/*@LMG 0 2000*/989;
   int rd=CL(nd-r/1024,1,max(1,nd));
   rdc[ply]=nd-rd;
   s=-ab(nb,rd,ply+1,-al-1,-al,1,1,gc,m);rdc[ply]=0;
   if(s>al&&rd<nd){
    nd+=(s>best+/*@LDD 10 120*/46+2*nd)-(s<best+/*@LDS 0 40*/5);
    if(nd>rd)s=-ab(nb,nd,ply+1,-al-1,-al,1,!cut,gc,m);
    if(iq&&!stop&&(s<=al||s>=bt))uch(ply,a*64+t,s>al?bon:-mal,b.side);
   }
  }EI(!ipv||mc>1)s=-ab(nb,nd,ply+1,-al-1,-al,1,!cut,gc,m);
  if(ipv&&(mc<2||s>al))s=-ab(nb,nd,ply+1,-bt,-al,1,0,gc,m);
  --hlen;npop();
  if(rt)rn[(mf(m)<<6)|t]+=nodes-n0;
  if(stop)RT 0;
  if(s>best){
   best=s;
   if(s>al){
    bm=m;al=s;if(rt){ibm=m;isc=s;}
    if(ipv&&ply<MP){
     pv[ply][0]=m;int cl=ply+1<MP?min(pvl[ply+1],MP-ply-2):0;
     if(cl>0)memcpy(&pv[ply][1],&pv[ply+1][0],cl*2);
     pvl[ply]=1+cl;
    }
    if(s>=bt){
     cfc[ply]+=ext<2;
     if(iq){
      if(ply<MP&&T.kil[ply][0]!=m){T.kil[ply][1]=T.kil[ply][0];T.kil[ply][0]=m;}
      if(pr)T.cmv[mf(pr)][mt(pr)]=m;
      uh(T.hi[b.side][mf(m)][t],bon);uch(ply,a*64+t,bon,b.side);uph(b,a,t,bon);
      F(k,qc){u16 qm=qt[k].first;uh(T.hi[b.side][mf(qm)][mt(qm)],-mal);uch(ply,qt[k].second*64+mt(qm),-mal,b.side);uph(b,qt[k].second,mt(qm),-mal);}
     }EI(mcap(m)&&a<6&&v<6)uh(T.chi[b.side][a][t][v],bon);
     F(k,cc)uh(T.chi[b.side][ct[k].a][ct[k].t][ct[k].v],-mal);
     break;
    }
   }
  }
  if(iq&&qc<64)qt[qc++]={m,a};EI(mcap(m)&&a<6&&v<6&&cc<32)ct[cc++]={a,t,v};
 }
 if(!leg)RT ex?al:(chk?-MATE+ply:0);
 if(best>=bt&&abs(best)<MTH)best=(best*d+bt)/(d+1);
 // The previous quiet move held this node below alpha: credit it.
 if(best<=oa&&pr&&!mtact(pr)&&mp[ply-1]!=NO){int pb=bon*/*@PRB 0 128*/18/64;uh(T.hi[b.side^1][mf(pr)][mt(pr)],pb);uch(ply-1,mp[ply-1]*64+mto[ply-1],pb,b.side^1);}
 if(!ex){
  u8 bd=best>=bt?2:(best>oa?1:3);
  store(b.h,bm,best,raw,d,bd,ply,tpv[ply]);
  if(!chk&&!(bm&&mtact(bm))&&abs(best)<MTH&&(bd==1||(bd==2&&best>sev)||(bd==3&&best<sev)))upd_c(b,ply,d,best-sev);
 }
 RT best;
}

TC u16 go(const Board&b,const vector<u64>&gh){
 nodes=sel=0;stop=0;
 int hd=/*@HDC 0 64*/30,he=/*@HDD 0 64*/56;
 hv3(T.hi,hd);hv3(T.chi[0],hd);hv3(T.chi[1],hd);hv3(T.phi,hd);
 // Piece-specific continuation entries get fewer samples.
 hv3(T.ch1,he);hv3(T.ch2,he);
 Z(T.kil);Z(excl);for(int&p:mp)p=NO;Z(rdc);Z(cfc);nmp_p=0;Z(rn);
 hlen=0;size_t gs=gh.size()>880?gh.size()-880:0;for(size_t i=gs;i<gh.size();++i)hst[hlen++]=gh[i];
 refresh(b);ttag=(ttag+1)&31;
 ML raw,leg;gen<0>(b,raw);
 F(i,raw.n){
  u16 m=raw.m[i];
  if(!alw.empty()&&find(alw.begin(),alw.end(),m)==alw.end())continue;
  Board nb=b;if(nb.make(m))leg.push(m);
 }
 if(!leg.n)RT 0;
 u16 best=leg.m[0],pbm=0;int bsc=0,psc=0,stab=0,md=(leg.n==1&&!ft&&soft<(1ll<<59))?1:((leg.n==1&&maxd>4)?4:min(maxd,MP-2));
 bool ck=b.chk(b.side);
 for(int d=1;d<=md;++d){
  sel=0;ibm=0;isc=-INF;int sc;rdp=d;
  if(d>=5&&abs(psc)<MTH-100){
   int dl=/*@ASD 4 30*/11,a=max(-INF,psc-dl),bt=min(INF,psc+dl),dd=d;
   for(;;){
    sc=ab(b,dd,0,a,bt,0,0,ck,0);if(stop)break;
    if(sc<=a){bt=(a+bt)/2;a=max(-INF,sc-dl);dd=d;}
    EI(sc>=bt){bt=min(INF,sc+dl);if(dd>1)--dd;}else break;
    dl+=dl*/*@ASG 16 128*/27/64+12;if(dl>1200){a=-INF;bt=INF;}
   }
  }else sc=ab(b,d,0,-INF,INF,0,0,ck,0);
  if(stop){if(ibm&&(d==1||isc>bsc)){best=ibm;bsc=isc;}break;}
  if(pvl[0]>0&&pv[0][0])best=pv[0][0];
  if(best==pbm)++stab;else{stab=0;pbm=best;}
  int dr=psc-sc;bsc=psc=sc;i64 el=elms();
  cout<<"info depth "<<d<<" seldepth "<<sel<<" score ";
  if(abs(sc)>=MTH){int mv=(MATE-abs(sc)+1)/2;cout<<"mate "<<(sc>0?mv:-mv);}else cout<<"cp "<<sc;
  cout<<" nodes "<<nodes<<" nps "<<nodes*1000/max(1ll,el)<<" time "<<el;
  if(pvl[0]>0){cout<<" pv";F(i,min(pvl[0],16))cout<<' '<<muci(pv[0][i]);}
  cout<<endl;
  if(!ft&&soft<(1ll<<59)){
   int fr=rn[(mf(best)<<6)|mt(best)]*100/max<u64>(nodes,1);
   double scl=d>=7?CL(/*@TMA 100 220*/150-fr*/*@TMB 40 200*/100/100,/*@TMC 20 90*/55,/*@TMD 100 220*/135)*.01:1.0;
   if(stab>=5&&dr<=10)scl*=/*@TMS 50 100*/85*.01;
   scl*=1+CL(dr,0,/*@TMX 20 160*/80)*/*@TMF 0 160*/70*.0001;
   if(el>=min(hard,i64(soft*scl)))break;
  }
  if(sc>=MTH&&d>=6)break;
 }
 RT best;
}

int main(){
 ios::sync_with_stdio(0);cin.tie(0);
 init();nload();
 Board b,lb;b.fen(SP);vector<u64>gh{b.h},lgh;bool bok=1,hl=0,pond=0;
 string ln,pd;
 while(getline(cin,ln)){
  istringstream ss(ln);vector<string>tk;for(string w;ss>>w;)tk.push_back(std::move(w));
  if(tk.empty())continue;
  int n=tk.size();const string&c=tk[0];
  if(c=="uci")cout<<"id name Spike-64K\nid author Spike Team\noption name Hash type spin default 256 min 1 max 512\noption name Contempt type spin default 15 min -100 max 100\nuciok"<<endl;
  EI(c=="isready"){tt_en();cout<<"readyok"<<endl;}
  EI(c=="ucinewgame"){reset();b.fen(SP);gh={b.h};bok=1;hl=0;pd.clear();pond=0;}
  EI(c=="setoption"&&n>=5&&tk[1]=="name"&&tk[3]=="value"){
   string nm=tk[2];for(char&ch:nm)ch=tolower(u8(ch));
   i64 v=strtoll(tk[4].c_str(),0,10);
   if(nm=="hash"&&v>0){size_t nb=CL(v,1ll,512ll);if(nb!=tt_req||!tt_ok){tt_req=nb;tt_ok=0;vector<TTE>().swap(tte);ttmb=0;ttmk=0;}}
   EI(nm=="contempt")cont=CL(v,-100ll,100ll);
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
     ML l;gen<0>(lb,l);
     F(k,l.n){Board nb=lb;if(nb.make(l.m[k])&&nb.eq(pb)){nb.hm=pb.hm;pb=nb;pgh=lgh;pgh.push_back(pb.h);break;}}
    }
    if(i<n&&tk[i]=="moves"){++i;while(i<n){u16 mv=parse_mv(pb,tk[i++]);if(!mv||!pb.make(mv)){ok=0;break;}pgh.push_back(pb.h);}}
   }
   bok=ok;if(ok){b=pb;gh=std::move(pgh);}
  }EI(c=="go"){
   if(!bok){cout<<"bestmove 0000"<<endl;continue;}
   t0=Clk::now();tt_en();
   maxd=64;maxn=~0ull;soft=hard=1ll<<60;ft=0;
   i64 wt=-1,bt=-1,wi=0,bi=0,mt=-1,mtg=-1;bool inf=0,ip=0,col=0,hl_=0;alw.clear();
   auto pi=[](const string&s)->i64{RT CL(strtoll(s.c_str(),0,10),0ll,1000000000ll);};
   for(int i=1;i<n;++i){
    const string&t=tk[i];
    if(t=="searchmoves"){col=1;continue;}
    if(col){if(u16 m=parse_mv(b,t)){alw.push_back(m);continue;}col=0;}
    auto nx=[&](bool f=1){hl_|=f;RT i+1<n?pi(tk[++i]):0;};
    if(t=="depth")maxd=nx();EI(t=="nodes")maxn=nx();EI(t=="movetime")mt=nx();
    EI(t=="mate")maxd=min<i64>(MP-2,max(1ll,nx()*2+1));
    EI(t=="wtime")wt=nx();EI(t=="btime")bt=nx();EI(t=="winc")wi=nx(0);
    EI(t=="binc")bi=nx(0);EI(t=="movestogo")mtg=nx(0);
    EI(t=="infinite")inf=hl_=1;EI(t=="ponder")ip=hl_=1;
   }
   constexpr i64 OVH=50;
   if(inf||ip){soft=hard=100;ft=1;}
   EI(mt>=0){soft=hard=max(1ll,mt-min(OVH,mt/4));ft=1;}
   EI(wt>=0||bt>=0){
    i64 mt_=b.side?(bt>=0?bt:5000):(wt>=0?wt:5000),mi=b.side?bi:wi;
    i64 us=max(1ll,mt_-OVH);
    if(mt_<=80)soft=hard=max(1ll,mt_/6);
    else{
     i64 dv=CL<i64>(mtg>0?mtg:/*@TMN 10 40*/17,2,45),bs=us/dv+mi*/*@TMI 40 120*/75/100;
     i64 hc=mt_<1000?max(5ll,us/4):us*50/100;
     hard=max(5ll,min(bs*/*@TMH 15 80*/45/10,hc));
     soft=max(4ll,min(bs,hard*60/100));
    }
   }EI(!hl_){soft=hard=100;ft=1;}
   u16 bm=go(b,gh);
   if(bm){Board af=b;if(af.make(bm)){lb=af;lgh=gh;lgh.push_back(af.h);hl=1;}}
   string ms=muci(bm);
   if(inf||ip){pd=ms;pond=ip;}else cout<<"bestmove "<<ms<<endl;
  }EI(!pd.empty()&&(c=="stop"||(c=="ponderhit"&&pond))){cout<<"bestmove "<<pd<<endl;pd.clear();pond=0;}
  EI(c=="eval"){refresh(b);cerr<<"static eval: "<<neval(b)<<" cp"<<endl;}
  EI(c=="quit")break;
 }
 RT 0;
}
