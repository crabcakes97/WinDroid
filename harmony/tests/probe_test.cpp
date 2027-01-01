#include "../native/capabilities.hpp"
#include <cassert>
#include <iostream>
int main(){auto s=cronch::capabilities();assert(s.find("Memory page bytes:")!=std::string::npos);assert(s.find("Windows guest: not started")!=std::string::npos);std::cout<<s<<'\n';}
