#pragma once
#include "../common/protocol.h"
#include <vector>
extern std::vector<User> userResults;
extern std::vector<Match> matchResults;
extern std::vector<Move> moveResults;
int createDatabase();

int createUserTable();
int userCallback(void *NotUsed, int argc, char **argv, char **azColName);
int insertUser(const char *username, const char *password);
int getUsers();
int getUser(const char *username);
int updateUser(const User &user);

int createMatchesTable();
int matchCallback(void *NotUsed, int argc, char **argv, char **azColName);
int insertMatch(Match &match);
int getMatches(const User &user);

int createMovesTable();
int moveCallback(void *NotUsed, int argc, char **argv, char **azColName);
int insertMoves(const Match &match, const std::vector<Move> &values);
int getMoves(int matchID);
