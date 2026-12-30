#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

namespace panel {
enum class EnergyView { Summary, Battery, Cells };
inline EnergyView energy_view=EnergyView::Summary;
inline float spread_mv(float minimum,float maximum){
  if (!std::isfinite(minimum) || !std::isfinite(maximum) || minimum<=0 || maximum<minimum) return NAN;
  return std::round(maximum*1000.f)-std::round(minimum*1000.f);
}
inline int page=0, graph=0, head=0, samples=0;
inline float history[5][120]{};
inline bool dimmed=false, washing=false, wash_done=false, car=false, low=false;
inline bool car_ack=false;
inline uint32_t touched=0, low_since=0, last_command=0;
inline float brightness_target(float day,float night,bool dim){
  return (dim && night<day?night:day)/100.f;
}
inline bool online=false;
inline bool night_window(int now,int start,int end){
  return start<=end ? now>=start && now<end : now>=start || now<end;
}
inline bool elapsed(uint32_t now,uint32_t since,uint32_t delay){
  return delay && now-since>=delay;
}
enum class Clothing { Pending, With, Without, Unknown };
struct Scale {
  static constexpr std::size_t payload_size=17;
  static constexpr std::size_t company_bytes=2;
  static constexpr std::size_t manufacturer_bytes=company_bytes+payload_size;
  static constexpr std::size_t impedance_offset=12;
  std::string live_hex;
  uint32_t changed_bytes=0, pending_changes=0;
  bool byte_changed(std::size_t index) const {
    return index<manufacturer_bytes && (changed_bytes & (1u<<index));
  }
  std::string manufacturer_hex;
  unsigned hundredths=0;
  uint16_t impedance_code=0;
  uint32_t since=0;
  bool stable=false, dirty=false;
  bool published=false;
  Clothing clothing=Clothing::Pending;
  unsigned last_final=0;
  uint32_t last_packet=0;

  void update_hex(const uint8_t *p){
    // ESPHome strips company ID 0x0100. Restore its two bytes in BLE order.
    static constexpr char hex[]="0123456789ABCDEF";
    const bool first=live_hex.empty();
    if(first) {
      live_hex="0001";
      live_hex.resize(2*manufacturer_bytes);
    }
    for(std::size_t i=0;i<payload_size;++i){
      const auto index=i+company_bytes;
      const auto offset=2*index;
      const char high=hex[p[i]>>4], low=hex[p[i]&15];
      if(!first && (live_hex[offset]!=high || live_hex[offset+1]!=low))
        pending_changes|=1u<<index;
      live_hex[offset]=high;
      live_hex[offset+1]=low;
    }
  }
  void capture_final(const uint8_t *p){
    manufacturer_hex=live_hex;
    impedance_code=(uint16_t(p[impedance_offset]) << 8) | p[impedance_offset+1];
  }

