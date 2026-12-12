#include <iostream>
#include <vector>
#include <future>
#include <string>
char gate(char a,char b){if(a=='0'||b=='0')return '0';if(a=='1'&&b=='1')return '1';return 'x';}
int main(int argc,char**argv){std::vector<std::future<char>> jobs;for(char a:std::string("01xz"))for(char b:std::string("01xz"))jobs.push_back(std::async(std::launch::async,gate,a,b));std::string out;for(auto& j:jobs)out+=j.get();if(argc>1)return out!="000001xx0xxx0xxx";std::cout<<out<<"\n";}