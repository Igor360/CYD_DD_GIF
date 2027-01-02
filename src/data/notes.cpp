#include "notes.h"
#include <Preferences.h>
#include <stddef.h>
static_assert(offsetof(Notes::Item,count)==640,"Old note layout changed");
namespace Notes {
bool changed=false;
uint32_t generation=0;
static Preferences store;
static bool ready(){
    static bool opened=false;
    if(!opened)opened=store.begin("clocknotes",false);
    return opened;
}
bool read(int slot,Item &item){
    if(slot<0 || slot>=capacity || !ready())return false;
    char key[]={'n',char('0'+slot),0};
    item={};
    if(!store.isKey(key))return true;
    const size_t n=store.getBytesLength(key);
    if(n!=640 && n!=sizeof item && (n<641 || n>641+sizeof item.icons || (n-641)%sizeof(Icon)))return false;
    return store.getBytes(key,&item,n)==n && item.text[120]==0 && item.count<=4 && (!item.count || n>=641+item.count*sizeof(Icon));
}
bool write(int slot,const Item &item){
    if(slot<0 || slot>=capacity || !ready())return false;
    char key[]={'n',char('0'+slot),0};
    const size_t n=item.count?641+item.count*sizeof(Icon):640;
    bool ok=item.version ? store.putBytes(key,&item,n)==n : store.remove(key);
    if(ok){changed=true;++generation;}
    return ok;
}
}
