#include "server.h"
#include "teams.h"
#include "database.h"
#include <algorithm>
#include <cerrno>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <sqlite3.h>
using namespace std;

void removeMatch(const User &user) {
    for (int i = 0; i < matches.size(); i++) {
        if (matches[i].player1 == user || matches[i].player2 == user) {
            matches.erase(matches.begin() + i);
            moves.erase(moves.begin() + i);
            i--;
        }
    }
}

int checkGameOver(const Match &match) {
    int count1 = 0;
    int count2 = 0;
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (match.board1[r][c] == CELL_SHIP) {
                count1++;
            }
            if (match.board2[r][c] == CELL_SHIP) {
                count2++;
            }
        }
    }

    if (count1 == 0) {
        return 1;
    }

    if (count2 == 0) {
        return 0;
    }

    return -1;
}

void updateElo(User user, Match &match, int winner) {
    for (auto &client : clients) {
        if (strcmp(user.username, client.second.username) == 0) {
            if (match.winner == winner)
                client.second.elo += 10;
            else if (client.second.elo != 0) {
                client.second.elo -= 10;
            } else if (client.second.elo == 0) {
                if (winner == 0)
                    match.point1 = 0;
                else
                    match.point2 = 0;
            }
            if (updateUser(client.second) == SQLITE_OK) {
                cout << "> sendQuit(): update user success" << endl;
            } else {
                cout << "> sendQuit(): update user failed" << endl;
            }
            break;
        }
    }
}

void sendGameOver(User user, Match &match, int winner) {
    Response response;
    response.type = REQUEST_GAME_OVER;
    response.status = Status::STATUS_OK;
    strcpy(response.message, "Game over!");

    int clientFd = -1;
    for (const auto &client : clients) {
        if (strcmp(client.second.username, user.username) == 0) {
            clientFd = client.first;
            break;
        }
    }
    if (clientFd == -1) {
        return;
    }

    updateElo(user, match, winner);
    size_t packageSize = sizeof(size_t) + sizeof(response) + sizeof(match);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    send(clientFd, &match, sizeof(match), 0);

    cout << clientFd << "> sendGameOver(): OK" << endl;
}

void sendQuit(User user) {
    int index;
    for (index = 0; index < matches.size(); index++) {
        if (matches[index].player1 == user || matches[index].player2 == user) {
            break;
        }
    }
    if (index == matches.size()) {
        return;
    }

    Match match = matches[index];
    match.winner = user == match.player1 ? 1 : 0;

    Response response;
    response.type = REQUEST_QUIT;
    response.user = user;
    response.user2 = user == match.player1 ? match.player2 : match.player1;
    response.status = Status::STATUS_OK;
    strcpy(response.message, "Quit!");

    size_t packageSize = sizeof(size_t) + sizeof(response) + sizeof(match);

    int clientFd = -1;
    for (const auto &client : clients) {
        if (strcmp(client.second.username, response.user2.username) == 0) {
            clientFd = client.first;
            break;
        }
    }
    if (clientFd == -1) {
        return;
    }

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    send(clientFd, &match, sizeof(match), 0);

    cout << clientFd << "> sendQuit(): OK" << endl;

    if (match.status1 == 1 && match.status2 == 1) {
        if (insertMatch(match) == SQLITE_OK && insertMoves(match, moves[index]) == SQLITE_OK) {
            cout << "> sendQuit(): save match success" << endl;
        } else {
            cout << "> sendQuit(): save match failed" << endl;
        }
    } else {
        cout << "> sendQuit(): match not save" << endl;
    }
}
