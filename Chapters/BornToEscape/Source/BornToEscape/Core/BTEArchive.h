#pragma once
#include "BTEWorld.h"
// Bounded, explicitly little-endian archive. Never reads a parent-game slot.
namespace bte::archive {
using Bytes=std::vector<uint8_t>;
bool valid(const Snapshot& data);
// Flush substantive milestones before another gameplay frame. Smaller
// incidental changes still coalesce and flush on suspend or explicit save.
bool milestone(const Progress& committed,const Play& current);
Bytes encode(const Snapshot& data,uint64_t sequence);
bool decode(const Bytes& bytes,Snapshot& data,uint64_t& sequence);
struct Journal {
    int slot=-1;uint64_t sequence=0;
    bool read(const Bytes& a,const Bytes& b,Snapshot& result);
    bool commit(const Bytes& expected,const Bytes& disk);
    int next()const{return slot==0?1:0;}
};
}
