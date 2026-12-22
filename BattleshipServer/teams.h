#pragma once
#include "../common/protocol.h"
bool inTeam(int fd);
void joinTeam(int fd);
void leaveTeam(int fd);
void fireTeam(int fd, const Move &move);
