#include "../Gateway/EthernetConfig.h"
#include <cassert>
#include <iostream>
int main(){unsigned checks=0;
#define CHECK(x) do{++checks;assert(x);}while(0)
 CHECK(startEthernet(10));CHECK(!ethReady());
 CHECK(!pollEthernet(0));CHECK(!ethReady());CHECK(ETH.dhcpCalls==0);
 ETH.link=true;CHECK(!pollEthernet(15000));CHECK(ETH.dhcpCalls==1);CHECK(!ethReady());
 CHECK(!pollEthernet(24999));CHECK(!ethReady());CHECK(ETH.staticCalls==0);
 CHECK(pollEthernet(25000));CHECK(ethReady());CHECK(ETH.localIP()==IPAddress(192,168,77,10));CHECK(ETH.staticCalls==1);CHECK(std::string(ethMode())=="Fallback");
 CHECK(!pollEthernet(90000));CHECK(ETH.dhcpCalls==1);CHECK(ETH.staticCalls==1);
 ETH.link=false;CHECK(pollEthernet(90001));CHECK(!ethReady());
 ETH.link=true;CHECK(!pollEthernet(91000));CHECK(!ethReady());CHECK(ETH.dhcpCalls==2);
 ETH.offer(IPAddress(192,168,1,20));CHECK(pollEthernet(92000));CHECK(ethReady());CHECK(std::string(ethMode())=="DHCP");CHECK(!pollEthernet(110000));CHECK(ETH.staticCalls==1);
 ETH.offer(IPAddress(192,168,1,21));CHECK(pollEthernet(110001));CHECK(ethReady());
 ETH.lease=false;CHECK(pollEthernet(110002));CHECK(!ethReady());CHECK(!pollEthernet(120001));CHECK(pollEthernet(120002));CHECK(ETH.staticCalls==2);CHECK(ethReady());
 ETH.link=false;CHECK(pollEthernet(120003));ETH.link=true;CHECK(!pollEthernet(0xfffffff0u));CHECK(!pollEthernet(0x26ffu));CHECK(pollEthernet(0x2700u));CHECK(ethReady());
 ETH.link=false;CHECK(pollEthernet(20000));ETH.link=true;ETH.fail=true;CHECK(!pollEthernet(21000));CHECK(!ethReady());CHECK(std::string(ethMode())=="Konfigurationsfehler");ETH.fail=false;CHECK(!pollEthernet(22000));ETH.offer(IPAddress(192,168,4,100));CHECK(pollEthernet(22001));CHECK(ethReady());CHECK(ETH.localIP()==IPAddress(192,168,77,10));
 using namespace netpolicy;
 uint32_t ip=uint32_t(IPAddress(10,1,2,3)),mask=uint32_t(IPAddress(255,255,255,0));
 CHECK(peerOnLan(ip,mask,uint32_t(IPAddress(10,1,2,4))));CHECK(!peerOnLan(ip,mask,ip));CHECK(!peerOnLan(ip,mask,uint32_t(IPAddress(10,1,3,4))));CHECK(!peerOnLan(ip,mask,ip&mask));CHECK(!peerOnLan(ip,mask,ip|~mask));CHECK(!peerOnLan(ip,0,ip+1));
 CHECK(overlaps(uint32_t(IPAddress(192,168,0,2)),uint32_t(IPAddress(255,255,0,0)),uint32_t(IPAddress(192,168,4,0)),mask));
 CHECK(!overlaps(ip,mask,uint32_t(IPAddress(192,168,4,0)),mask));
 std::cout<<checks<<" DHCP / subnet checks passed (mock ETH)\n";
}
