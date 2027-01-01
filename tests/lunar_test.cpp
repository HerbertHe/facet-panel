#include "../facet_lunar.h"
#include <cassert>
#include <iostream>
int main(){
 assert(facet_lunar::get(2026,12,26)=="农历十一月十八");
 assert(facet_lunar::get(2026,12,9)=="农历十一月初一");
 assert(facet_lunar::get(2024,2,10)=="农历正月初一");
 assert(facet_lunar::get(2025,7,25)=="农历闰六月初一");
 assert(facet_lunar::get(2100,1,1).empty());
 std::cout<<"5 calendar cases passed\n";
}
