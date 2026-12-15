#ifndef CAT_SECRETS_H
#define CAT_SECRETS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Versioned, fixed-width per-install state. Civil days count from 1970-01-01,
// elapsed intervals use Unix seconds. No keystrokes or pointer trails.
typedef struct CsState {
    int64_t lastStart, priorStart, lastRare, lastPet;
    uint32_t magic;
    int32_t day;
    uint16_t pets;
    uint8_t personality, today, dry, counted, won, carry;
    uint8_t used[70];
    int8_t last[3];
    uint8_t spare[7];
    // Keep the first 128 bytes byte-compatible with Mac 60 / Windows 10912.
    int64_t older[5];  // third through seventh newest, across midnight
    uint32_t cadenceVersion;
    int32_t signatureDay, familiarDay[2], familiarDue[2], keepsakeDay[3], keepsakeDue;
    uint8_t ordinaryToday;
    uint8_t padding[3];
    // The first 216 bytes stay readable by the previous scheduler. Its
    // 7-slot ledger governs rare eligibility, even when a bonus is active.
    int64_t lastHead, lastOrdinary, actualOlder[6];
    uint16_t headToday, headYesterday;
    uint8_t normalToday, affinityVersion;
    uint8_t reserved[2];
} CsState;

enum { CS_LEGACY_SIZE=128, CS_CADENCE_SIZE=216, CS_LIMIT=7, CS_GAP=2700,
       CS_WINDOW=28800, CS_AFFINITY_LIMIT=14, CS_AFFINITY_GAP=600 };
typedef char CsCheckCadenceOffset[(offsetof(CsState,lastHead)==CS_CADENCE_SIZE) ? 1 : -1];

// Ephemeral, owned by the director. Never persist a pending animation.
typedef struct CsRound {
    uint8_t baselineStarted, ordinaryTried;
} CsRound;
typedef char CsCheckHistoryOffset[(offsetof(CsState,older)==CS_LEGACY_SIZE) ? 1 : -1];


