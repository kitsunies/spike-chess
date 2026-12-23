// Positions in the format of the bullet trainer (32 bytes, side to move is "white") to SPKD-72 records.
// Stockfish's internal scores (208 = one pawn) times 0.55 match the labels of our other data.
//   g++ -O2 -o bullet_to_spkd bullet_to_spkd.cpp
//   curl -sSL URL.bullet.bin.zst | zstd -dc | ./bullet_to_spkd OUT.spkd [MAX_RECORDS] [SCALE]
#include<cstdio>
#include<cstdlib>
#include<cstdint>
#include<cstring>
#include<vector>
int main(int c,char**a){FILE*o=fopen(a[1],"wb");long long mx=c>2?atoll(a[2]):1ll<<60,n=0,bad=0;double f=c>3?atof(a[3]):.55;char h[16]{};fwrite(h,1,16,o);
 std::vector<uint8_t>I(32<<16),O(72<<16);size_t k;
 while(n<mx&&(k=fread(I.data(),32,1<<16,stdin))){uint8_t*w=O.data();
  for(size_t i=0;i<k&&n<mx;++i){const uint8_t*r=&I[i*32];uint64_t oc;memcpy(&oc,r,8);int m=0,wk=-1,bk=-1;memset(w,0,72);memset(w+32,255,32);
   if(__builtin_popcountll(oc)>32){++bad;continue;}
   for(uint64_t b=oc;b;b&=b-1,++m){int s=__builtin_ctzll(b),p=(r[8+m/2]>>(m%2*4))&15,t=p&7,e=p>>3;if(t>5){wk=-2;break;}w[m]=s;w[32+m]=t+6*e;if(t==5)(e?bk:wk)=s;}
   if(wk<0||bk<0){++bad;continue;}
   w[64]=m;w[65]=0;w[66]=wk;w[67]=bk;w[68]=r[26];w[69]=0;int16_t v;memcpy(&v,r+24,2);v=int16_t(v*f);memcpy(w+70,&v,2);w+=72;++n;}
  fwrite(O.data(),1,w-O.data(),o);}
 fclose(o);fprintf(stderr,"%lld records, %lld skipped\n",n,bad);}
