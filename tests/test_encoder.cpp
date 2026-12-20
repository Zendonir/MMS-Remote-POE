#include "../RemotePanel/EncoderLogic.h"
#include <cassert>
#include <iostream>
using namespace panel;
int main(){unsigned checks=0;
#define CHECK(x) do{++checks;assert(x);}while(0)
 for(unsigned start=0;start<4;start++){const uint8_t cw[]={0,1,3,2};Encoder e;e.begin(cw[start]);int n=0;for(int j=1;j<=4;j++)n+=e.sample(cw[(start+j)%4]);CHECK(n==1);n=0;for(int j=1;j<=4;j++)n+=e.sample(cw[(start+4-j)%4]);CHECK(n==-1);}
 Encoder e;e.begin(3);CHECK(e.sample(2)==0);CHECK(e.sample(3)==0);CHECK(e.sample(2)==0);CHECK(e.sample(0)==0);CHECK(e.sample(1)==0);CHECK(e.sample(3)==1);CHECK(e.sample(0)==0);CHECK(e.accum==0);
 CHECK(adjust(0,-1,10,false)==0);CHECK(adjust(999,1,10,false)==1000);CHECK(adjust(500,3,10,false)==530);CHECK(adjust(500,3,10,true)==470);CHECK(adjust(500,INT32_MIN,100,true)==1000);CHECK(adjust(500,INT32_MAX,100,true)==0);
 Encoder half;half.begin(0);CHECK(half.sample(1,2)==0);CHECK(half.sample(3,2)==1);CHECK(half.sample(2,2)==0);CHECK(half.sample(0,2)==1);CHECK(half.sample(1,2)==0);CHECK(half.sample(0,2)==0);
 CHECK(adjustUseful(0,1,1,false,18)==18);CHECK(adjustUseful(0,1,10,false,126)==126);CHECK(adjustUseful(0,2,10,false,126)==136);CHECK(adjustUseful(126,-1,1,false,126)==0);CHECK(adjustUseful(140,-1,10,false,126)==130);CHECK(adjustUseful(0,-1,10,true,126)==126);CHECK(adjustUseful(999,2,10,false,126)==1000);CHECK(adjustUseful(5,0,10,false,18)==5);
 Capture c;c.begin(3);for(int i=0;i<10;i++){c.sample(1,2);c.sample(3,2);}CHECK(c.a==20&&c.b==0&&c.edges==20&&c.steps==0&&c.drain()==0);
 c.begin(3);for(uint8_t ab:{uint8_t(2),uint8_t(0),uint8_t(1),uint8_t(3)})c.sample(ab,2);CHECK(c.a==2&&c.b==2&&c.steps==2&&c.invalid==0&&c.drain()==2);CHECK(c.drain()==0);
 for(uint8_t ab:{uint8_t(1),uint8_t(0),uint8_t(2),uint8_t(3)})c.sample(ab,2);CHECK(c.steps==4&&c.drain()==-2);
 c.sample(0,2);CHECK(c.invalid==1&&c.drain()==0);c.sample(0,2);CHECK(c.edges==9);
 std::cout<<checks<<" encoder checks passed\n";
}
