#include "../Gateway/UploadLedger.h"
#include <cassert>
#include <iostream>
#include <vector>
int main(){UploadLedger u;const uint8_t ref[]={'1','2','3','4','5','6','7','8','9'};assert(!u.accepts(1,1,9));assert(!u.accepts(0,0,9));assert(!u.accepts(0,10,9));assert(u.accepts(0,4,9));u.append(ref,4);assert(!u.accepts(0,4,9));assert(!u.accepts(5,4,9));assert(!u.complete(9,0xcbf43926UL));assert(u.accepts(4,5,9));u.append(ref+4,5);assert(u.complete(9,0xcbf43926UL));assert(!u.complete(9,0));assert(!u.accepts(9,1,9));u.reset();assert(u.count==0);std::vector<uint8_t> v(28672);for(size_t i=0;i<v.size();i++)v[i]=uint8_t(i*13);UploadLedger full;full.append(v.data(),v.size());for(size_t block:{1,16,1024,4096}){u.reset();for(size_t p=0;p<v.size();){size_t n=std::min(block,v.size()-p);assert(u.accepts(p,n,v.size()));u.append(v.data()+p,n);p+=n;}assert(u.complete(v.size(),full.value()));}std::cout<<"Upload ledger: offset, length, CRC, chunk boundaries passed\n";}