// Migrate only facts present in old records. Earlier pet totals included
// body strokes and cannot safely be treated as evidence of head strokes.
static inline void cs_seed_ordinary(CsState* s) {
    s->normalToday=(uint8_t)(s->today-(s->won && s->today ? 1 : 0));
    s->lastOrdinary=0;
    memset(s->actualOlder,0,sizeof(s->actualOlder));
    int next=0;
    for (int i=0;i<7;++i) {
        int64_t t=i==0 ? s->lastStart : i==1 ? s->priorStart : s->older[i-2];
        if (!t || t==s->lastRare) continue;
        if (!next) s->lastOrdinary=t;
        else s->actualOlder[next-1]=t;
        ++next;
    }
}
static inline int cs_init(CsState* s,unsigned seed) {
    if (s->magic==0x43530101u && s->personality<5 && s->dry<=13 &&
        s->today<=CS_LIMIT && s->day>=0 && s->day<4000000) {
        if (s->cadenceVersion!=1) {
            memset((uint8_t*)s+CS_LEGACY_SIZE,0,sizeof(*s)-CS_LEGACY_SIZE);
            s->cadenceVersion=1;
        } else if (s->affinityVersion==1 && s->normalToday<=CS_AFFINITY_LIMIT) return 0;
        memset((uint8_t*)s+CS_CADENCE_SIZE,0,sizeof(*s)-CS_CADENCE_SIZE);
        cs_seed_ordinary(s);
    } else {
        memset(s,0,sizeof(*s));
        s->magic=0x43530101u;
        s->cadenceVersion=1;
        s->personality=(uint8_t)(seed%5);
        s->last[0]=s->last[1]=s->last[2]=-1;
    }
    s->affinityVersion=1;
    return 1;
}
static inline int cs_sleep(int id) { return (id>=0 && id<8) || (id>=32 && id<=41); }
static inline int cs_pool(int id) { return id>=65 ? 2 : cs_sleep(id); }
static inline double cs_duration(int id) {
    static const uint8_t tenths[] = {72,68,70,66,76,72,74,70,74,70,66,72,68,70,76,72,68,64,66,58,68,66,58,68,72,68,66,62,68,66,66,72,76,74,76,74,78,74,72,72,74,78,74,76,72,68,76,78,68,68,72,68,74,70,76,72,72,66,72,74,76,76,72,76,78,82,84,84,80,82};
    return id>=0 && id<70 ? tenths[id]/10.0 : 0;
}
static inline void cs_day(CsState* s,int day) {
    if (day<=s->day) return;
    s->carry=(uint8_t)(day==s->day+1 && s->pets>=51 && !s->won);
    s->headYesterday=day==s->day+1 ? s->headToday : 0;
    s->headToday=0;
    s->normalToday=0;
    s->pets=0;
    s->ordinaryToday=s->today=s->counted=s->won=0;
    s->day=day;
}
static inline int cs_pet(CsState* s,int64_t now,int day) {
    int changed=day>s->day;
    cs_day(s,day);
    if (day!=s->day || (s->lastPet && now-s->lastPet<30)) return changed;
    s->lastPet=now;
    if (s->pets<65535) ++s->pets;
    return 1;
}
// Called only on the first threshold crossing of a real head stroke.
static inline int cs_head(CsState* s,int64_t now,int day) {
    int changed=day>s->day;
    cs_day(s,day);
    if (day!=s->day || (s->lastHead && now-s->lastHead<30)) return changed;
    s->lastHead=now;
    if (s->headToday<65535) ++s->headToday;
    return 1;
}
static inline int cs_boosted(const CsState* s) {
    return s->headToday>=50 || s->headYesterday>=50;
}
// Until the first actual display of this local date, including across
// restarts. Declined rolls and the rare ledger alone do not end the lift.
static inline double cs_ordinary_chance(const CsState* s,int boost) {
    int first=!s->normalToday && !s->won;
    return boost ? (first ? 0.85 : 0.65) : (first ? 0.50 : 0.25);
}
// Hundredths keep the exact 10/15/20 percent boundaries.
static inline double cs_rare_probability(const CsState* s) {
    int base=(s->carry || s->pets>=31) ? 20 : s->pets>=11 ? 15 : 10;
    int bonus=s->dry>=13 ? 20 : s->dry>=9 ? 10 : s->dry>=6 ? 5 : 0;
    return (base+bonus)/100.0;
}
static inline double cs_weight(int id,int personality,int weekday,int md,int mins,int payday,int holiday) {
    // Special events influence which surprise to show, never when to interrupt.
    switch (id) {
    case 65: return mins<1020 ? 0 : weekday==5 ? 8 : weekday>=1 && weekday<=4 ? 3 : 1;
    case 66: return mins>=785 && mins<840 ? 3 : 1;
    case 67: return weekday==1 && mins<720 ? 4 : 1;
    case 68: return mins>=1320 ? 10 : mins>=1200 ? 5 : 1;
    case 69: return holiday ? 6 : md==1 || md==25 || payday ? 5 : 1;
    }
    static const int8_t preference[65] = {0,0,1,0,1,-1,-1,-1,2,-1,2,-1,-1,-1,2,-1,4,-1,-1,-1,4,-1,-1,-1,4,1,2,-1,-1,-1,4,-1,-1,1,-1,-1,-1,1,1,0,-1,2,-1,-1,2,2,2,4,-1,-1,0,-1,1,-1,4,-1,-1,3,3,3,3,3,0,3,-1};
    return id>=0 && id<65 && preference[id]==personality ? 1.5 : 1;
}
// One signature per personality. The four other gestures stay in rotation.
// IDs follow the immutable order of the 70 approved animation tracks.
static inline int cs_signature(const CsState* s) {
    static const int ids[5]={21,16,17,18,31}; // chest, stretch, pads, ears, wash
    return ids[s->personality%5];
}
static inline int cs_familiar(int id) { return id==23 ? 0 : id==20 ? 1 : -1; }
static inline int cs_keepsake(int id) { return id==60 ? 0 : id==63 ? 1 : id==64 ? 2 : -1; }
static inline int cs_reserved(const CsState* s,int id) {
    return id==cs_signature(s) || cs_familiar(id)>=0 || cs_keepsake(id)>=0;
}

