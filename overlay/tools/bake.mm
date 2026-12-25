#include "type.mm"
#include <iostream>
#include <iomanip>
int main(){
  std::string msg;
  int p,weight,cap,halo;
  float track;
  while(std::cin>>p>>track>>weight>>cap>>halo){
    std::cin.get();std::getline(std::cin,msg);
    float pt=p;
    while(pt>9 && type::width(msg.c_str(),pt,track,weight)>cap)pt-=.5f;
    auto &m=type::get(msg.c_str(),pt,track,weight);
    putchar(m.w);putchar(m.h);
    fwrite(m.ink.data(),1,m.w*m.h,stdout);
    if(halo)fwrite(m.halo.data(),1,m.w*m.h,stdout);
  }
}
