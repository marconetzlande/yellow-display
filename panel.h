#pragma once
#include <cmath>
#include <cstdint>

namespace panel {
enum class EnergyView { Summary, Battery, Cells };
inline EnergyView energy_view=EnergyView::Summary;
inline float car_volts(float raw){ return raw/100.f; }
inline float spread_mv(float minimum,float maximum){
  if (!std::isfinite(minimum) || !std::isfinite(maximum) || minimum<=0 || maximum<minimum) return NAN;
  return std::round(maximum*1000.f)-std::round(minimum*1000.f);
}
inline int page=0, graph=0, head=0, samples=0;
inline float history[5][120]{};
inline bool dimmed=false, washing=false, wash_done=false, car=false, low=false;
inline bool car_ack=false;
inline uint32_t touched=0, low_since=0, last_command=0;
inline float day_level=1;
inline bool online=false;
inline int notice(){ return (wash_done?1:0)+(car?1:0); }
inline void check_car(float raw, uint32_t now){
  if (!std::isfinite(raw)) { low=false; return; }
  if (raw>=1260) { low=false; car_ack=false; return; }
  if (!low) { low=true; low_since=now; }
  if (!car_ack && now-low_since>=300000) car=true;
}
inline void record(float solar,float usage,float battery,float soc,float spread=NAN){
  float values[]={solar,usage,battery,soc,spread};
  for(int i=0;i<5;i++) history[i][head]=online?values[i]:NAN;
  head=(head+1)%120;
  if(samples<120) ++samples;
}
}
