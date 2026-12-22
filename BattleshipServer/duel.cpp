#include "server.h"
#include "teams.h"
#include "database.h"
#include <algorithm>
#include <cerrno>
#include <iostream>
#include <random>
#include <string>
#include <sys/socket.h>
#include <sqlite3.h>
using namespace std;

using Board = CellType[BOARD_SIZE][BOARD_SIZE];

// Validate on a temporary board before updating the match and replay snapshot.
static bool placeShips(const Request &request, Board &board, Board &initial) {
    Board placed{};
    constexpr int lengths[] = {2, 3, 3, 4, 5};
    for (int i = 0; i < 5; ++i) {
        int row = request.rShips[i], col = request.cShips[i];
        bool horizontal = request.oriShips[i] != 0;
        for (int j = 0; j < lengths[i]; ++j) {
            if (row < 0 || col < 0 || row >= BOARD_SIZE || col >= BOARD_SIZE ||
                placed[row][col] != CELL_EMPTY)
                return false;
            placed[row][col] = CELL_SHIP;
            if (horizontal)
                ++col;
            else
                ++row;
        }
    }
    memcpy(board, placed, sizeof placed);
    memcpy(initial, placed, sizeof placed);
    return true;
}

void handleReady(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    response.user2 = request.user2;
    strcpy(response.message, "Ready!");

    size_t packageSize = sizeof(size_t) + sizeof(response);

    for (auto &match : matches) {
        if (match.player1 == request.user || match.player2 == request.user) {
            if (match.player1 == request.user && match.status1 == 1) {
                cout << clientFd << "> handleReady(): You are ready" << endl;
                response.status = Status::STATUS_ERROR;
                strcpy(response.message, "You are ready!");
                send(clientFd, &packageSize, sizeof(packageSize), 0);
                send(clientFd, &response, sizeof(response), 0);
                return;
            }

            if (match.player2 == request.user && match.status2 == 1) {
                cout << clientFd << "> handleReady(): You are ready" << endl;
                response.status = Status::STATUS_ERROR;
                strcpy(response.message, "You are ready!");
                send(clientFd, &packageSize, sizeof(packageSize), 0);
                send(clientFd, &response, sizeof(response), 0);
                return;
            }

            int opponentFd = -1;
            for (const auto &client : clients) {
                if (match.player1 == request.user &&
                    strcmp(client.second.username, match.player2.username) == 0) {
                    opponentFd = client.first;
                    break;
                }
                if (match.player2 == request.user &&
                    strcmp(client.second.username, match.player1.username) == 0) {
                    opponentFd = client.first;
                    break;
                }
            }

            if (opponentFd == -1) {
                cout << clientFd << "> handleReady(): User not found" << endl;
                response.status = Status::STATUS_ERROR;
                strcpy(response.message, "User not found!");
                send(clientFd, &packageSize, sizeof(packageSize), 0);
                send(clientFd, &response, sizeof(response), 0);
                return;
            }

            bool first = match.player1 == request.user;
            if (!placeShips(request, first ? match.board1 : match.board2,
                            first ? match.init1 : match.init2)) {
                response.status = STATUS_ERROR;
                strcpy(response.message, "Invalid ships!");
                send(clientFd, &packageSize, sizeof(packageSize), 0);
                send(clientFd, &response, sizeof(response), 0);
                return;
            }
            if (match.player1 == request.user) {
                match.status1 = 1;
            } else {
                match.status2 = 1;
            }

            if (match.status1 == 1 && match.status2 == 1) {
                random_device rd;
                mt19937 rng(rd());
                uniform_int_distribution<int> uni(1, 100);
                auto num = uni(rng);
                match.turn = num % 2;
            }

            packageSize += sizeof(match);

            send(opponentFd, &packageSize, sizeof(packageSize), 0);
            send(opponentFd, &response, sizeof(response), 0);
            send(opponentFd, &match, sizeof(match), 0);

            send(clientFd, &packageSize, sizeof(packageSize), 0);
            send(clientFd, &response, sizeof(response), 0);
            send(clientFd, &match, sizeof(match), 0);

            cout << clientFd << "> handleReady(): OK" << endl;
            return;
        }
    }

    cout << clientFd << "> handleReady(): Match not found" << endl;
    response.status = Status::STATUS_ERROR;
    strcpy(response.message, "Match not found!");
    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
}

