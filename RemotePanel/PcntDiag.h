#pragma once
// P4 hardware counters are independent of ISR timing and are diagnostic ONLY.
#include <driver/pulse_cnt.h>
#include <driver/gpio.h>
struct PcntDiag {
 pcnt_unit_handle_t unit=nullptr;pcnt_channel_handle_t chan[2]={nullptr,nullptr};bool enabled=false,ready=false;
 void release(){
  if(ready)pcnt_unit_stop(unit);
  if(enabled)pcnt_unit_disable(unit);
  for(unsigned i=0;i<2;i++)if(chan[i]){pcnt_del_channel(chan[i]);chan[i]=nullptr;}
  if(unit){pcnt_del_unit(unit);unit=nullptr;}enabled=ready=false;
 }
 bool init(int a,int b,bool direction){
  pcnt_unit_config_t u{};u.low_limit=-30000;u.high_limit=30000;
  if(pcnt_new_unit(&u,&unit)!=ESP_OK)return false;
  pcnt_glitch_filter_config_t f{};f.max_glitch_ns=1000;
  if(pcnt_unit_set_glitch_filter(unit,&f)!=ESP_OK){release();return false;}
  for(unsigned i=0;i<2;i++){
   pcnt_chan_config_t c{};c.edge_gpio_num=i?b:a;c.level_gpio_num=direction?(i?a:b):-1;
   if(pcnt_new_channel(unit,&c,&chan[i])!=ESP_OK){release();return false;}
   auto rising=direction?(i?PCNT_CHANNEL_EDGE_ACTION_INCREASE:PCNT_CHANNEL_EDGE_ACTION_DECREASE):PCNT_CHANNEL_EDGE_ACTION_INCREASE;
   auto falling=direction?(i?PCNT_CHANNEL_EDGE_ACTION_DECREASE:PCNT_CHANNEL_EDGE_ACTION_INCREASE):PCNT_CHANNEL_EDGE_ACTION_INCREASE;
   if(pcnt_channel_set_edge_action(chan[i],rising,falling)!=ESP_OK){release();return false;}
   if(direction&&pcnt_channel_set_level_action(chan[i],PCNT_CHANNEL_LEVEL_ACTION_KEEP,PCNT_CHANNEL_LEVEL_ACTION_INVERSE)!=ESP_OK){release();return false;}
  }
  if(pcnt_unit_enable(unit)!=ESP_OK){release();return false;}enabled=true;
  if(pcnt_unit_clear_count(unit)!=ESP_OK||pcnt_unit_start(unit)!=ESP_OK){release();return false;}
  ready=true;return true;
 }
 bool read(int& value){return ready&&pcnt_unit_get_count(unit,&value)==ESP_OK;}
};
