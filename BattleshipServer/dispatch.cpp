#include "server.h"
#include "teams.h"
#include <algorithm>
#include <cerrno>
#include <string>
using namespace std;

void dispatchRequest(int fd, const Request &request) {
    if (request.type == REQUEST_SIGN_OUT)
        leaveTeam(fd);
    if (inTeam(fd) && (request.type == REQUEST_CHALLENGE || request.type == REQUEST_ACCEPT ||
                       request.type == REQUEST_QUICK_MATCH))
        return;
    switch (request.type) {
    case REQUEST_TEAM_JOIN:
        joinTeam(fd);
        break;
    case REQUEST_TEAM_FIRE:
        fireTeam(fd, request.move);
        break;
    case REQUEST_TEAM_LEAVE:
        leaveTeam(fd);
        break;
    case REQUEST_SIGN_IN:
        handleSignIn(fd, request);
        notifyOnOff(fd);
        break;

    case REQUEST_SIGN_UP:
        handleSignUp(fd, request);
        break;

    case REQUEST_SIGN_OUT:
        notifyOnOff(fd, false);
        handleSignOut(fd, request);
        break;

    case REQUEST_GET_USERS:
        handleGetUsers(fd, request);
        break;

    case REQUEST_GET_MATCHES:
        handleGetMatches(fd, request);
        break;

    case REQUEST_GET_MOVES:
        handleGetMoves(fd, request);
        break;

    case REQUEST_CHALLENGE:
        handleChallenge(fd, request);
        break;

    case REQUEST_ACCEPT:
        handleAccept(fd, request);
        break;

    case REQUEST_DECLINE:
        handleDecline(fd, request);
        break;

    case REQUEST_READY:
        handleReady(fd, request);
        break;

    case REQUEST_SHOT:
        handleShot(fd, request);
        break;

    case REQUEST_SURRENDER:
        handleSurrender(fd, request);
        break;

    case REQUEST_GET_RANK:
        handleGetRank(fd, request);
        break;

    case REQUEST_CHAT:
        handleChat(fd, request);
        break;

    case REQUEST_QUICK_MATCH:
        handleQuickMatch(fd, request);
        break;

    case REQUEST_CANCEL:
        handleCancel(fd, request);
        break;

    default:
        break;
    }
}
