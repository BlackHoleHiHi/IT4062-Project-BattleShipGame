#include "server.h"
#include "teams.h"
#include "database.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <csignal>
#include <iostream>
#include <list>
#include <random>
#include <string>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sqlite3.h>
using namespace std;

#define MAX_CLIENTS 200
#define IP_LENGTH (INET_ADDRSTRLEN + 7)
int serverFd = -1;
unordered_map<int, User> clients;
unordered_map<int, User> waitings;
vector<int> clientsFd;
vector<Match> matches;
vector<vector<Move>> moves;

int getMaxFd() {
    int maxFd = serverFd;
    for (int i : clientsFd) {
        if (i > maxFd) {
            maxFd = i;
        }
    }
    return maxFd + 1;
}

int addClient() {
    if (clientsFd.size() == MAX_CLIENTS) {
        return -1;
    }

    struct sockaddr_in clientAddr{};
    socklen_t clientAddrSize = sizeof(clientAddr);

    int clientFd = accept(serverFd, (struct sockaddr *)&clientAddr, &clientAddrSize);
    if (clientFd < 0)
        return -1;
    if (clientFd >= FD_SETSIZE) {
        close(clientFd);
        return -1;
    }
    clientsFd.push_back(clientFd);
    clients.insert({clientFd, User()});

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    socklen_t addr_size = sizeof(struct sockaddr_in);
    getpeername(clientFd, (struct sockaddr *)&addr, &addr_size);
    char *ipv4 = static_cast<char *>(malloc(IP_LENGTH));
    strcpy(ipv4, inet_ntoa(addr.sin_addr));

    char port[7];
    sprintf(port, ":%hu", ntohs(addr.sin_port));
    strcat(ipv4, port);

    cout << "> addClient(): " << clientFd << ", " << ipv4 << endl;
    return 0;
}

void removeClient(int clientFd) {
    close(clientFd);
    clients.erase(clientFd);
    clientsFd.erase(std::find(clientsFd.begin(), clientsFd.end(), clientFd));
    cout << "> removeClient(): " << clientFd << endl;
}

// Keep incomplete requests separate for each TCP connection.
static void readClient(int fd) {
    static unordered_map<int, vector<char>> partial;
    auto &pending = partial[fd];
    char chunk[sizeof(Request)];
    ssize_t size = recv(fd, chunk, sizeof(Request) - pending.size(), 0);
    if (size < 0 && errno == EINTR)
        return;
    if (size <= 0) {
        partial.erase(fd);
        waitings.erase(fd);
        leaveTeam(fd);
        sendQuit(clients.at(fd));
        notifyOnOff(fd, false);
        removeClient(fd);
        return;
    }
    pending.insert(pending.end(), chunk, chunk + size);
    if (pending.size() < sizeof(Request))
        return;
    Request request{};
    memcpy(&request, pending.data(), sizeof request);
    partial.erase(fd);
    dispatchRequest(fd, request);
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    if (createDatabase() != SQLITE_OK || createUserTable() != SQLITE_OK ||
        createMatchesTable() != SQLITE_OK || createMovesTable()) {
        return EXIT_FAILURE;
    }

    cout << "> Init database successfully!" << endl;

    const int port = GAME_PORT;

    struct sockaddr_in serverAddr{};

    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddr.sin_port = htons(port);

    if (bind(serverFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) == -1) {
        cerr << "> Bind error!" << endl;
        return EXIT_FAILURE;
    }

    listen(serverFd, SOMAXCONN);

    fd_set readFds;

    cout << "> Starting on port " << port << endl;

    while (true) {
        FD_ZERO(&readFds);
        if (clientsFd.size() < MAX_CLIENTS)
            FD_SET(serverFd, &readFds);
        for (int fd : clientsFd)
            FD_SET(fd, &readFds);
        if (select(getMaxFd(), &readFds, nullptr, nullptr, nullptr) < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            return EXIT_FAILURE;
        }
        if (FD_ISSET(serverFd, &readFds))
            addClient();
        // A disconnect erases a descriptor, so traverse from the back.
        for (size_t i = clientsFd.size(); i > 0; --i) {
            int fd = clientsFd[i - 1];
            if (FD_ISSET(fd, &readFds))
                readClient(fd);
        }
    }
}
