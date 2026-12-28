#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
static int n,m,nf;
static uint64_t F[200000];
static int *by[64]; static int byn[64];
static long long cnt=0,nodes=0,distok=0,distfail=0;
static uint64_t witness_hash;
static uint64_t fnv_byte(uint64_t h,unsigned char b){h^=b;h*=1099511628211ULL;return h;}
typedef struct{uint64_t S;uint64_t wh;unsigned char method;} Record;
static Record *records; static long long nrecords,caprecords;
static void add_record(uint64_t S,int method){
 if(nrecords==caprecords){caprecords=caprecords?caprecords*2:65536;records=realloc(records,sizeof(Record)*caprecords);}
 records[nrecords].S=S;records[nrecords].wh=witness_hash;records[nrecords].method=method;nrecords++;
}
static int cmp_record(const void*a,const void*b){uint64_t x=((Record*)a)->S,y=((Record*)b)->S;return x<y?-1:x>y;}
static int cmp64(const void*a,const void*b){uint64_t x=*(uint64_t*)a,y=*(uint64_t*)b;return x<y?-1:x>y;}
// distance colouring: vars are distances in S (indices 0..m-1, only those in S matter)
static int types[16384][3]; static int ntypes;
static int assign_[64];
static int nae_rec(int pos,int *vars,int nv){
 if(pos==nv)return 1;
 int v=vars[pos];
 for(int c=0;c<2;c++){
  assign_[v]=c; int ok=1;
  for(int t=0;t<ntypes;t++){
   int a=assign_[types[t][0]],b=assign_[types[t][1]],d=assign_[types[t][2]];
   if(a>=0&&a==b&&b==d){ok=0;break;}
  }
  if(ok&&nae_rec(pos+1,vars,nv))return 1;
  assign_[v]=-1;
 }
 return 0;
}
static int dist_colouring(uint64_t S){
 int signed_[128];int ns=0;
 for(int d=1;d<=m;d++)if((S>>(d-1))&1){signed_[ns++]=d; if(2*d!=n)signed_[ns++]=n-d;}
 ntypes=0;
 for(int i=0;i<ns;i++)for(int j=i+1;j<ns;j++){
  int a=signed_[i],b=signed_[j];
  int dab=abs(a-b)%n; if(dab>n-dab)dab=n-dab;
  if(!dab||!((S>>(dab-1))&1))continue;
  int da=a>n-a?n-a:a, db=b>n-b?n-b:b;
  int t[3]={da-1,db-1,dab-1};
  // sort
  for(int x=0;x<3;x++)for(int y=x+1;y<3;y++)if(t[x]>t[y]){int tmp=t[x];t[x]=t[y];t[y]=tmp;}
  int dup=0;for(int k=0;k<ntypes;k++)if(!memcmp(types[k],t,sizeof(t))){dup=1;break;}
  if(!dup){memcpy(types[ntypes++],t,sizeof(t));}
 }
 int vars[64],nv=0,occ[64]={0};
 for(int d=0;d<m;d++)if((S>>d)&1)vars[nv++]=d;
 for(int t=0;t<ntypes;t++)for(int k=0;k<3;k++)occ[types[t][k]]++;
 // sort vars by occ desc (insertion)
 for(int i=1;i<nv;i++){int v=vars[i],j=i-1;while(j>=0&&occ[vars[j]]<occ[v]){vars[j+1]=vars[j];j--;}vars[j+1]=v;}
 for(int d=0;d<64;d++)assign_[d]=-1;
 int ok=nae_rec(0,vars,nv);
 if(ok){witness_hash=1469598103934665603ULL;witness_hash=fnv_byte(witness_hash,1);
  for(int d=0;d<m;d++)if((S>>d)&1)witness_hash=fnv_byte(witness_hash,assign_[d]);}
 return ok;
}

