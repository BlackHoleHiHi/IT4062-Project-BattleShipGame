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

void notifyOnOff(int clientFd, bool isOn) {
    if (strlen(clients.at(clientFd).username) == 0) {
        cout << clientFd << "> notifyOnOff(): Not sign in" << endl;
        return;
    }

    if (!isOn) {
        removeMatch(clients.at(clientFd));
    }

    Response response;
    response.status = Status::STATUS_OK;
    response.type = isOn ? REQUEST_ONLINE : REQUEST_OFFLINE;
    response.user = clients.at(clientFd);
    strcpy(response.message, "Notify on/off!");

    size_t packageSize = sizeof(size_t) + sizeof(response);
    for (const auto &client : clients) {
        if (strlen(client.second.username) > 0 && clientFd != client.first) {
            send(client.first, &packageSize, sizeof(packageSize), 0);
            send(client.first, &response, sizeof(response), 0);
        }
    }
    cout << clientFd << "> notifyOnOff(): Done!" << endl;
}

void handleSignIn(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_ERROR;
    response.user = request.user;

    size_t packageSize = sizeof(size_t) + sizeof(response);
    send(clientFd, &packageSize, sizeof(packageSize), 0);

    if (strlen(request.user.username) == 0 || strlen(request.user.password) == 0) {
        cout << clientFd << "> handleSignIn(): Invalid username or password" << endl;
        strcpy(response.message, "Invalid username or password!");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    if (getUser(request.user.username) != SQLITE_OK) {
        cout << clientFd << "> handleSignIn(): An error occurred" << endl;
        strcpy(response.message, "An error occurred. Please try again");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    if (userResults.empty()) {
        cout << clientFd << "> handleSignIn(): User not found" << endl;
        strcpy(response.message, "User not found!");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    if (strcmp(userResults[0].password, request.user.password) != 0) {
        cout << clientFd << "> handleSignIn(): Invalid password" << endl;
        strcpy(response.message, "Invalid password!");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    for (const auto &client : clients) {
        if (strcmp(client.second.username, request.user.username) == 0) {
            cout << clientFd << "> handleSignIn(): User already sign in" << endl;
            strcpy(response.message, "User already sign in!");
            send(clientFd, &response, sizeof(response), 0);
            return;
        }
    }

    clients.at(clientFd) = userResults[0];

    response.status = Status::STATUS_OK;
    response.user.elo = userResults[0].elo;
    strcpy(response.message, "Sign in successfully!");
    send(clientFd, &response, sizeof(response), 0);
    cout << clientFd << "> handleSignIn(): Sign in successfully" << endl;
}

void handleSignUp(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_ERROR;
    response.user = request.user;

    size_t packageSize = sizeof(size_t) + sizeof(response);
    send(clientFd, &packageSize, sizeof(packageSize), 0);

    if (strlen(request.user.username) == 0 || strlen(request.user.password) == 0) {
        cout << clientFd << "> handleSignUp(): Invalid username or password" << endl;
        strcpy(response.message, "Invalid username or password!");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    if (getUser(request.user.username) != SQLITE_OK) {
        cout << clientFd << "> handleSignUp(): An error occurred" << endl;
        strcpy(response.message, "An error occurred. Please try again");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    if (!userResults.empty()) {
        cout << clientFd << "> handleSignUp(): User already exists" << endl;
        strcpy(response.message, "User already exists!");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    if (insertUser(request.user.username, request.user.password) != SQLITE_OK) {
        cout << clientFd << "> handleSignUp(): An error occurred" << endl;
        strcpy(response.message, "An error occurred. Please try again");
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    response.status = Status::STATUS_OK;
    strcpy(response.message, "Sign up successfully!");
    send(clientFd, &response, sizeof(response), 0);
    cout << clientFd << "> handleSignUp(): Sign up successfully" << endl;
}

void handleSignOut(int clientFd, Request request) {
    clients.at(clientFd) = User();

    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;

    size_t packageSize = sizeof(size_t) + sizeof(response);
    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    cout << clientFd << "> handleSignOut(): OK " << packageSize << " " << request.user.username
         << endl;
}

void handleGetUsers(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    strcpy(response.message, "Get users successfully!");

    vector<User> users;
    for (const auto &client : clients) {
        if (strlen(client.second.username) > 0 &&
            strcmp(client.second.username, request.user.username) != 0) {
            users.push_back(client.second);
        }
    }

    size_t size = users.size();
    size_t packageSize = sizeof(size_t) + sizeof(response) + sizeof(size) + size * sizeof(User);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    send(clientFd, &size, sizeof(size), 0);

    for (const auto &user : users) {
        send(clientFd, &user, sizeof(user), 0);
    }

    cout << clientFd << "> handleGetUsers(): Get users successfully (" << size << ")" << endl;
}

void handleGetMatches(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    strcpy(response.message, "Get matches successfully!");

    size_t packageSize = sizeof(size_t) + sizeof(response);
    if (getMatches(request.user) != SQLITE_OK) {
        cout << clientFd << "> handleGetMatches(): An error occurred" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "An error occurred. Please try again");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    size_t size = matchResults.size();
    packageSize = packageSize + sizeof(size) + size * sizeof(Match);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    send(clientFd, &size, sizeof(size), 0);

    for (const auto &match : matchResults) {
        send(clientFd, &match, sizeof(match), 0);
    }

    cout << clientFd << "> handleGetMatches(): Get matches successfully (" << size << ")" << endl;
}

void handleGetMoves(int clientFd, Request request) {
    Response response;
    response.type = request.type;
    response.status = Status::STATUS_OK;
    response.user = request.user;
    strcpy(response.message, "Get moves successfully!");

    size_t packageSize = sizeof(size_t) + sizeof(response);
    if (getMoves(request.move.matchID) != SQLITE_OK) {
        cout << clientFd << "> handleGetMoves(): An error occurred" << endl;
        response.status = Status::STATUS_ERROR;
        strcpy(response.message, "An error occurred. Please try again");
        send(clientFd, &packageSize, sizeof(packageSize), 0);
        send(clientFd, &response, sizeof(response), 0);
        return;
    }

    size_t size = moveResults.size();
    packageSize = packageSize + sizeof(size) + size * sizeof(Move);

    send(clientFd, &packageSize, sizeof(packageSize), 0);
    send(clientFd, &response, sizeof(response), 0);
    send(clientFd, &size, sizeof(size), 0);

    for (const auto &move : moveResults) {
        send(clientFd, &move, sizeof(move), 0);
    }

    cout << clientFd << "> handleGetMoves(): Get moves successfully (" << size << ")" << endl;
}
