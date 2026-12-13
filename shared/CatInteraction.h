#ifndef CXMT_CAT_INTERACTION_H
#define CXMT_CAT_INTERACTION_H
// Shared by the two native clients. Only aggregate counts and elapsed times enter.
// A decision consumes its episode even when rejected. No deferred toast queue.
#include <stdint.h>
#include <string.h>
#include <math.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { CT_BURST, CT_TYPING, CT_BREAK, CT_PAT, CT_REPEAT, CT_QUIET, CT_SCROLL, CT_MOVE, CT_SCENES };
static inline int ct_first(int s) {
    static const int first[] = {1,141,321,481,781,991,1191,1361,1501};
    return first[s];
}
static inline int ct_scene(int id) {
    if(id>0) for(int i=0;i<CT_SCENES;i++) if(id<ct_first(i+1))return i;
    return -1;
}
static inline int ct_chance(int mode,int scene) {
    static const uint8_t odds[2][8]={{12,15,25,22,35,20,10,15},{32,40,55,55,70,50,25,40}};
    return mode>=1 && mode<=2 && scene>=0 && scene<CT_SCENES ? odds[mode-1][scene] : 0;
}
// Persist only line numbers, topic numbers and coarse display times.
// Never persist typing statistics, cursor activity, or the text of a bubble.
typedef struct {
    uint32_t format;
    uint32_t shown[24];
    uint16_t recent[128], topics[8];
    uint8_t used[188];
} CTMemory;

static inline void ct_validate(CTMemory *m) {
    if(m->format!=0x43540101u) { memset(m,0,sizeof *m); m->format=0x43540101u; }
}
static inline int ct_allowed(const CTMemory *m,int mode,int scene,uint32_t now) {
    if(!ct_chance(mode,scene))return 0;
    int chatty=mode==2, hour=0, shift=0, day=0, breaks=0;
    for(int i=0;i<24 && m->shown[i];i++) {
        uint32_t at=m->shown[i], age=at<=now?now-at:0;
        if(at>now && at-now>86400)continue;
        if(age<(chatty?420u:1200u))return 0;
        int previous=ct_scene(m->recent[i]);
        if(previous==scene && age<(scene==CT_BREAK?(chatty?5400u:7200u):(chatty?1500u:3600u)))return 0;
        if(age<3600)++hour;
        if(age<28800) { ++shift; if(previous==CT_BREAK)++breaks; }
        if(age<86400)++day;
    }
    return hour<(chatty?5:2) && shift<(chatty?16:7) && day<(chatty?24:10)
        && (scene!=CT_BREAK || breaks<(chatty?3:2));
}
static inline void ct_record(CTMemory *m,int id,int topic,uint32_t now) {
    memmove(m->recent+1,m->recent,127*sizeof(uint16_t));
    memmove(m->shown+1,m->shown,23*sizeof(uint32_t));
    memmove(m->topics+1,m->topics,7*sizeof(uint16_t));
    m->recent[0]=(uint16_t)id; m->shown[0]=now; m->topics[0]=(uint16_t)topic;
    m->used[id/8]|=(uint8_t)(1u<<(id%8));
}
// File format: stable numeric ID, shared topic ID, Chinese and English, tab separated.
// Scan only after passing the frequency and probability gates. A malformed resource
// simply leaves the pet quiet. Both languages share the same shuffle history.
static inline int ct_number(const char **p,const char *e) {
    int n=0;
    while(*p<e && **p>='0' && **p<='9') {
        n=n*10+**p-'0'; (*p)++; if(n>65535)return -1;
    }
    if(*p==e || **p!='\t')return -1;
    ++*p;return n;
}
static inline int ct_pick(CTMemory *m,int scene,uint32_t seed,uint32_t now,int english,
                          const char *data,int length,char *out,int size) {
    if(scene<0 || scene>=CT_SCENES || !data || length<1 || length>1048576 || size<1)return 0;
    const int first=ct_first(scene), end=ct_first(scene+1);
    int priority=10, chosen=0, topic=0, count=0, len=0;
    const char *p=data, *e=data+length, *choice=NULL;
    for(int id=1;id<end;id++){
        const char *nl=(const char*)memchr(p,'\n',(size_t)(e-p));
        if(!nl)nl=e;
        const char *q=nl;
        if(q>p && q[-1]=='\r')--q;
        if(ct_number(&p,q)!=id)return 0;
        int group=ct_number(&p,q);
        if(group<1)return 0;
        if(id>=first){
            const char *tab=(const char*)memchr(p,'\t',(size_t)(q-p));
            if(!tab || tab==p || tab+1>=q)return 0;
            int recent=0, similar=0;
            for(int j=0;j<128;j++)if(m->recent[j]==id){recent=1;break;}
            for(int j=0;j<8;j++)if(m->topics[j]==group){similar=1;break;}
            int rank=(m->used[id/8]&(1u<<(id%8))?2:0)+similar;
            if(!recent && rank<=priority) {
                if(rank<priority){priority=rank;count=0;}
                seed=seed*1664525u+1013904223u;
                if(((uint64_t)seed*(uint32_t)++count>>32)==0) {
                    chosen=id;topic=group;choice=english?tab+1:p;
                    len=(int)((english?q:tab)-choice);
                }
            }
        }
        p=nl<e?nl+1:e;
    }
    // Smallest pool is 140, larger than the recent list. Reset only that pool.
    if(!chosen || len<=0 || len>=size || memchr(choice,0,(size_t)len))return 0;
    if(priority>=2)for(int id=first;id<end;id++)m->used[id/8]&=(uint8_t)~(1u<<(id%8));
    memcpy(out,choice,(size_t)len);out[len]=0;
    ct_record(m,chosen,topic,now);
    return chosen;
}

