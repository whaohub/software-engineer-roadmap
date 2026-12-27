#include "mini_pipeline/chunk_pool.hpp"
#include <iostream>

using namespace mp;
int main(){
  ChunkPool pool(256,2);
  
  auto sharechunka = pool.acquire();
  auto sharechunkb = pool.acquire();
  auto shareacopy = sharechunka;
  auto c = pool.acquire(); 
  if(!c){
    std::cout<<"failed to acquire chunk c\n";
  }
  std::cout<<"in use: "<<pool.stats().in_use<<"\n";
    
  sharechunka.reset();
  std::cout<<"in use after reset: "<<pool.stats().in_use<<"\n";
  sharechunka = pool.acquire();
  if(!sharechunka){
    std::cout<<"failed to reacquire chunk a\n";
  }
  std::cout<<"a copy use count after reacquire: "<<shareacopy.use_count()<<"\n";
  shareacopy.reset();
  std::cout<<"in use after release: "<<pool.stats().in_use<<" a copy use count: "<<shareacopy.use_count()<<"\n";


  return 0;
}