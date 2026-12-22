#pragma once
#include "../common/protocol.h"
#include <vector>
#include <unordered_map>
// Shared state belongs to the single server event loop.
extern int serverFd;
extern std::unordered_map<int, User> clients;
extern std::unordered_map<int, User> waitings;
extern std::vector<int> clientsFd;
extern std::vector<Match> matches;
extern std::vector<std::vector<Move>> moves;

int getMaxFd();
int addClient();
void removeClient(int clientFd);
void removeMatch(const User &user);
int checkGameOver(const Match &match);
void updateElo(User user, Match &match, int winner);
void sendGameOver(User user, Match &match, int winner);
void sendQuit(User user);
void notifyOnOff(int clientFd, bool isOn = true);
void handleSignIn(int clientFd, Request request);
void handleSignUp(int clientFd, Request request);
void handleSignOut(int clientFd, Request request);
void handleGetUsers(int clientFd, Request request);
void handleGetMatches(int clientFd, Request request);
void handleGetMoves(int clientFd, Request request);
void handleChallenge(int clientFd, Request request);
void handleAccept(int clientFd, Request request);
void handleDecline(int clientFd, Request request);
void handleReady(int clientFd, Request request);
void handleShot(int clientFd, Request request);
void handleSurrender(int clientFd, Request request);
void handleGetRank(int clientFd, Request request);
void handleChat(int clientFd, Request request);
void handleQuickMatch(int clientFd, Request request);
void handleCancel(int clientFd, Request request);
void dispatchRequest(int fd, const Request &request);