static inline int ct_clock_block(int secondOfDay,int daily,int hourly) {
    static const int times[]={0,41400,47100,63000,70200};
    if(hourly && (secondOfDay%3600>=3540 || secondOfDay%3600<95))return 1;
    if(daily)for(int i=0;i<5;i++){
        int elapsed=(secondOfDay-times[i]+86400)%86400;
        if(elapsed>=86340 || elapsed<102)return 1;
    }
    return 0;
}

// The live window is intentionally volatile. It holds one activity bucket per
// second, with the high bit marking a wheel event, and is dropped on interruption.
typedef struct {
    double lastTick, start, lastWork, lastKey, lastScroll, lastPat, patStart, moveAt;
    double recentPat[3], lastMoveStamp, lastScrollStamp, headDistance, stroke;
    uint32_t keyCounter;
    int cursor, active, patCount, patValid, patLong, workPending, keysInRun;
    int wheelParts, wheelHead;
    double wheels[6];
    uint8_t bins[1801];
} CTLive;
static inline void ct_pause(CTLive *s) { if(s->active)memset(s,0,sizeof *s); }
static inline void ct_reset_work(CTLive *s,double t) {
    s->start=t;s->lastWork=s->lastKey=s->lastScroll=-1000;
    s->workPending=0;s->wheelParts=s->wheelHead=s->keysInRun=0;
    memset(s->bins,0,sizeof s->bins);
}
static inline int ct_bin(const CTLive *s,int offset) {return s->bins[(s->cursor+1801-offset)%1801];}
// Run on the existing UI clock. Timestamps are monotonic. Counters describe
// the existing pet animation only; no hook, callback or permission is added.
static inline int ct_observe(CTLive *s,double t,uint32_t total,double headDistance,
                            double scrollStamp,double moveStamp,double pointerStamp) {
    if(!s->active || t<s->lastTick || t-s->lastTick>4 || total<s->keyCounter){
        memset(s,0,sizeof *s);s->active=1;s->lastTick=t;
        s->lastPat=s->moveAt=-1000;s->lastMoveStamp=moveStamp;
        if(moveStamp>0 && t>=moveStamp && t-moveStamp<.4)s->moveAt=moveStamp;
        s->lastScrollStamp=scrollStamp;s->headDistance=headDistance;s->keyCounter=total;
        ct_reset_work(s,t);return -1;
    }
    if(t-s->lastTick<.08)return -1;
    int elapsed=(int)(floor(t)-floor(s->lastTick));
    s->lastTick=t;
    while(elapsed-->0){s->cursor=(s->cursor+1)%1801;s->bins[s->cursor]=0;}
    uint32_t keys=total-s->keyCounter;s->keyCounter=total;
    double stroke=headDistance-s->headDistance;s->headDistance=headDistance;
    int wheel=scrollStamp>s->lastScrollStamp;s->lastScrollStamp=scrollStamp;
    if(moveStamp>s->lastMoveStamp){
        s->moveAt=t;s->patValid=0;s->patCount=0;s->stroke=0;s->lastPat=-1000;
        ct_reset_work(s,t);
    }
    s->lastMoveStamp=moveStamp;
    if(keys || wheel){
        s->moveAt=-1000;
        if(t-s->lastWork>180)ct_reset_work(s,t);
        s->workPending=1;s->lastWork=t;
        if(keys){
            if(t-s->lastKey>2)s->keysInRun=0;
            int sum=(s->bins[s->cursor]&127)+(int)(keys>127?127:keys);
            s->bins[s->cursor]=(uint8_t)((s->bins[s->cursor]&128)|(sum>127?127:sum));
            s->keysInRun+= (int)(keys>127?127:keys);
            s->lastKey=t;
        }
        if(wheel) {
            s->bins[s->cursor]|=128;
            if(t-s->lastScroll>1.2){
                s->wheels[s->wheelHead]=t;
                s->wheelHead=(s->wheelHead+1)%6;
                if(s->wheelParts<6)++s->wheelParts;
            }
            s->lastScroll=t;
        }
    }
    if(stroke>0){
        s->moveAt=-1000;
        if(t-s->lastPat>.38){s->stroke=0;s->patStart=t;s->patLong=0;}
        double before=s->stroke;
        s->stroke+=stroke;s->lastPat=t;
        if(before<=45 && s->stroke>45){
            s->recentPat[0]=s->recentPat[1];s->recentPat[1]=s->recentPat[2];s->recentPat[2]=t;
            if(s->patCount<3)++s->patCount;
            s->patValid=1;
            if(s->patCount==3 && t-s->recentPat[0]<=12)s->patLong=1;
        }
        if(s->stroke>45 && t-s->patStart>=3.5)s->patLong=1;
        return -1;
    }
    if(keys || wheel){s->patValid=0;return -1;}
    if(s->patValid){
        if(t-s->lastPat<1.5)return -1;
        s->patValid=0;
        s->workPending=0;
        return t-s->lastPat<4?(s->patLong?CT_REPEAT:CT_PAT):-1;
    }
    if(t-s->moveAt>=2 && s->moveAt>=0) {
        double age=t-s->moveAt;s->moveAt=-1000;
        return age<=5?CT_MOVE:-1;
    }
    double idle=t-s->lastWork;
    if(!s->workPending || idle<2 || t-s->lastPat<1.5)return -1;
    // One pause, one candidate. Longer work stretches win over a short burst.
    int typing=0, taps=0, busy=0, longWork=0;
    int span=(int)(floor(s->lastWork)-floor(s->start))+1;
    int stop=(int)(floor(t)-floor(s->lastWork));
    if(span>=240){
        for(int k=0;k<360 && stop+5*k+4<=1800;k++){
            int n=0,sw=0;
            for(int j=0;j<5;j++){int v=ct_bin(s,stop+k*5+j);n+=v&127;sw+=v>>7;}
            if(k<96){taps+=n;typing+=n>=3;}
            if(n>=3 || sw>=2) {longWork++; if(k<144)busy++;}
        }
    }
    int scene=-1;
    if(span>=1800 && longWork>=216) {
        if(idle<15)return -1;
        if(idle<=45)scene=CT_BREAK;
    } else if(span>=720 && busy>=96) {
        if(idle<30 || (idle<=90 && (pointerStamp<=s->lastWork || t-pointerStamp>12)))return -1;
        if(idle<=90)scene=CT_QUIET;
    } else if(typing>=48 && taps>=240){
        if(idle<8)return -1;
        if(idle<=20)scene=CT_TYPING;
    } else {
        int recentKeys=0, seconds=0, first=0;
        if(s->lastWork==s->lastKey && s->keysInRun>=45) {
            for(int j=0;j<10;j++){int n=ct_bin(s,stop+j)&127;recentKeys+=n;if(n){seconds++;first=j;}}
        }
        if(recentKeys>=45 && seconds>=6 && first>=6 && idle<=5)scene=CT_BURST;
        else if(s->wheelParts==6 && s->lastWork==s->lastScroll &&
                t-s->wheels[s->wheelHead]<=90 && s->lastScroll-s->wheels[s->wheelHead]>=40){
            if(idle<4)return -1;
            if(idle<=10)scene=CT_SCROLL;
        }
    }
    s->workPending=0;
    if(scene==CT_SCROLL)s->wheelParts=s->wheelHead=0;
    if(scene==CT_BURST)s->keysInRun=0;
    if(scene==CT_BREAK || scene==CT_QUIET || scene==CT_TYPING)ct_reset_work(s,t);
    return scene;
}
#ifdef __cplusplus
}
#endif
#endif