// A calendar date only makes an action eligible. No catch-up queue, sign-in
// counter or timer. Cooldowns are rolled from actual starts, even after travel.
static inline int cs_routine(const CsState* s,int day,double habitRoll,double choice) {
    int daily=(s->signatureDay!=day);
    int familiar=-1, monthly=-1;
    if (s->familiarDay[0]!=day && s->familiarDay[1]!=day) {
        // Ties are random. If both are due, the older one gets first choice.
        int first=s->familiarDay[0]==s->familiarDay[1] ? (choice<.5 ? 0 : 1) :
                  (s->familiarDay[0]<s->familiarDay[1] ? 0 : 1);
        for (int k=0;k<2;++k) {
            int i=(first+k)%2;
            if (s->familiarDue[i]<=day) { familiar=i==0 ? 23 : 20; break; }
        }
    }
    if (day>=s->keepsakeDue) {
        static const int ids[3]={60,63,64};
        int candidate=-1;
        int first=choice<1.0/3 ? 0 : choice<2.0/3 ? 1 : 2;
        for (int k=0;k<3;++k) {
            int i=(first+k)%3;
            int shown=s->keepsakeDay[i];
            if (shown && day-shown<28) continue;
            if (candidate<0 || shown<s->keepsakeDay[candidate]) candidate=i;
        }
        if (candidate>=0) monthly=ids[candidate];
    }
    // Vary the order without letting a frequent gesture crowd out the day's signature.
    if (daily && (s->ordinaryToday || habitRoll<.68)) return cs_signature(s);
    if (monthly>=0 && (familiar<0 || habitRoll < (daily ? .84 : .48))) return monthly;
    if (familiar>=0) return familiar;
    if (daily && s->last[0]!=cs_signature(s)) return cs_signature(s);
    return -1;
}
static inline void cs_note_routine(CsState* s,int id,int day,double choice) {
    int f=cs_familiar(id), m=cs_keepsake(id);
    if (id==cs_signature(s)) s->signatureDay=day;
    if (f>=0) {
        s->familiarDay[f]=day;
        s->familiarDue[f]=day+(choice<.5 ? 2 : 3);
    }
    if (m>=0) {
        s->keepsakeDay[m]=day;
        s->keepsakeDue=day+(choice<1.0/3 ? 9 : choice<2.0/3 ? 10 : 11);
    }
    ++s->ordinaryToday;
    s->last[0]=(int8_t)id;
}
// Preserve a deferred evening-only card across a refill of the daytime set.
static inline int cs_pick(CsState* s,int pool,int weekday,int md,int mins,int payday,int holiday,double roll) {
    double weights[70]={0}, total=0;
    int i, last=-1;
    for (int pass=0;pass<2 && total<=0;++pass) {
        for (i=0;i<70;++i) {
            if (cs_pool(i)!=pool || (pool==0 && cs_reserved(s,i))) continue;
            double w=cs_weight(i,s->personality,weekday,md,mins,payday,holiday);
            if (!w) continue;
            if (pass) s->used[i]=0;
            if (!s->used[i]) {weights[i]=w; total+=w;}
        }
    }
    int prev=s->last[pool];
    if (prev>=0 && prev<70 && total>weights[prev]) {
        total-=weights[prev]; weights[prev]=0;
    }
    double target=total*roll;
    for (i=0;i<70;++i) if (weights[i]>0) {
        last=i; target-=weights[i];
        if (target<0) break;
    }
    if (last>=0) {
        s->last[pool]=(int8_t)last;
        s->used[last]=1;
    }
    return last;
}
// Account for exactly the starts that the pre-affinity scheduler would
// have allowed. Bonus draws never spend its slots or change its cooldown.
static inline void cs_note_baseline(CsState* s,int64_t now) {
    for (int j=4;j>0;--j) s->older[j]=s->older[j-1];
    s->older[0]=s->priorStart;
    s->priorStart=s->lastStart;
    s->lastStart=now;
    ++s->today;
}
static inline int cs_ordinary_ready(const CsState* s,int64_t now,int boost) {
    int gap=boost ? CS_AFFINITY_GAP : CS_GAP;
    if ((s->lastOrdinary && now-s->lastOrdinary<gap) ||
        (s->lastRare && now-s->lastRare<gap)) return 0;
    if (boost) return s->normalToday<CS_AFFINITY_LIMIT;
    // A boost may have expired at midnight. Respect actual displays as well
    // as the old baseline, including any rare within the previous eight hours.
    int recentRare=s->lastRare && now-s->lastRare<CS_WINDOW;
    int64_t oldest=s->actualOlder[5-recentRare];
    return s->normalToday+s->won<CS_LIMIT && (!oldest || now-oldest>=CS_WINDOW);
}

