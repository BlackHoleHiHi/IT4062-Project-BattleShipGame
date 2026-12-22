#include "server.h"
#include "teams.h"
#include <algorithm>
#include <cerrno>
#include <iostream>
#include <string>
#include <sys/socket.h>
using namespace std;

void handleChallenge(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    response.user2 = request.user2;
    strcpy(response.message, "Send challenge successfully!");

    size_t packageSize = sizeof(size_t) + sizeof(response);

    int opponentFd = -1;
    for (const auto &client : clients) {
        if (strcmp(client.second.username, request.user2.username) == 0) {
            opponentFd = client.first;
            break;
        }
    }
    if (opponentFd == -1 || inTeam(opponentFd)) {
        cout << clientFd << "> handleChallenge(): User not found" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "User not found!");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    for (const auto &match : matches) {
        if (match.player1 == request.user2 || match.player2 == request.user2) {
            cout << clientFd << "> handleChallenge(): User is playing" << endl;
            response.status = Status::STATUS_ERROR;
            strcpy(response.message, "User is playing!");
            send(clientFd, &packageSize, sizeof(packageSize), 0);
            send(clientFd, &response, sizeof(response), 0);
            return;
        }
    }

    Match nMatch;
    nMatch.player1 = request.user;
    nMatch.player2 = request.user2;
    nMatch.status1 = 0;
    nMatch.status2 = 0;
    nMatch.turn = -1;
    nMatch.winner = -1;
    nMatch.point1 = 10;
    nMatch.point2 = 10;
    matches.push_back(nMatch);
    moves.push_back(vector<Move>());

    send(opponentFd, &packageSize, sizeof(packageSize), 0);
    send(opponentFd, &response, sizeof(response), 0);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);

    cout << clientFd << "> handleChallenge(): Send challenge successfully" << endl;
}

void handleAccept(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    response.user2 = request.user2;
    strcpy(response.message, "Accepted!");

    size_t packageSize = sizeof(size_t) + sizeof(response);

    int opponentFd = -1;
    for (const auto &client : clients) {
        if (strcmp(client.second.username, request.user2.username) == 0) {
            opponentFd = client.first;
            break;
        }
    }
    if (opponentFd == -1 || inTeam(opponentFd)) {
        cout << clientFd << "> handleAccept(): User not found" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "User not found!");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    bool found = false;
    for (const auto &match : matches) {
        if (match.player1 == request.user || match.player2 == request.user) {
            found = true;
            break;
        }
    }

    if (!found) {
        cout << clientFd << "> handleAccept(): Match not found" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "Match not found!");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    send(opponentFd, &packageSize, sizeof(packageSize), 0);
    send(opponentFd, &response, sizeof(response), 0);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);

    cout << clientFd << "> handleAccept(): OK" << endl;
}

void handleDecline(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    response.user2 = request.user2;
    strcpy(response.message, "Rejects!");

    size_t packageSize = sizeof(size_t) + sizeof(response);

    int opponentFd = -1;
    for (const auto &client : clients) {
        if (strcmp(client.second.username, request.user2.username) == 0) {
            opponentFd = client.first;
            break;
        }
    }
    if (opponentFd == -1) {
        cout << clientFd << "> handleDecline(): User not found" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "User not found!");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    bool found = false;
    for (const auto &match : matches) {
        if (match.player1 == request.user || match.player2 == request.user) {
            found = true;
            break;
        }
    }

    if (!found) {
        cout << clientFd << "> handleDecline(): Match not found" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "Match not found!");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    removeMatch(request.user);

    send(opponentFd, &packageSize, sizeof(packageSize), 0);
    send(opponentFd, &response, sizeof(response), 0);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);

    cout << clientFd << "> handleDecline(): OK" << endl;
}

void handleQuickMatch(int clientFd, Request request) {
    unordered_map<int, User>::iterator it = clients.find(clientFd);
    waitings.insert({it->first, it->second});
    int elo = it->second.elo;
    for (const auto &client : waitings) {
        int client_elo = client.second.elo;
        if (client.first != clientFd && client_elo >= elo - 10 && client_elo <= elo + 10) {
            request.user2 = client.second;
            handleChallenge(clientFd, request);
            request.user2 = request.user;
            request.user = client.second;
            handleAccept(client.first, request);
            waitings.erase(clientFd);
            waitings.erase(client.first);
            Response response;
            response.type = request.type;
            response.status = Status::STATUS_OK;
            strcpy(response.message, "Quick match sucessfully");

            size_t packageSize = sizeof(size_t) + sizeof(response);
            send(clientFd, &packageSize, sizeof(packageSize), 0);
            send(clientFd, &response, sizeof(response), 0);
            send(client.first, &packageSize, sizeof(packageSize), 0);
            send(client.first, &response, sizeof(response), 0);
            break;
        }
    }
}

void handleCancel(int clientFd, Request request) {
    for (const auto &client : clients) {
        if (strcmp(request.user.username, client.second.username) == 0) {
            waitings.erase(client.first);
        }
    }
}
