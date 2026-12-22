#include "test_client.h"

void queuePlayers() {
    for (int i = 0; i < 4; i++) {
        request(i, REQUEST_TEAM_JOIN);
        for (int j = 0; j <= i; j++) {
            auto s = receive(j);
            assert(s.count == i + 1 && s.seat == j);
            assert(std::count(s.target, s.target + 144, CELL_SHIP) == 0);
            if (i == 3)
                assert(std::count(s.home, s.home + 144, CELL_SHIP) == 17);
        }
    }
}

int main() {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(7200);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int i = 0; i < 4; i++) {
        sockets[i] = socket(AF_INET, SOCK_STREAM, 0);
        assert(connect(sockets[i], (sockaddr *)&address, sizeof(address)) == 0);
        request(i, REQUEST_SIGN_UP);
        receive(i, REQUEST_SIGN_UP);
        request(i, REQUEST_SIGN_IN);
        receive(i, REQUEST_SIGN_IN);
    }
    queuePlayers();
    request(1, REQUEST_TEAM_FIRE, 4);
    request(0, REQUEST_TEAM_FIRE, 144);
    int turn = 0, next[2] = {};
    while (true) {
        int team = turn % 2;
        int pos = next[team]++;
        assert(pos < 144);
        if (pos == 1)
            request(turn, REQUEST_TEAM_FIRE, 0); // already fired
        request(turn, REQUEST_TEAM_FIRE, pos);
        TeamState s[4];
        for (int j = 0; j < 4; j++)
            s[j] = receive(j);
        for (int j = 0; j < 4; j++) {
            assert(!memcmp(s[j].home, s[(j + 2) % 4].home, 144));
            assert(!memcmp(s[j].target, s[(j + 2) % 4].target, 144));
            assert(s[j].winner == s[0].winner);
        }
        int result = s[turn].target[pos];
        assert(result == CELL_HIT || result == CELL_MISS);
        int expected = result == CELL_HIT ? turn : (turn + 1) % 4;
        for (const auto &state : s)
            assert(state.turn == expected);
        if (s[0].winner >= 0) {
            assert(s[0].winner == team);
            assert(std::count(s[turn].target, s[turn].target + 144, CELL_HIT) == 17);
            break;
        }
        turn = expected;
    }
    queuePlayers();
    close(sockets[2]);
    for (int i : {0, 1, 3})
        assert(receive(i).winner == 1);
    puts("2v2 PASS");
}