  // IF_B7 manufacturer payload, without the 0x0100 company identifier.
  void receive(const uint8_t *p,std::size_t n,uint32_t now){
    if(n!=payload_size || p[0]!=2 || p[1]!=3 || p[2]!=0x11 || p[9]!=1) return;
    if(p[14]!=1 && p[14]!=0xA1) return;
    const unsigned weight=256u*p[10]+p[11];
    if(!weight || weight>30000) return;
    const bool final_value=p[14]==0xA1;
    // Keep the question tied to the displayed result, including after stepping off.
    if(stable) {
      if(final_value && weight==hundredths) {
        update_hex(p);
        last_packet=now;
        if(!published && !impedance_code && (p[impedance_offset] || p[impedance_offset+1])) {
          capture_final(p);
          dirty=true;
        }
      }
      return;
    }
    if(final_value && last_final==weight && !elapsed(now,last_packet,15000)){
      last_packet=now;
      return;
    }
    last_final=final_value?weight:0;
    update_hex(p);
    last_packet=now;
    dirty=dirty || hundredths!=weight || stable!=final_value;
    hundredths=weight;
    if(final_value) capture_final(p);
    stable=final_value;
    since=now;
  }
  bool pending() const { return stable && clothing==Clothing::Pending; }
  bool ready_to_publish(uint32_t now) const {
    return stable && !pending() && !published &&
           (impedance_code || elapsed(now,since,2000));
  }
  struct FatEstimate {
    float percent=NAN;
    const char *method="Unbekannt";
  };
  FatEstimate body_fat(float height_cm,int age,int male) const {
    if(!stable || !hundredths || height_cm<100 || height_cm>250 || age<18 || age>120 ||
       (male!=0 && male!=1)) return {};
    // Wu et al. (2015), foot-to-foot at 50 kHz. Assume the B7 field is in ohms.
    const float kg=hundredths/100.f;
    if(impedance_code) {
      const float lean_kg=13.055f+0.204f*kg+0.394f*height_cm*height_cm/impedance_code
                          -0.136f*age+8.125f*male;
      const float estimate=100.f*(kg-lean_kg)/kg;
      if(estimate>0 && estimate<100) return {estimate,"BIA"};
    }
    // Deurenberg et al. (1991), adult BMI equation.
    const float bmi=kg*10000.f/(height_cm*height_cm);
    const float estimate=1.2f*bmi+0.23f*age-10.8f*male-5.4f;
    if(estimate>0 && estimate<100) return {estimate,"BMI"};
    return {};
  }
  float impedance() const { return impedance_code?float(impedance_code):NAN; }
  bool expired(uint32_t now) const { return pending() && elapsed(now,since,30000); }
  const char *label() const {
    if(clothing==Clothing::With) return "Mit Kleidung";
    if(clothing==Clothing::Without) return "Ohne Kleidung";
    return "Unbekannt";
  }
  bool choose(Clothing choice,uint32_t now){
    if(!pending() || choice==Clothing::Pending) return false;
    clothing=choice;
    since=now;
    dirty=true;
    return true;
  }
  bool refresh(uint32_t now){
    if(hundredths && !pending() && elapsed(now,since,stable?3000:6000)){
      hundredths=0;
      manufacturer_hex.clear();
      live_hex.clear();
      changed_bytes=pending_changes=0;
      impedance_code=0;
      stable=dirty=false;
      published=false;
      clothing=Clothing::Pending;
      return true;
    }
    const bool changed=dirty || pending_changes;
    if(pending_changes) {
      changed_bytes=pending_changes;
      pending_changes=0;
    }
    dirty=false;
    return changed;
  }
};
inline Scale scale;
inline uint32_t lock_start=0, hold_start=0;
inline bool holding=false, pause_rotation=false;
inline int detail=-1, list_offset=0;
// Preserve existing HA select indices, including battery (6) and cells (7).
inline constexpr int tab_views[]={0,1,2,3,4,5,8};
inline constexpr int tab_count=7;
inline int tab_edge(int i){ return i*480/tab_count; }
inline int tab_at(int x){
  if(x>=0) for(int i=0;i<tab_count;i++) if(x<tab_edge(i+1)) return tab_views[i];
  return -1;
}
struct Button {
  int x,y,w,h;
  constexpr bool contains(int px,int py) const { return px>=x && px<x+w && py>=y && py<y+h; }
};
inline constexpr Button with_clothes{12,196,222,64}, without_clothes{246,196,222,64};
inline Clothing clothing_hit(int x,int y){
  if(with_clothes.contains(x,y)) return Clothing::With;
  if(without_clothes.contains(x,y)) return Clothing::Without;
  return Clothing::Pending;
}
inline Button cover_button(int row,int col){ return {192+96*col,42+59*row,90,53}; }
inline int cover_hit(int x,int y){
  for(int r=0;r<3;r++) for(int c=0;c<3;c++)
    if(cover_button(r,c).contains(x,y)) return r*3+c;
  return -1;
}
inline bool cover_ready(const std::string &s){
  return s=="open" || s=="closed" || s=="opening" || s=="closing";
}
inline int view_index(){
  if(page==6) return 8;
  if(page!=1 || energy_view==EnergyView::Summary) return page;
  return energy_view==EnergyView::Battery?6:7;
}
inline uint32_t page_since=0, last_touch=0;
inline bool has_touch=false;
inline void navigate(int index,uint32_t now){
  if(index<0 || index>8) return;
  detail=-1;
  list_offset=0;
  page=index==8?6:index<6?index:1;
  energy_view=index==6?EnergyView::Battery:index==7?EnergyView::Cells:EnergyView::Summary;
  page_since=now;
}
inline void idle_page(uint32_t now,bool rotate,uint32_t delay_ms,int home,
                      uint32_t cycle=15000,uint32_t pause=0){
  if(pause_rotation && now-last_touch>=pause) pause_rotation=false;
  if(rotate){
    if(!pause_rotation && elapsed(now,page_since,cycle)) navigate(tab_views[(page+1)%tab_count],now);
  } else if(delay_ms && now-page_since>=delay_ms && view_index()!=home) navigate(home,now);
}
inline bool ok_hit(int x,int y,int top,int height){
  return x>=350 && x<461 && y>=top && y<top+height;
}
struct Message {
  std::string body;
  int priority=0;
  uint32_t start=0, duration=0;
  bool active() const { return !body.empty(); }
  void show(const std::string &input,int level,int seconds,uint32_t now){
    body.clear();
    priority=level;
    start=now;
    duration=seconds>=1 && seconds<=86400?seconds*1000u:0;
    // Keep only glyphs in face0. Never split a UTF-8 character.
    const std::string extra="ÄÖÜäöüß°₂";
    for(size_t i=0,count=0;i<input.size() && count<80;count++){
      size_t first=i++;
      while(i<input.size() && (input[i]&0xc0)==0x80) ++i;
      auto ch=input.substr(first,i-first);
      char c=ch[0];
      if(ch.size()>1) body+=extra.find(ch)!=std::string::npos?ch:"?";
      else if(c=='\n' || c=='\r' || c=='\t') body+=' ';
      else if((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9')
              || std::string(" -+:,%./!?").find(c)!=std::string::npos) body+=c;
      else body+='?';
    }
    if(body.find_first_not_of(' ')==std::string::npos) body.clear();
  }
  void expire(uint32_t now){
    if(duration && now-start>=duration) body.clear();
  }
};
// One slot per severity. The two local alerts have their own identities.
inline Message messages[3];
inline constexpr int CAR=3, WASH=4;
inline bool custom(int i){ return i>=0 && i<3; }
inline const char *source_name(int i){
  switch(i){
    case 0: return "Information";
    case 1: return "Warnung";
    case 2: return "Alarm";
    case CAR: return "Autobatterie";
    case WASH: return "Waschmaschine";
    default: return "Keine";
  }
}
inline int highest_custom(){
  for(int i=2;i>=0;--i) if(messages[i].active()) return i;
  return -1;
}
inline int alert_mask(){
  return (messages[0].active()?1:0) | (messages[1].active()?2:0) |
         (messages[2].active()?4:0) | (car?8:0) | (wash_done?16:0);
}
inline int alert_at(int row){
  const int mask=alert_mask();
  for(int i:{2,CAR,1,WASH,0}) if((mask & (1<<i)) && row--==0) return i;
  return -1;
}
inline void normalize_list(){
  if(!custom(detail) || !messages[detail].active()) detail=-1;
  if(alert_at(list_offset)<0) list_offset=0;
}
inline int alert_hit(int x,int y){
  if(x<6 || x>=374 || y<42 || y>=216 || (y-42)%58>=54) return -1;
  return alert_at(list_offset+(y-42)/58);
}
inline std::string sources(){
  std::string result;
  for(int row=0; row<5; ++row){
    int i=alert_at(row);
    if(i<0) break;
    if(row) result+=", ";
    result+=source_name(i);
  }
  return result.empty()?"Keine":result;
}
inline bool controls_ready=false;
inline int drawn_view=-1;
inline int drawn_mask=-1;
inline std::string message_line(const Message &message,size_t &pos){
  const size_t start=pos;
  for(int n=0;n<16 && pos<message.body.size();++n){
    do { ++pos; } while(pos<message.body.size() && (message.body[pos]&0xc0)==0x80);
  }
  return message.body.substr(start,pos-start);
}
inline bool notice(){ return alert_mask()!=0; }
inline void check_car(float volts, uint32_t now){
  if (!std::isfinite(volts)) { low=false; return; }
  if (volts>=12.6f) { low=false; car_ack=false; return; }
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
