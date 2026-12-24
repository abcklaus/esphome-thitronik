#include "../components/thitronik_rx/rx_core.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace thitronik_rx_core;
static void waveform(Receiver &r, const std::vector<bool>& bits, int jitter, uint64_t &t) {
  for (size_t i = 0; i < bits.size();) {
    size_t j = i + 1;
    while (j < bits.size() && bits[j] == bits[i]) ++j;
    unsigned d = unsigned(int(j-i)*833+jitter);
    t += d; r.feed_run(bits[i], d, t); i = j;
  }
}
static void add_symbol(std::vector<bool> &v, unsigned s, bool valid = true) {
  v.push_back(false);
  for (unsigned i=0; i<9; ++i) v.push_back((s>>i)&1);
  v.push_back(valid);
}
int main() {
  unsigned n = 0;
  for (unsigned s=0; s<512; ++s) {
    for (int j : {-416,-100,0,100,416}) {
      Receiver r; uint64_t t=0; std::vector<bool> v; add_symbol(v,s);
      waveform(r,v,j,t); assert(r.symbols == 1 && r.symbol_errors == 0 && !r.fresh(t)); ++n;
    }
    Receiver r; uint64_t t=0; std::vector<bool> v; add_symbol(v,s,false);
    waveform(r,v,0,t); assert(r.symbols == 0 && r.symbol_errors == 1); ++n;
  }
  // Synthetic receiver fixtures, not a physical recording or control message.
  for (int j : {-100,0,100}) {
    Receiver r; uint64_t t=0; std::vector<bool> v;
    for (unsigned i=0;i<51;++i) {
      unsigned b = (i==0?0x12:i==16?0x2c:i==17?0x23:i==18?0xff:i==19?2:0);
      add_symbol(v, b | (i?0x100:0));
    }
    waveform(r,v,j,t);
    assert(r.frames==1 && r.symbols==51 && r.fresh(t));
    assert(r.status.alarm && r.status.armed && r.status.locked && r.status.ignition && r.status.gas_alarm && r.status.door_open);
    assert(r.status.reason==255 && r.status.count()==2 && r.status.bat[0]==1 && r.status.stat[0]==0 && r.status.bat[1]==0 && r.status.stat[1]==1);
    assert(r.fresh(t+4999999) && !r.fresh(t+5000000));
    r.reset_stream(); assert(!r.fresh(t)); ++n;
  }
  // Reject malformed structural prefix; ignore sequences without marker.
  for (unsigned mode=0;mode<2;++mode) {
    Receiver r; uint64_t t=0; std::vector<bool> v;
    for (unsigned i=0;i<51;++i) add_symbol(v,(i==3?0xc0:0) | ((i || mode)?0x100:0));
    waveform(r,v,0,t); assert(r.frames==0 && !r.fresh(t));
    assert(r.rejected==(mode==0?1u:0u)); ++n;
  }
  // Check byte reconstruction for all values at the exempt position.
  for (unsigned b=0;b<256;++b) {
    Receiver r; uint64_t t=0; std::vector<bool> v;
    for (unsigned i=0;i<51;++i) add_symbol(v,(i==18?b:0) | (i?0x100:0));
    waveform(r,v,0,t); assert(r.frames==1 && r.status.reason==b); ++n;
  }
  // Check independence of the six candidate binary fields.
  for (unsigned f=0;f<6;++f) {
    Receiver r; uint64_t t=0; std::vector<bool> v;
    const unsigned idx[] = {16,16,16,17,17,17};
    const unsigned shift[] = {5,2,3,5,1,0};
    for (unsigned i=0;i<51;++i) add_symbol(v,(i==idx[f]?(1u<<shift[f]):0) | (i?0x100:0));
    waveform(r,v,0,t); assert(r.frames==1);
    bool values[] = {r.status.alarm,r.status.armed,r.status.locked,r.status.ignition,r.status.gas_alarm,r.status.door_open};
    for (unsigned k=0;k<6;++k) { assert(values[k]==(k==f)); }
    ++n;
  }
  std::cout << n << " synthetic test cases passed (pure RX core; no ESP32 hardware or ESPHome runtime)\n";
}
