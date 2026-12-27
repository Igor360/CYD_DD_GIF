#include "../src/data/city_data.h"
#include <cassert>
#include <set>
#include <string>
int main(){
    assert(COUNTRIES_COUNT==12);
    assert(cityPage("Ukraine").regions);
    std::set<std::string> seen;
    for (int i=0;i<UA_REGION_COUNT;i++){
        uaRegion=i;
        auto p=cityPage("Ukraine");
        assert(!p.regions && p.count>0);
        for(int offset=0;offset<p.count;offset+=5)
            for(int j=offset;j<p.count && j<offset+5;j++){
                String city=p.label(j),tz;
                assert(seen.insert(city.c_str()).second);
                int g,d;
                assert(getTimezoneForCity("Ukraine",city,tz,g,d));
                assert(tz=="Europe/Kyiv" && g==7200 && d==3600);
                float lat=0,lon=0;
                assert(uaCoordinates(city,lat,lon));
                if(city=="Makariv"){
                    assert(String(uaRegions[i].name)=="Kyiv Oblast");
                    assert(lat==50.45735f && lon==29.81455f);
                }
                assert(lat>44 && lat<53 && lon>22 && lon<41);
            }
    }
    assert(seen.size()==466 && seen.count("Makariv") && seen.count("Kyiv") && seen.count("Sevastopol"));
    assert(cityPage("Poland").count==10 && cityPage("United States").count==15);
}
