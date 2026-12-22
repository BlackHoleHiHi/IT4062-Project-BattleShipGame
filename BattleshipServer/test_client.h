#pragma once
// Run against a fresh server with an empty temporary database.
#include "../common/protocol.h"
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
    if (type == REQUEST_READY) {
        // Five vertical ships in adjacent columns.
        for (int col = 0; col < 5; ++col)
            q.cShips[col] = col;
    }
    if (type == REQUEST_ACCEPT || type == REQUEST_CHALLENGE)
        snprintf(q.user2.username, 255, "player%d", 1 - i);
    snprintf(q.user.username, 255, "player%d", i);
    strcpy(q.user.password, "testpass");
    q.move.row = pos / 12;
    q.move.col = pos % 12;
    const char *bytes = reinterpret_cast<const char *>(&q);
    assert(send(sockets[i], bytes, 3, 0) == 3);
    assert(send(sockets[i], bytes + 3, sizeof(q) - 3, 0) == sizeof(q) - 3);
}

template <class T = TeamState> T receive(int i, RequestType type = REQUEST_TEAM_JOIN) {
    int fd = sockets[i];
    while (true) {
        size_t size;
        assert(recv(fd, &size, sizeof(size), MSG_WAITALL) == sizeof(size));
        assert(size >= sizeof(size) + sizeof(Response) && size < 100000);
        std::vector<char> payload(size - sizeof(size));
        assert(recv(fd, payload.data(), payload.size(), MSG_WAITALL) == ssize_t(payload.size()));
        Response r;
        memcpy(&r, payload.data(), sizeof(r));
        if (r.type != type)
            continue;
        assert(r.status == STATUS_OK);
        T s{};
        if (type == REQUEST_TEAM_JOIN || type == REQUEST_READY || type == REQUEST_SHOT) {
            assert(payload.size() == sizeof(r) + sizeof(s));
            memcpy(&s, payload.data() + sizeof(r), sizeof(s));
        }
        return s;
    }
}

void connectPlayers(int count) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(GAME_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int i = 0; i < count; i++) {
        sockets[i] = socket(AF_INET, SOCK_STREAM, 0);
        assert(connect(sockets[i], (sockaddr *)&address, sizeof(address)) == 0);
        request(i, REQUEST_SIGN_UP);
        receive(i, REQUEST_SIGN_UP);
        request(i, REQUEST_SIGN_IN);
        receive(i, REQUEST_SIGN_IN);
    }
}