void handleShot(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    response.user2 = request.user2;
    strcpy(response.message, "Shooted!");

    size_t packageSize = sizeof(size_t) + sizeof(response);

    int index = -1;
    for (auto &match : matches) {
        index++;
        if (match.player1 == request.user || match.player2 == request.user) {
            int opponentFd = -1;
            for (const auto &client : clients) {
                if (match.player1 == request.user &&
                    strcmp(client.second.username, match.player2.username) == 0) {
                    opponentFd = client.first;
                    break;
                }
                if (match.player2 == request.user &&
                    strcmp(client.second.username, match.player1.username) == 0) {
                    opponentFd = client.first;
                    break;
                }
            }

            if (opponentFd == -1) {
                cout << clientFd << "> handleShot(): User not found" << endl;
                response.status = Status::STATUS_ERROR;
                strcpy(response.message, "User not found!");
                send(clientFd, &packageSize, sizeof(packageSize), 0);
                send(clientFd, &response, sizeof(response), 0);
                return;
            }

            Move move = request.move;
            move.player = match.turn;

            bool validTurn = (match.turn == 0 && match.player1 == request.user) ||
                             (match.turn == 1 && match.player2 == request.user);
            bool validTarget =
                move.row >= 0 && move.row < BOARD_SIZE && move.col >= 0 && move.col < BOARD_SIZE;
            auto &target = match.turn == 0 ? match.board2 : match.board1;
            if (!validTurn || !validTarget ||
                (target[move.row][move.col] != CELL_EMPTY &&
                 target[move.row][move.col] != CELL_SHIP)) {
                response.status = STATUS_ERROR;
                strcpy(response.message, validTurn ? "Invalid move!" : "Invalid turn!");
                send(clientFd, &packageSize, sizeof(packageSize), 0);
                send(clientFd, &response, sizeof(response), 0);
                return;
            }
            auto &cell = target[move.row][move.col];
            cell = cell == CELL_SHIP ? CELL_HIT : CELL_MISS;
            move.type = cell;
            if (cell == CELL_MISS)
                match.turn = 1 - match.turn;
            packageSize += sizeof(move);

            send(opponentFd, &packageSize, sizeof(packageSize), 0);
            send(opponentFd, &response, sizeof(response), 0);
            send(opponentFd, &move, sizeof(move), 0);

            send(clientFd, &packageSize, sizeof(packageSize), 0);
            send(clientFd, &response, sizeof(response), 0);
            send(clientFd, &move, sizeof(move), 0);

            cout << clientFd << "> handleShot(): OK" << endl;

            moves[index].push_back(move);

            match.winner = checkGameOver(match);
            if (match.winner != -1) {
                sendGameOver(match.player1, match, 0);
                sendGameOver(match.player2, match, 1);

                if (insertMatch(match) == SQLITE_OK &&
                    insertMoves(match, moves[index]) == SQLITE_OK) {
                    cout << "> handleShot(): save match success" << endl;
                } else {
                    cout << "> handleShot(): save match failed" << endl;
                }

                matches.erase(matches.begin() + index);
                moves.erase(moves.begin() + index);
            }
            return;
        }
    }

    cout << clientFd << "> handleShot(): Match not found" << endl;
    response.status = Status::STATUS_ERROR;
    strcpy(response.message, "Match not found!");
    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
}

void handleSurrender(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.user = request.user;
    response.status = Status::STATUS_ERROR;
    strcpy(response.message, "Surrender failed!");

    size_t packageSize = sizeof(size_t) + sizeof(response);

    int index;
    for (index = 0; index < matches.size(); index++) {
        if (matches[index].player1 == request.user || matches[index].player2 == request.user) {
            break;
        }
    }
    if (index == matches.size()) {
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    Match match = matches[index];
    match.winner = request.user == match.player1 ? 1 : 0;

    User opponents = (request.user == match.player1 ? match.player2 : match.player1);
    int opponentsFd = -1;
    for (const auto &client : clients) {
        if (strcmp(client.second.username, opponents.username) == 0) {
            opponentsFd = client.first;
            break;
        }
    }
    if (opponentsFd == -1) {
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    response.status = Status::STATUS_OK;
    response.user2 = opponents;
    strcpy(response.message, "Surrender successful!");

    updateElo(match.player1, match, 0);
    updateElo(match.player2, match, 1);
    packageSize = packageSize + sizeof(match);

    send(opponentsFd, &packageSize, sizeof(packageSize), 0);
    send(opponentsFd, &response, sizeof(response), 0);
    send(opponentsFd, &match, sizeof(match), 0);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    send(clientFd, &match, sizeof(match), 0);

    cout << clientFd << "> handleSurrender(): OK" << endl;

    if (insertMatch(match) == SQLITE_OK && insertMoves(match, moves[index]) == SQLITE_OK) {
        cout << "> handleSurrender(): save match success" << endl;
    } else {
        cout << "> handleSurrender(): save match failed" << endl;
    }

    matches.erase(matches.begin() + index);
    moves.erase(moves.begin() + index);
}