static long long edgeok=0,edgefail=0,maxsteps=0;
static uint64_t rngstate;
static uint64_t xr(void){rngstate^=rngstate<<13;rngstate^=rngstate>>7;rngstate^=rngstate<<17;return rngstate;}
// edge colouring via min-conflicts; returns 1 if avoiding colouring found
static int edge_colouring(uint64_t S){
 static uint64_t adj[128][2];
 static short eidx[128][128];
 static int eu[8192],ev[8192];
 static int tri[65536][3];
 static int *inc[8192]; static int incn[8192],inccap[8192];
 for(int i=0;i<n;i++){adj[i][0]=adj[i][1]=0;for(int j=0;j<n;j++)eidx[i][j]=-1;}
 int E=0;
 for(int i=0;i<n;i++)for(int d=1;d<=m;d++)if((S>>(d-1))&1){
   int j=(i+d)%n; adj[i][j>>6]|=1ULL<<(j&63);
 }
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if((adj[i][j>>6]>>(j&63))&1){eidx[i][j]=eidx[j][i]=E;eu[E]=i;ev[E]=j;E++;}
 int T=0;
 for(int e=0;e<E;e++){int i=eu[e],j=ev[e];
   uint64_t w0=adj[i][0]&adj[j][0],w1=adj[i][1]&adj[j][1];
   // k>j only
   if(j<63){w0&=~0ULL<<(j+1);}else if(j==63){w0=0;}else if(j<127){w0=0;w1&=~0ULL<<((j&63)+1);}else{w0=0;w1=0;}
   while(w0){int k=__builtin_ctzll(w0);w0&=w0-1;tri[T][0]=e;tri[T][1]=eidx[i][k];tri[T][2]=eidx[j][k];T++;}
   while(w1){int k=64+__builtin_ctzll(w1);w1&=w1-1;tri[T][0]=e;tri[T][1]=eidx[i][k];tri[T][2]=eidx[j][k];T++;}
 }
 if(T==0)return 1;
 for(int e=0;e<E;e++){incn[e]=0;inccap[e]=16;inc[e]=malloc(sizeof(int)*16);}
 for(int t=0;t<T;t++)for(int k=0;k<3;k++){int e=tri[t][k];
   if(incn[e]==inccap[e]){inccap[e]*=2;inc[e]=realloc(inc[e],sizeof(int)*inccap[e]);}
   inc[e][incn[e]++]=t;}
 static unsigned char col[8192],mono[65536];
 static int bad[65536],pos[65536];
 rngstate=S*1000003ULL+n*97ULL+88172645463325252ULL;
 int found=0;
 for(int restart=0;restart<30&&!found;restart++){
  for(int e=0;e<E;e++)col[e]=xr()&1;
  int nbad=0;
  for(int t=0;t<T;t++){mono[t]=(col[tri[t][0]]==col[tri[t][1]]&&col[tri[t][1]]==col[tri[t][2]]);
    if(mono[t]){pos[t]=nbad;bad[nbad++]=t;}else pos[t]=-1;}
  for(int step=0;step<200000;step++){
   if(!nbad){found=1;if(step>maxsteps)maxsteps=step;break;}
   int t=bad[xr()%nbad];
   int chosen;
   if(xr()%10==0){chosen=tri[t][xr()%3];}
   else{
    int bestdelta=1<<30;chosen=tri[t][0];
    for(int k=0;k<3;k++){int e=tri[t][k];int delta=0;
     for(int q=0;q<incn[e];q++){int tt=inc[e][q];
       int a=col[tri[tt][0]],b=col[tri[tt][1]],c=col[tri[tt][2]];
       // flip e: mono after?
       int na=a,nb=b,nc=c;
       if(tri[tt][0]==e)na^=1; if(tri[tt][1]==e)nb^=1; if(tri[tt][2]==e)nc^=1;
       delta+=((na==nb&&nb==nc)?1:0)-(mono[tt]?1:0);
     }
     if(delta<bestdelta){bestdelta=delta;chosen=e;}
    }
   }
   col[chosen]^=1;
   for(int q=0;q<incn[chosen];q++){int tt=inc[chosen][q];
     int nm=(col[tri[tt][0]]==col[tri[tt][1]]&&col[tri[tt][1]]==col[tri[tt][2]]);
     if(nm&&!mono[tt]){mono[tt]=1;pos[tt]=nbad;bad[nbad++]=tt;}
     else if(!nm&&mono[tt]){mono[tt]=0;int p=pos[tt];int last=bad[--nbad];bad[p]=last;pos[last]=p;pos[tt]=-1;}
   }
  }
 }
 if(found){witness_hash=1469598103934665603ULL;witness_hash=fnv_byte(witness_hash,2);
  for(int e=0;e<E;e++)witness_hash=fnv_byte(witness_hash,col[e]);}
 for(int e=0;e<E;e++)free(inc[e]);
 return found;
}
void rec(uint64_t S,uint64_t O){
 nodes++;
 uint64_t ALL=(m==64?~0ULL:((1ULL<<m)-1));
 while(1){
  uint64_t U=ALL&~(S|O); uint64_t forced=0;
  for(int i=0;i<nf;i++){uint64_t rest=F[i]&~S; if(!rest)return; if(!(rest&(rest-1))&&(rest&U))forced|=rest;}
  if(forced){O|=forced;continue;}
  int dead=0; uint64_t force_in=0; uint64_t oo=O;
  while(oo){int d=__builtin_ctzll(oo);oo&=oo-1;
   int blocked=0,nv=0;uint64_t viable=0;
   for(int j=0;j<byn[d];j++){uint64_t rest=F[by[d][j]]&~(S|(1ULL<<d));
     if(!rest){blocked=1;break;}
     if(!(rest&O)){nv++;viable=rest;if(nv>1)break;}}
   if(blocked)continue;
   if(!nv){dead=1;break;}
   if(nv==1)force_in|=viable;
  }
  if(dead)return;
  if(force_in){S|=force_in;continue;}
  break;
 }
 uint64_t U=ALL&~(S|O);
 if(!U){cnt++; if(dist_colouring(S)){distok++;add_record(S,1);} else {distfail++; if(edge_colouring(S)){edgeok++;add_record(S,2);} else {edgefail++; printf("UNRESOLVED n=%d S=%llu\n",n,(unsigned long long)S);fflush(stdout);}} return;}
 int best=-1,bestscore=-1; uint64_t uu=U;
 while(uu){int d=__builtin_ctzll(uu);uu&=uu-1;int score=0;
  for(int j=0;j<byn[d];j++){uint64_t rest=F[by[d][j]]&~S; if(__builtin_popcountll(rest)==2)score++;}
  if(score>bestscore){bestscore=score;best=d;}
 }
 rec(S|(1ULL<<best),O);
 rec(S,O|(1ULL<<best));
}
int main(int argc,char**argv){
 for(n=atoi(argv[1]);n<=atoi(argv[2]);n++){
  struct timespec t0,t1;clock_gettime(CLOCK_MONOTONIC,&t0);
  m=n/2;
  static uint64_t sets[200000];int ns=0;
  for(int x=1;x<n;x++)for(int y=x+1;y<n;y++)for(int z=y+1;z<n;z++){
   int p[4]={0,x,y,z};uint64_t s=0;
   for(int i=0;i<4;i++)for(int j=i+1;j<4;j++){int d=abs(p[i]-p[j])%n;if(d>n-d)d=n-d;s|=1ULL<<(d-1);}
   sets[ns++]=s;
  }
  qsort(sets,ns,8,cmp64);
  static uint64_t uniq[200000];int nu=0;
  for(int i=0;i<ns;i++)if(!i||sets[i]!=sets[i-1])uniq[nu++]=sets[i];
  static uint64_t bypop[200000];int idx=0;
  for(int pc=1;pc<=6;pc++)for(int i=0;i<nu;i++)if(__builtin_popcountll(uniq[i])==pc)bypop[idx++]=uniq[i];
  nf=0;
  for(int i=0;i<nu;i++){int sub=0;for(int j=0;j<nf;j++)if((F[j]&bypop[i])==F[j]){sub=1;break;}if(!sub)F[nf++]=bypop[i];}
  for(int d=0;d<64;d++){byn[d]=0;by[d]=malloc(sizeof(int)*(nf+1));}
  for(int i=0;i<nf;i++)for(int d=0;d<m;d++)if((F[i]>>d)&1)by[d][byn[d]++]=i;
  cnt=0;nodes=0;distok=0;distfail=0;edgeok=0;edgefail=0;maxsteps=0;nrecords=0;rec(0,0);
  clock_gettime(CLOCK_MONOTONIC,&t1);
  double dt=(t1.tv_sec-t0.tv_sec)+1e-9*(t1.tv_nsec-t0.tv_nsec);
  qsort(records,nrecords,sizeof(Record),cmp_record);
  uint64_t mh=fnv_byte(1469598103934665603ULL,n),wh=fnv_byte(1469598103934665603ULL,n);
  for(long long i=0;i<nrecords;i++){
   for(int k=0;k<8;k++)mh=fnv_byte(mh,(records[i].S>>(8*k))&255);
   for(int k=0;k<8;k++)wh=fnv_byte(wh,(records[i].wh>>(8*k))&255);
   wh=fnv_byte(wh,records[i].method);
  }
  printf("%d masks %lld distok %lld edgeok %lld unresolved %lld maxsteps %lld nodes %lld forbidden %d maskhash %016llx witnesshash %016llx t %.2f\n",n,cnt,distok,edgeok,edgefail,maxsteps,nodes,nf,(unsigned long long)mh,(unsigned long long)wh,dt);fflush(stdout);
  for(int d=0;d<64;d++)free(by[d]);
 }
 return 0;
}
