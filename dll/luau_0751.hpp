#pragma once
#include <cstdint>

#define CommonHeader uint8_t tt; uint8_t memcat; uint8_t marked

struct Proto {
  CommonHeader;
  uint8_t is_vararg, maxstacksize, nups, flags, numparams;
  void* execdata; uintptr_t exectarget; Proto** p;
  uint8_t* lineinfo; uint32_t execcount; int* abslineinfo; void* gclist;
  void* debugname; void* k; void* code; const void* codeentry;
  uint8_t execflags; void* source; void* userdata; void* locvars;
  uint8_t* typeinfo; void* upvalues; uint8_t* debuginsn;
  int sizetypeinfo, sizelocvars, linedefined, sizek, sizelineinfo;
  int bytecodeid, sizecode, sizep, sizeupvalues, linegaplog2;
  void* feedbackvec; uint32_t feedbackvecsize, funid;
  Proto* optimized; Proto* deoptimized; uint64_t cost; void* lazychunk;
};

struct lua_State {
  CommonHeader;
  uint8_t status, activememcat; bool singlestep, isactive;
  void* openupval; void* userdata; void* top; void* global;
  void* stack_last; void* base; void* stack; void* ci;
  int stacksize, size_ci; void* finalizers;
  unsigned short nCcalls, baseCcalls; int cachedslot;
  void* gclist; void* namecall; void* gt; void* end_ci; void* base_ci;
};

struct CallInfo {
  void* base; void* func; void* top; Proto* p;
  union { const void* savedpc; int errfunc; };
  int nresults; unsigned int flags;
};

struct Closure {
  CommonHeader;
  uint8_t stacksize, preload, isC, nupvalues;
  void* gclist; void* env;
  union {
    struct { void* debugname; void* cont; void* f; void* upvals[1]; } c;
    struct { Proto* p; void* uprefs[1]; } l;
  };
};

struct LuaTable {
  CommonHeader;
  uint8_t safeenv, lsizenode, nodemask8, readonly, tmcache;
  int sizearray; union { int lastfree; int aboundary; };
  LuaTable* metatable; void* gclist; void* node; void* array;
};

struct TString {
  CommonHeader;
  int16_t trap, atom; TString* next;
  unsigned int hash; unsigned int len; char data[1];
};

struct stringtable {
  int size; uint32_t saltmult; TString** hash; uint32_t nuse;
  uint8_t hashshift; uint32_t saltadd;
};

struct global_State {
  size_t GCthreshold; size_t totalbytes;
  uint8_t gcdisabled, gcstate, currentwhite;
  void* gray; void* weak; void* grayagain;
  void* frealloc; void* ud;
  stringtable strt;
};

struct Instruction { uint32_t val; };

struct TValue { uint64_t value; uint8_t tt; uint8_t pad[7]; };
struct LuaNode { TValue key; TValue val; LuaNode* next; };
