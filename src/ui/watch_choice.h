#pragma once
#include "face_navigation.h"
#include <Preferences.h>
namespace WatchChoice {
constexpr char key[]="watchFace";
inline int load(){
    Preferences storage;
    if(!storage.begin("sys",true))return FaceNavigation::dashboard;
    int id=storage.isKey(key)?storage.getInt(key,FaceNavigation::dashboard):FaceNavigation::dashboard;
    storage.end();
    return FaceNavigation::validated(id);
}
inline bool save(int id){
    Preferences storage;
    if(!storage.begin("sys",false))return false;
    id=FaceNavigation::validated(id);
    const bool unchanged=storage.isKey(key)&&storage.getInt(key)==id;
    const bool ok=unchanged || storage.putInt(key,id)==sizeof(int32_t);
    storage.end();
    return ok;
}
}
