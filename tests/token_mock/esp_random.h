#pragma once
// Deterministic input for host tests only.
inline void esp_fill_random(unsigned char *out,size_t n){
    static unsigned char next=0;
    while(n--)*out++=next++;
}
