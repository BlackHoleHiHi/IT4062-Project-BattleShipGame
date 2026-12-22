// Run against a fresh server with an empty temporary database.
#include "utils.h"
#include <cassert>
#include <algorithm>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>
#include <cstdio>

int sockets[4];

void request(int i, RequestType type, int pos = 0) {
    Request q{};
    q.type = type;
    snprintf(q.user.username,255,"player%d",i);
    strcpy(q.user.password,"testpass");
    q.move.row = pos/12;
    q.move.col = pos%12;
    const char *bytes = reinterpret_cast<const char*>(&q);
    assert(send(sockets[i], bytes, 3, 0)==3);
    assert(send(sockets[i], bytes+3, sizeof(q)-3, 0)==sizeof(q)-3);
}

TeamState receive(int i, RequestType type=REQUEST_TEAM_JOIN) {
    int fd = sockets[i];
    while (true) {
        size_t size;
        assert(recv(fd,&size,sizeof(size),MSG_WAITALL)==sizeof(size));
        assert(size>=sizeof(size)+sizeof(Response) && size<100000);
        std::vector<char> payload(size-sizeof(size));
        assert(recv(fd,payload.data(),payload.size(),MSG_WAITALL)==ssize_t(payload.size()));
        Response r;
        memcpy(&r,payload.data(),sizeof(r));
        if (r.type!=type) continue;
        assert(r.status==STATUS_OK);
        TeamState s;
        if (type==REQUEST_TEAM_JOIN) {
            assert(payload.size()==sizeof(r)+sizeof(s));
            memcpy(&s,payload.data()+sizeof(r),sizeof(s));
        }
        return s;
    }
}

void queuePlayers() {
    for(int i=0;i<4;i++) {
        request(i,REQUEST_TEAM_JOIN);
        for(int j=0;j<=i;j++) {
            auto s=receive(j);
            assert(s.count==i+1 && s.seat==j);
            assert(std::count(s.target,s.target+144,CELL_SHIP)==0);
            if(i==3) assert(std::count(s.home,s.home+144,CELL_SHIP)==17);
        }
    }
}

int main() {
    sockaddr_in address{};
    address.sin_family=AF_INET;
    address.sin_port=htons(7200);
    address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    for(int i=0;i<4;i++) {
        sockets[i]=socket(AF_INET,SOCK_STREAM,0);
        assert(connect(sockets[i],(sockaddr*)&address,sizeof(address))==0);
        request(i,REQUEST_SIGN_UP);
        receive(i,REQUEST_SIGN_UP);
        request(i,REQUEST_SIGN_IN);
        receive(i,REQUEST_SIGN_IN);
    }
    queuePlayers();
    request(1,REQUEST_TEAM_FIRE,4);
    request(0,REQUEST_TEAM_FIRE,144);
    int turn = 0, next[2] = {};
    while (true) {
        int team = turn % 2;
        int pos = next[team]++;
        assert(pos < 144);
        if (pos == 1) request(turn, REQUEST_TEAM_FIRE, 0); // already fired
        request(turn, REQUEST_TEAM_FIRE, pos);
        TeamState s[4];
        for(int j=0;j<4;j++) s[j]=receive(j);
        for(int j=0;j<4;j++) {
            assert(!memcmp(s[j].home,s[(j+2)%4].home,144));
            assert(!memcmp(s[j].target,s[(j+2)%4].target,144));
            assert(s[j].winner==s[0].winner);
        }
        int result = s[turn].target[pos];
        assert(result == CELL_HIT || result == CELL_MISS);
        int expected = result == CELL_HIT ? turn : (turn+1)%4;
        for (const auto &state : s) assert(state.turn == expected);
        if(s[0].winner>=0) {
            assert(s[0].winner==team);
            assert(std::count(s[turn].target,s[turn].target+144,CELL_HIT)==17);
            break;
        }
        turn = expected;
    }
    queuePlayers();
    close(sockets[2]);
    for(int i : {0,1,3}) assert(receive(i).winner==1);
    puts("2v2 PASS");
}
