#pragma once
namespace SettingsLayout {
struct Box {
    int x,y,w,h;
    constexpr bool hit(int a,int b) const {return a>=x&&a<x+w&&b>=y&&b<y+h;}
};
constexpr Box back{6,5,68,34},help{246,5,68,34};
constexpr int menuPages=5, menuRows=3;
extern int menuPage;
constexpr Box previousPage{78,5,38,34},nextPage{204,5,38,34};
constexpr int notesId=13;
constexpr int items[menuPages][menuRows]={{0,1,8},{notesId,2,3},{4,6,7},{9,5,10},{11,12,-1}};
constexpr Box menuRow(int row){
    return Box{6,48+63*row,308,56};
}
inline int menuItem(int page,int x,int y){
    for(int row=0;row<menuRows;row++)
        if(items[page][row]>=0 && menuRow(row).hit(x,y))return items[page][row];
    return -1;
}
constexpr int configId(int i){return i<2?i+5:i+7;}
constexpr Box faceTile(int i){return {6+157*(i%2),46+48*(i/2),151,43};}
constexpr Box unit(int i){return {6+(i/2)*104+(i%2)*51,89,48,33};}
constexpr Box coords{226,128,87,33};
constexpr Box mode(int i){return {6+i*157,48,151,36};}
constexpr Box zone(int i){return {110+48*i,146,43,38};}
constexpr Box dst{206,146,107,38},action{6,194,308,40};
constexpr Box installMode(int i){return {6+157*i,147,151,37};}
constexpr Box theme(int i){return {6+78*(i%4),42+32*(i/4),74,29};}
constexpr Box swatch(int i){return {6+78*(i%4),43+48*(i/4),74,44};}
constexpr Box slider{92,105,177,26};
constexpr Box toggle(int i){return {6+104*i,132,100,29};}
constexpr Box adjust(int row,int minus){return {6+104*row+(minus?0:53),195,47,39};}
}