// The same four random inputs feed both ledgers. A rare result has priority.
// If an awake bonus used the single ordinary roll, deep sleep can only
// advance the original ledger; it cannot award another ordinary move.
static inline int cs_attempt(CsState* s,CsRound* round,int64_t now,int day,int weekday,int md,int mins,
                             int payday,int holiday,int sleeping,double chanceRoll,
                             double rareRoll,double choiceRoll,double habitRoll) {
    cs_day(s,day);
    if (day!=s->day || round->baselineStarted) return -1;
    int base=s->today<CS_LIMIT && (!s->lastStart || now-s->lastStart>=CS_GAP) &&
             (!s->older[4] || now-s->older[4]>=CS_WINDOW);
    if (base && !sleeping && !s->counted) {
        s->counted=1;
        if (!s->won && s->dry<13) ++s->dry;
    }
    // Keep the original 12% draw for hidden events. The increased ordinary
    // rates below must neither advance nor consume this independent ledger.
    if (base && chanceRoll<0.12) {
        round->baselineStarted=1;
        cs_note_baseline(s,now);
        if (!sleeping && (!s->lastRare || now-s->lastRare>=172800)) {
            int rare=rareRoll<cs_rare_probability(s);
            s->carry=0;
            if (rare) {
                int id=cs_pick(s,2,weekday,md,mins,payday,holiday,choiceRoll);
                s->lastRare=now;
                s->won=1;
                s->dry=0;
                return id;
            }
        }
    }
    int boost=cs_boosted(s);
    if (round->ordinaryTried || !cs_ordinary_ready(s,now,boost)) return -1;
    if (boost) round->ordinaryTried=1;
    if (chanceRoll>=cs_ordinary_chance(s,boost)) return -1;
    // A successful awake draw also consumes this rest's ordinary slot.
    // An unboosted miss still permits the existing deep-sleep attempt.
    round->ordinaryTried=1;
    int id=sleeping ? -1 : cs_routine(s,day,habitRoll,choiceRoll);
    if (id<0) id=cs_pick(s,sleeping ? 1 : 0,weekday,md,mins,payday,holiday,choiceRoll);
    if (id>=0) {
        if (!sleeping) cs_note_routine(s,id,day,choiceRoll);
        for (int j=5;j>0;--j) s->actualOlder[j]=s->actualOlder[j-1];
        s->actualOlder[0]=s->lastOrdinary;
        s->lastOrdinary=now;
        ++s->normalToday;
    }
    return id;
}
#endif
