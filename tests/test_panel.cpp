#include "../panel.h"
#include <cassert>
int main(){
  using namespace panel;
  assert(brightness_target(100,22,false)==1.f);
  assert(brightness_target(65,22,true)==0.22f);
  assert(brightness_target(65,22,false)==0.65f);
  assert(brightness_target(1,22,true)==0.01f);
  assert(night_window(22,22,7) && night_window(0,22,7));
  assert(!night_window(7,22,7) && !night_window(21,22,7));
  assert(night_window(12,10,14) && !night_window(14,10,14));
  assert(!night_window(0,0,0));
  assert(!elapsed(100,0,0) && elapsed(0,UINT32_MAX-9,10));
  pause_rotation=true;
  last_touch=100;
  navigate(2,100);
  idle_page(60099,true,0,0,5000,60000);
  assert(view_index()==2);
  idle_page(60100,true,0,0,5000,60000);
  assert(view_index()==3);
  assert(tab_at(-1)==-1 && tab_at(480)==-1);
  for(int i=0;i<tab_count;i++){
    assert(tab_at(tab_edge(i))==tab_views[i]);
    assert(tab_at(tab_edge(i+1)-1)==tab_views[i]);
  }
  for(int r=0;r<3;r++) for(int c=0;c<3;c++){
    int x=192+96*c, y=42+59*r;
    assert(cover_hit(x,y)==3*r+c && cover_hit(x+89,y+52)==3*r+c);
    assert(cover_hit(x-1,y)==-1 && cover_hit(x+90,y)==-1);
    assert(cover_hit(x,y-1)==-1 && cover_hit(x,y+53)==-1);
  }
  assert(cover_hit(479,217)==-1 && cover_hit(-1,-1)==-1);
  assert(cover_ready("opening") && cover_ready("closing"));
  assert(!cover_ready("unknown") && !cover_ready("unavailable"));
  navigate(8,100);
  assert(view_index()==8 && page==6);
  for(int i=0;i<8;i++){
    navigate(i,100);
    assert(view_index()==i && page>=0 && page<6);
  }
  navigate(-1,200);
  navigate(9,200);
  assert(view_index()==7 && page_since==100);
  idle_page(5000,false,0,0);
  assert(view_index()==7);
  idle_page(5099,false,5000,5);
  assert(view_index()==7);
  idle_page(5100,false,5000,5);
  assert(view_index()==5);
  idle_page(20099,true,1000,3);
  assert(view_index()==5);
  idle_page(20100,true,1000,3);
  assert(view_index()==8);
  idle_page(35100,true,1000,3);
  assert(view_index()==0);
  for(int y:{53,54,139,142}){
    assert(ok_hit(350,y,y,59) && ok_hit(460,y+58,y,59));
    assert(!ok_hit(349,y,y,59) && !ok_hit(461,y,y,59));
    assert(!ok_hit(350,y-1,y,59) && !ok_hit(350,y+59,y,59));
  }
  auto &message=messages[2];
  message.show("Öl 24 °C\nCO₂ 🙂",2,1,UINT32_MAX-499);
  assert(message.body=="Öl 24 °C CO₂ ?" && notice());
  message.expire(499);
  assert(message.active());
  message.expire(500);
  assert(!notice());
  message.show(std::string(79,'a')+"ß!",0,0,1);
  message.expire(UINT32_MAX);
  assert(message.body==std::string(79,'a')+"ß");
  size_t pos=0;
  std::string rendered;
  for(int row=0; row<5; ++row) rendered+=message_line(message,pos);
  assert(rendered==message.body && message_line(message,pos).empty());
  message.show("   ",1,0,0);
  assert(!notice());
  message.show("Alarm",2,3,100);
  messages[1].show("Warnung",1,0,100);
  messages[0].show("Info",0,0,100);
  wash_done=car=true;
  assert(highest_custom()==2 && alert_at(0)==2 && alert_at(1)==CAR);
  assert(alert_hit(6,42)==2 && alert_hit(373,95)==2);
  assert(alert_hit(374,42)==-1 && alert_hit(6,96)==-1);
  assert(alert_hit(5,42)==-1 && alert_hit(6,215)==-1);
  assert(alert_hit(6,158)==1 && alert_at(5)==-1);
  assert(sources()=="Alarm, Autobatterie, Warnung, Waschmaschine, Information");
  list_offset=3;
  assert(alert_hit(6,42)==WASH && alert_hit(373,153)==0);
  detail=2;
  message.expire(3100);
  normalize_list();
  assert(highest_custom()==1 && detail==-1 && list_offset==3);
  messages[1].body.clear();
  normalize_list();
  assert(list_offset==0 && alert_at(0)==CAR);
  messages[0].body.clear();
  wash_done=car=false;
  assert(sources()=="Keine" && highest_custom()==-1);
  assert(spread_mv(3.281f,3.283f)==2);
  assert(spread_mv(3.281f,3.281f)==0);
  assert(std::isnan(spread_mv(NAN,3.281f)));
  assert(std::isnan(spread_mv(3.284f,3.281f)));
  check_car(14.08f,0);
  assert(!low);
  check_car(12.59f,1);
  check_car(12.59f,300000);
  assert(!car);
  check_car(12.59f,300001);
  assert(car);
  car=false;car_ack=low;
  check_car(12.59f,400000);
  assert(!car);
  check_car(12.60f,400001);
  check_car(12.59f,400002);
  check_car(NAN,590000);
  check_car(12.59f,700002);
  assert(!car);
  check_car(12.59f,1000002);
  assert(car);
  online=true;
  for(int n=0;n<125;n++) record(n,0,-n,60,n+1);
  assert(history[4][head]==6);
  assert(head==5 && samples==120 && history[0][head]==5 && history[2][4]==-124);
  online=false;
  record(2,2,2,2);
  assert(std::isnan(history[0][5]) && std::isnan(history[4][5]));
}
