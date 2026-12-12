#include <algorithm>
#include <chrono>
#include <fstream>
#include <future>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
enum class Op{And,Or,Xor,Not,Mux,Dff};
char logic(char c){return c=='z'?'x':c;}
char eval(Op op,char a,char b,char c){a=logic(a);b=logic(b);c=logic(c);switch(op){case Op::And:return a=='0'||b=='0'?'0':a=='1'&&b=='1'?'1':'x';case Op::Or:return a=='1'||b=='1'?'1':a=='0'&&b=='0'?'0':'x';case Op::Xor:return a=='x'||b=='x'?'x':a==b?'0':'1';case Op::Not:return a=='x'?'x':a=='1'?'0':'1';case Op::Mux:return c=='0'?a:c=='1'?b:a==b?a:'x';default:return a;}}
struct Gate{Op op;int a,b,c,out;};
struct Event{long long t;size_t seq;int id;char v;bool operator>(const Event& o)const{return t!=o.t?t>o.t:seq>o.seq;}};
struct Sim{
 vector<char> state;vector<Gate> gates;vector<vector<int>> levels,fanout;vector<int> dffs;vector<char> clock;vector<Event> history;priority_queue<Event,vector<Event>,greater<Event>> q;size_t seq=0;bool parallel=false;
 explicit Sim(int n):state(n,'x'){}
 void add(Gate g){for(int i:{g.a,g.b,g.c,g.out})if(i<0||i>=int(state.size()))throw runtime_error("bad signal");gates.push_back(g);}
 void compile(){levels.clear();dffs.clear();fanout.assign(state.size(),{});vector<int> driver(state.size(),-1),degree(gates.size());for(int i=0;i<int(gates.size());++i){auto g=gates[i];if(driver[g.out]!=-1)throw runtime_error("multiple drivers");driver[g.out]=i;if(g.op==Op::Dff)dffs.push_back(i);}
 for(int i=0;i<int(gates.size());++i){auto g=gates[i];if(g.op==Op::Dff)continue;vector<int> deps{g.a};if(g.op!=Op::Not)deps.push_back(g.b);if(g.op==Op::Mux)deps.push_back(g.c);sort(deps.begin(),deps.end());deps.erase(unique(deps.begin(),deps.end()),deps.end());for(int s:deps){fanout[s].push_back(i);if(driver[s]>=0&&gates[driver[s]].op!=Op::Dff)++degree[i];}}
 vector<int> ready;int done=0;for(int i=0;i<int(gates.size());++i)if(gates[i].op!=Op::Dff&&degree[i]==0)ready.push_back(i);while(!ready.empty()){levels.push_back(ready);vector<int> next;for(int i:ready){++done;for(int j:fanout[gates[i].out])if(--degree[j]==0)next.push_back(j);}ready=move(next);}if(done+int(dffs.size())!=int(gates.size()))throw runtime_error("combinational cycle");clock.assign(dffs.size(),'x');}
 void set(long long t,int id,char v){if(t<0||id<0||id>=int(state.size())||string("01xz").find(v)==string::npos)throw runtime_error("bad event");q.push({t,seq++,id,v});}
 void change(long long t,int id,char v){if(state[id]!=v){state[id]=v;history.push_back({t,seq++,id,v});}}
 void settle(long long t){for(auto& level:levels){vector<char> values(level.size());auto work=[&](size_t a,size_t b){for(size_t i=a;i<b;++i){auto g=gates[level[i]];values[i]=eval(g.op,state[g.a],state[g.b],state[g.c]);}};if(parallel&&level.size()>=64){vector<future<void>> jobs;for(size_t k=0;k<4;++k)jobs.push_back(async(launch::async,work,level.size()*k/4,level.size()*(k+1)/4));for(auto& j:jobs)j.get();}else work(0,level.size());for(size_t i=0;i<level.size();++i)change(t,gates[level[i]].out,values[i]);}}
 void run(){while(!q.empty()){auto t=q.top().t;while(!q.empty()&&q.top().t==t){auto e=q.top();q.pop();change(t,e.id,e.v);}settle(t);vector<pair<int,char>> updates;for(size_t i=0;i<dffs.size();++i){auto g=gates[dffs[i]];char c=state[g.b];if(clock[i]=='0'&&c=='1')updates.push_back({g.out,logic(state[g.a])});clock[i]=c;}for(auto u:updates)change(t,u.first,u.second);settle(t);}}
 void vcd(ostream& o)const{o<<"$timescale 1ns $end\n$scope module sim $end\n";for(size_t i=0;i<state.size();++i)o<<"$var wire 1 s"<<i<<" n"<<i<<" $end\n";o<<"$upscope $end\n$enddefinitions $end\n#0\n$dumpvars\n";for(size_t i=0;i<state.size();++i)o<<"xs"<<i<<"\n";o<<"$end\n";long long last=-1;for(auto e:history){if(e.t!=last){o<<"#"<<e.t<<"\n";last=e.t;}o<<e.v<<"s"<<e.id<<"\n";}}
};
Sim demo(bool p,int n){Sim s(n+2);s.parallel=p;for(int i=0;i<n;++i)s.add({Op::And,0,1,0,i+2});s.compile();for(int t=0;t<100;++t){s.set(t,0,t%2?'1':'0');s.set(t,1,'1');}s.run();return s;}
int test(){if(eval(Op::And,'0','z','x')!='0'||eval(Op::Or,'1','x','x')!='1'||eval(Op::Xor,'1','z','x')!='x'||eval(Op::Mux,'1','1','x')!='1')return 1;auto a=demo(false,128),b=demo(true,128);if(a.state!=b.state||a.history.size()!=b.history.size())return 2;for(size_t i=0;i<a.history.size();++i)if(a.history[i].t!=b.history[i].t||a.history[i].id!=b.history[i].id||a.history[i].v!=b.history[i].v)return 3;Sim s(4);s.add({Op::Dff,0,1,0,2});s.add({Op::Not,2,0,0,3});s.compile();s.set(0,0,'1');s.set(0,1,'0');s.set(1,1,'1');s.set(2,0,'0');s.run();if(s.state[2]!='1'||s.state[3]!='0')return 4;try{Sim c(2);c.add({Op::Not,0,0,0,1});c.add({Op::Not,1,0,0,0});c.compile();return 5;}catch(const runtime_error&){}return 0;}
int main(int argc,char**argv){string mode=argc>1?argv[1]:"";if(mode=="--test")return test();if(mode=="--benchmark"){cout<<"mode,gates,elapsed_us,transitions\n";for(bool p:{false,true}){auto a=chrono::steady_clock::now();auto s=demo(p,10000);cout<<(p?"parallel":"serial")<<",10000,"<<chrono::duration_cast<chrono::microseconds>(chrono::steady_clock::now()-a).count()<<","<<s.history.size()<<"\n";}return 0;}auto s=demo(true,128);ofstream f("simulation.vcd");s.vcd(f);return !f;}
