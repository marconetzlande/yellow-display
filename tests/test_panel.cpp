#include "../panel.h"
#include <cassert>
int main(){
  using namespace panel;
  assert(spread_mv(3.281f,3.283f)==2);
  assert(spread_mv(3.281f,3.281f)==0);
  assert(std::isnan(spread_mv(NAN,3.281f)));
  assert(std::isnan(spread_mv(3.284f,3.281f)));
  assert(std::fabs(car_volts(1449)-14.49f)<0.001f);
  assert(std::isnan(car_volts(NAN)));
  check_car(1259,1);
  check_car(1259,300000);
  assert(!car);
  check_car(1259,300001);
  assert(car);
  car=false;car_ack=low;
  check_car(1259,400000);
  assert(!car);
  check_car(1260,400001);
  check_car(1259,400002);
  check_car(NAN,590000);
  check_car(1259,700002);
  assert(!car);
  check_car(1259,1000002);
  assert(car);
  online=true;
  for(int n=0;n<125;n++) record(n,0,-n,60,n+1);
  assert(history[4][head]==6);
  assert(head==5 && samples==120 && history[0][head]==5 && history[2][4]==-124);
  online=false;
  record(2,2,2,2);
  assert(std::isnan(history[0][5]) && std::isnan(history[4][5]));
}
