#include "server.h"
#include "teams.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <list>
#include <random>
#include <string>
#include <sys/socket.h>
using namespace std;

// Seats alternate between teams. Only the server holds both fleets.
using Fleet = array<char, BOARD_SIZE * BOARD_SIZE>;

static Fleet createFleet() {
    static mt19937 rng(random_device{}());
    Fleet board{};
    for (int length : {5, 4, 3, 3, 2}) {
        while (true) {
            int start = rng() % board.size();
            int step = rng() % 2 ? BOARD_SIZE : 1;
            if ((step == 1 ? start % BOARD_SIZE : start / BOARD_SIZE) + length > BOARD_SIZE)
                continue;
            int i = 0;
            while (i < length && !board[start + i * step])
                ++i;
            if (i != length)
                continue;
            for (i = 0; i < length; ++i)
                board[start + i * step] = CELL_SHIP;
            break;
        }
    }
    return board;
}

struct TeamRoom {
    vector<int> seats;
    Fleet boards[2]{createFleet(), createFleet()};
    int turn = 0;

    int seat(int fd) const { return find(seats.begin(), seats.end(), fd) - seats.begin(); }

    void publish(int winner = -1) const {
        TeamState state;
        state.count = seats.size();
        state.turn = turn;
        state.winner = winner;
        for (int i = 0; i < state.count; ++i)
            snprintf(state.names[i], 255, "%.254s", clients.at(seats[i]).username);
        Response response;
        response.type = REQUEST_TEAM_JOIN;
        size_t size = sizeof(size_t) + sizeof(response) + sizeof(state);
        for (int i = 0; i < state.count; ++i) {
            state.seat = i;
            if (state.count == 4) {
                copy(boards[i % 2].begin(), boards[i % 2].end(), state.home);
                const auto &enemy = boards[1 - i % 2];
                replace_copy(enemy.begin(), enemy.end(), state.target, CELL_SHIP, CELL_EMPTY);
            }
            char packet[sizeof(size_t) + sizeof(response) + sizeof(state)];
            memcpy(packet, &size, sizeof(size));
            memcpy(packet + sizeof(size), &response, sizeof(response));
            memcpy(packet + sizeof(size) + sizeof(response), &state, sizeof(state));
            size_t offset = 0;
            while (offset < size) {
                ssize_t n = send(seats[i], packet + offset, size - offset, MSG_NOSIGNAL);
                if (n < 0 && errno == EINTR)
                    continue;
                if (n <= 0)
                    break;
                offset += n;
            }
        }
    }
};

static list<TeamRoom> rooms;

static auto roomFor(int fd) -> list<TeamRoom>::iterator {
    return find_if(rooms.begin(), rooms.end(),
                   [fd](const TeamRoom &r) { return r.seat(fd) < int(r.seats.size()); });
}

bool inTeam(int fd) { return roomFor(fd) != rooms.end(); }

void joinTeam(int fd) {
    if (!clients.count(fd) || !clients.at(fd).username[0] || inTeam(fd))
        return;
    for (const auto &m : matches)
        if (m.player1 == clients.at(fd) || m.player2 == clients.at(fd)) {
            TeamRoom rejected;
            rejected.seats.push_back(fd);
            rejected.publish(2);
            return;
        }
    waitings.erase(fd);
    if (rooms.empty() || rooms.back().seats.size() == 4)
        rooms.emplace_back();
    rooms.back().seats.push_back(fd);
    rooms.back().publish();
}

void leaveTeam(int fd) {
    auto room = roomFor(fd);
    if (room == rooms.end())
        return;
    int seat = room->seat(fd);
    if (room->seats.size() == 4) {
        room->publish(1 - seat % 2);
        rooms.erase(room);
    } else {
        room->seats.erase(room->seats.begin() + seat);
        if (room->seats.empty())
            rooms.erase(room);
        else
            room->publish();
    }
}

void fireTeam(int fd, const Move &move) {
    auto room = roomFor(fd);
    if (room == rooms.end() || room->seats.size() != 4 || room->seats[room->turn] != fd ||
        move.row < 0 || move.row >= BOARD_SIZE || move.col < 0 || move.col >= BOARD_SIZE)
        return;
    int team = room->turn % 2;
    auto &enemy = room->boards[1 - team];
    char &cell = enemy[move.row * BOARD_SIZE + move.col];
    if (cell == CELL_HIT || cell == CELL_MISS)
        return;
    cell = cell == CELL_SHIP ? CELL_HIT : CELL_MISS;
    if (find(enemy.begin(), enemy.end(), CELL_SHIP) == enemy.end()) {
        room->publish(team);
        rooms.erase(room);
    } else {
        if (cell == CELL_MISS)
            room->turn = (room->turn + 1) % 4;
        room->publish();
    }
}
