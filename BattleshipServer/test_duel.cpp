#include "test_client.h"

int main() {
    connectPlayers(2);
    request(0, REQUEST_CHALLENGE);
    receive(1, REQUEST_CHALLENGE);
    request(1, REQUEST_ACCEPT);
    receive(0, REQUEST_ACCEPT);
    Match match;
    for (int player = 0; player < 2; ++player) {
        request(player, REQUEST_READY);
        for (int client = 0; client < 2; ++client)
            match = receive<Match>(client, REQUEST_READY);
    }
    // The server chooses the first shooter at random.
    int shooter = match.turn;
    for (int round = 0; round < 2; ++round) {
        const User &user = shooter == 0 ? match.player1 : match.player2;
        int socketIndex = strcmp(user.username, "player0") == 0 ? 0 : 1;
        for (int pos : {0, 1, BOARD_SIZE * BOARD_SIZE - 1}) {
            request(socketIndex, REQUEST_SHOT, pos);
            for (int client = 0; client < 2; ++client) {
                auto move = receive<Move>(client, REQUEST_SHOT);
                assert(move.player == shooter);
                assert(move.type == (pos < 2 ? CELL_HIT : CELL_MISS));
            }
        }
        shooter = 1 - shooter;
    }
    puts("1v1 PASS");
}
