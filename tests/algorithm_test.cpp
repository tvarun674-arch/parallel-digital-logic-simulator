#include <queue>
#include <vector>
#include <tuple>
#include <functional>
using Event=std::tuple<int,int,char>;
int main(){std::priority_queue<Event,std::vector<Event>,std::greater<Event>> q;q.emplace(10,0,'1');q.emplace(2,0,'0');q.emplace(5,1,'1');std::vector<char> state(2,'x');int last=0;while(!q.empty()){auto [t,id,v]=q.top();q.pop();if(t<last)return 1;last=t;state[id]=v;}return state!=std::vector<char>{'1','1'};}