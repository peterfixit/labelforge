#include "../wifi_payload.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
int main(){
 using wifi_qr::make;
 assert(make("Guest Wi-Fi","example123","WPA",false)=="WIFI:T:WPA;S:Guest Wi-Fi;P:example123;;");
 assert(make("Guest","ignored","nopass",false)=="WIFI:T:nopass;S:Guest;;");
 assert(make("Guest","ignored","nopass",true)=="WIFI:T:nopass;S:Guest;H:true;;");
 assert(make("Guest","example123","WPA",true)=="WIFI:T:WPA;S:Guest;P:example123;H:true;;");
 assert(make("A;B:C,D\"E\\F","p;: ,\"\\","WPA",false)==R"(WIFI:T:WPA;S:A\;B\:C\,D\"E\\F;P:p\;\: \,\"\\;;)");
 assert(make(u8"Café",u8"pässwörd","WPA",false)==u8"WIFI:T:WPA;S:Café;P:pässwörd;;");
 assert(make("Legacy","abcdef","WEP",false)=="WIFI:T:WEP;S:Legacy;P:abcdef;;");
 assert(make("Guest","example123","SAE",false)=="WIFI:T:SAE;S:Guest;P:example123;;");
 std::cout<<"8 Wi-Fi payload tests passed\n";
}
