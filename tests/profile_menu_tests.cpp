#include "../src/profile_menu_model.hpp"
#include <cassert>
#include <iostream>
using namespace keyflow;
int main() {
    std::vector<ProfileMenuRow> empty;
    assert(nextProfileRow(empty,-1,1)==-1);
    assert(findProfileInitial(empty,-1,L'A')==-1);
    std::vector<ProfileMenuRow> rows={{L"",0,false,false,true},{L"Alpha",1},{L"",0,false,false,true},{L"Amber",2},{L"Beta",3},{L"",0,false,false,true}};
    assert(nextProfileRow(rows,-1,1)==1);
    assert(nextProfileRow(rows,-1,-1)==4);
    assert(nextProfileRow(rows,1,1)==3);
    assert(nextProfileRow(rows,1,-1)==4);
    assert(nextProfileRow(rows,4,1)==1);
    assert(findProfileInitial(rows,-1,L'a')==1);
    assert(findProfileInitial(rows,1,L'A')==3);
    assert(findProfileInitial(rows,3,L'a')==1);
    assert(findProfileInitial(rows,1,L'b')==4);
    assert(findProfileInitial(rows,1,L'Z')==-1);
    std::vector<ProfileMenuRow> separators(10); for(auto& row:separators) row.separator=true;
    assert(nextProfileRow(separators,0,1)==-1);
    rows.clear();
    for(unsigned i=0;i<100;++i) { ProfileMenuRow row; row.label=L"Profile "+std::to_wstring(i); row.command=100+i; rows.push_back(row); }
    int selected=-1;
    for(int i=0;i<100;++i) { selected=nextProfileRow(rows,selected,1); assert(rows[selected].command==static_cast<unsigned>(100+i)); }
    assert(nextProfileRow(rows,selected,1)==0);
    assert(nextProfileRow(rows,0,-1)==99);
    std::cout<<"PASS profile menu navigation: separators, initial search, wrapping, 100 profiles\n";
}
