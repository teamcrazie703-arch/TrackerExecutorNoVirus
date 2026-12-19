#pragma once
#include <cstdint>

#define CommonHeader uint8_t marked; uint8_t tt; uint8_t memcat

template <typename T> struct vmval1 { T v; operator T() const { return v; } vmval1& operator=(T x){ v = x; return *this; } };
template <typename T> struct vmval2 { T v; operator T() const { return v; } vmval2& operator=(T x){ v = x; return *this; } };
template <typename T> struct vmval3 { T v; operator T() const { return v; } vmval3& operator=(T x){ v = x; return *this; } };
template <typename T> struct vmval4 { T v; operator T() const { return v; } vmval4& operator=(T x){ v = x; return *this; } };

struct TValue { uint64_t value; uint8_t tt; uint8_t pad[7]; };
struct LuaNode { TValue key; TValue val; LuaNode* next; };
struct Instruction { uint32_t val; };

struct LuaTable {
    CommonHeader;
    uint8_t safeenv, readonly, nodemask8, tmcache, lsizenode;
    int sizearray;
    union { int lastfree; int aboundary; };
    LuaTable* metatable;
    LuaNode* node;
    TValue* array;
    void* gclist;
};

struct TString {
    CommonHeader;
    char gap_0[1];
    uint16_t atomflag;
    int16_t atom;
    TString* next;
    vmval1<unsigned int> hash;
    unsigned int len;
    char data[1];
};

struct Proto {
    CommonHeader;
    uint8_t flags, is_vararg, numparams, nups, maxstacksize;
    char gap_0[0x10];
    Proto** p;
    vmval2<uint8_t*> lineinfo;
    uintptr_t exectarget;
    vmval2<int*> abslineinfo;
    char gap_1[0x8];
    vmval4<TString*> debugname;
    TValue* k;
    Instruction* code;
    char gap_2[0x10];
    vmval3<TString*> source;
    vmval2<uint64_t*> userdata;
    vmval1<void*> locvars;
    vmval4<uint8_t*> typeinfo;
    vmval1<TString**> upvalues;
    vmval4<uint8_t*> debuginsn;
    int sizetypeinfo, sizelocvars, linegaplog2, sizek, sizelineinfo;
    char gap_3[0x4];
    int sizecode, sizep, sizeupvalues;
    char gap_4[0x4];
    void* feedbackvec;
    void* execdata;
    uint32_t funid;
    uint8_t execflags;
    char gap_5[0x7];
    uint32_t execcount;
    char gap_6[0x4];
    const Instruction* codeentry;
    void* gclist;
    int bytecodeid;
    char gap_7[0x4];
    int linedefined;
    char gap_8[0x4];
    uint32_t feedbackvecsize;
    char gap_9[0x4];
    Proto* optimized;
    Proto* deoptimized;
    uint64_t cost;
    void* lazychunk;
};

struct Closure {
    CommonHeader;
    uint8_t isC, preload, stacksize, nupvalues;
    char gap_0[0x1];
    void* gclist;
    LuaTable* env;
    union {
        struct {
            void* f;
            vmval1<void*> cont;
            TString* debugname;
            TValue upvals[1];
        } c;
        struct {
            Proto* p;
            TValue uprefs[1];
        } l;
    };
};

struct CallInfo {
    Proto* p;
    void* func;
    void* top;
    void* base;
    union { const Instruction* savedpc; int errfunc; };
    int nresults;
    unsigned int flags;
};

struct stringtable {
    int size;
    uint32_t nuse;
    uint32_t saltadd;
    uint8_t hashshift;
    char gap_0[0x3];
    TString** hash;
    uint32_t saltmult;
};

struct global_State {
    size_t GCthreshold;
    size_t totalbytes;
    void* frealloc;
    void* ud;
    void* gray;
    void* weak;
    void* grayagain;
    int gcgoal, gcstepmul, gcstepsize;
    uint8_t currentwhite, gcdisabled, gcstate;
    char gap_0[1];
    stringtable strt;
    void* sweepgcopage;
    void* mainthread;
    void* allpages;
    void* freepages[40];
    void* uvhead;
    void* freegcopages[40];
    void* allgcopages;
    void* mt[13];
    void* tmname[21];
    void* ttname[13];
    void* cagealloc;
    void* allgcopages_cage;
    void* sweepgcopage_cage;
    void* freegcopages_cage[40];
    void* cageud;
    TValue pseudotemp;
    TValue registry;
    int registryfree;
    char gap_1[4];
    void* cb;
    uint64_t rngstate;
    void* errorjmp;
    uint64_t ptrenckey[4];
    void* ecb;
    char ecb_new_member[8];
    uint8_t ecbdata[0x200];
};

struct Udata {
    CommonHeader;
    uint8_t tag;
    int len;
    vmval1<LuaTable*> metatable;
    char data[1];
};

struct lua_State {
    CommonHeader;
    uint8_t status, activememcat;
    bool singlestep, isactive;
    char gap_0[1];
    void* gclist;
    void* userdata;
    unsigned short nCcalls, baseCcalls;
    int cachedslot;
    LuaTable* finalizers;
    char gap_1[4];
    int size_ci;
    TString* namecall;
    CallInfo* ci;
    void* stack_last;
    vmval3<int> stacksize;
    global_State* global;
    void* stack;
    void* base;
    void* top;
    CallInfo* end_ci;
    CallInfo* base_ci;
    LuaTable* gt;
    void* openupval;
};
