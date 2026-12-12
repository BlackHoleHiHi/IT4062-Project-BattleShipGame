#include <bits/stdc++.h>

#include <unistd.h>

#include <sys/socket.h>

#include <sys/select.h>

#include <netinet/in.h>

#include <arpa/inet.h>

#include <sqlite3.h>



#include "utils.h"



#define MAX_CLIENTS 200

#define IP_LENGTH (INET_ADDRSTRLEN + 7)



using namespace std;



const char *databaseName = "file.db";



int serverFd = -1;



vector<User> userResults;



unordered_map<int, User> clients;

unordered_map<int, User> waitings;

vector<int> clientsFd;

vector<Match> matches;

vector<vector<Move>> moves;



int createDatabase();



int createUserTable();

int userCallback(void *NotUsed, int argc, char **argv, char **azColName);

int insertUser(const char *username, const char *password);

int getUser(const char *username);



int createMatchesTable();



int createMovesTable();



int getMaxFd()

{

    int maxFd = serverFd;

    for (int i : clientsFd)

    {

        if (i > maxFd)

        {

            maxFd = i;

        }

    }

    return maxFd + 1;

}



int addClient()

{

    if (clientsFd.size() == MAX_CLIENTS)

    {

        return -1;

    }



    struct sockaddr_in clientAddr

    {

    };

    socklen_t clientAddrSize = sizeof(clientAddr);



    int clientFd = accept(serverFd, (struct sockaddr *)&clientAddr, &clientAddrSize);

    clientsFd.push_back(clientFd);

    clients.insert({clientFd, User()});



    struct sockaddr_in addr

    {

    };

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



void removeClient(int clientFd)

{

    close(clientFd);

    clients.erase(clientFd);

    clientsFd.erase(std::find(clientsFd.begin(), clientsFd.end(), clientFd));

    cout << "> removeClient(): " << clientFd << endl;

}



void removeMatch(const User &user)

{

    for (int i = 0; i < matches.size(); i++)

    {

        if (matches[i].player1 == user || matches[i].player2 == user)

        {

            matches.erase(matches.begin() + i);

            moves.erase(moves.begin() + i);

            i--;

        }

    }

}



void notifyOnOff(int clientFd, bool isOn = true)

{

    if (strlen(clients.at(clientFd).username) == 0)

    {

        cout << clientFd << "> notifyOnOff(): Not sign in" << endl;

        return;

    }



    if (!isOn)

    {

        removeMatch(clients.at(clientFd));

    }



    Response response;

    response.status = Status::STATUS_OK;

    response.type = isOn ? REQUEST_ONLINE : REQUEST_OFFLINE;

    response.user = clients.at(clientFd);

    strcpy(response.message, "Notify on/off!");



    size_t packageSize = sizeof(size_t) + sizeof(response);

    for (const auto &client : clients)

    {

        if (strlen(client.second.username) > 0 && clientFd != client.first)

        {

            send(client.first, &packageSize, sizeof(packageSize), 0);

            send(client.first, &response, sizeof(response), 0);

        }

    }

    cout << clientFd << "> notifyOnOff(): Done!" << endl;

}



void handleSignIn(int clientFd, Request request)

{

    Response response;

    response.type = request.type;

    response.status = Status::STATUS_ERROR;

    response.user = request.user;



    size_t packageSize = sizeof(size_t) + sizeof(response);

    send(clientFd, &packageSize, sizeof(packageSize), 0);



    if (strlen(request.user.username) == 0 || strlen(request.user.password) == 0)

    {

        cout << clientFd << "> handleSignIn(): Invalid username or password" << endl;

        strcpy(response.message, "Invalid username or password!");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    if (getUser(request.user.username) != SQLITE_OK)

    {

        cout << clientFd << "> handleSignIn(): An error occurred" << endl;

        strcpy(response.message, "An error occurred. Please try again");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    if (userResults.empty())

    {

        cout << clientFd << "> handleSignIn(): User not found" << endl;

        strcpy(response.message, "User not found!");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    if (strcmp(userResults[0].password, request.user.password) != 0)

    {

        cout << clientFd << "> handleSignIn(): Invalid password" << endl;

        strcpy(response.message, "Invalid password!");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    for (const auto &client : clients)

    {

        if (strcmp(client.second.username, request.user.username) == 0)

        {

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



void handleSignUp(int clientFd, Request request)

{

    Response response;

    response.type = request.type;

    response.status = Status::STATUS_ERROR;

    response.user = request.user;



    size_t packageSize = sizeof(size_t) + sizeof(response);

    send(clientFd, &packageSize, sizeof(packageSize), 0);



    if (strlen(request.user.username) == 0 || strlen(request.user.password) == 0)

    {

        cout << clientFd << "> handleSignUp(): Invalid username or password" << endl;

        strcpy(response.message, "Invalid username or password!");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    if (getUser(request.user.username) != SQLITE_OK)

    {

        cout << clientFd << "> handleSignUp(): An error occurred" << endl;

        strcpy(response.message, "An error occurred. Please try again");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    if (!userResults.empty())

    {

        cout << clientFd << "> handleSignUp(): User already exists" << endl;

        strcpy(response.message, "User already exists!");

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    if (insertUser(request.user.username, request.user.password) != SQLITE_OK)

    {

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



void handleSignOut(int clientFd, Request request)

{

    clients.at(clientFd) = User();



    Response response;

    response.type = request.type;

    response.status = Status::STATUS_OK;



    size_t packageSize = sizeof(size_t) + sizeof(response);

    send(clientFd, &packageSize, sizeof(packageSize), 0);

    send(clientFd, &response, sizeof(response), 0);

    cout << clientFd << "> handleSignOut(): OK " << packageSize << " " << request.user.username << endl;

}



void handleGetUsers(int clientFd, Request request)

{

    Response response;

    response.type = request.type;

    response.status = Status::STATUS_OK;

    response.user = request.user;

    strcpy(response.message, "Get users successfully!");



    vector<User> users;

    for (const auto &client : clients)

    {

        if (strlen(client.second.username) > 0 && strcmp(client.second.username, request.user.username) != 0)

        {

            users.push_back(client.second);

        }

    }



    size_t size = users.size();

    size_t packageSize = sizeof(size_t) + sizeof(response) + sizeof(size) + size * sizeof(User);



    send(clientFd, &packageSize, sizeof(packageSize), 0);

    send(clientFd, &response, sizeof(response), 0);

    send(clientFd, &size, sizeof(size), 0);



    for (const auto &user : users)

    {

        send(clientFd, &user, sizeof(user), 0);

    }



    cout << clientFd << "> handleGetUsers(): Get users successfully (" << size << ")" << endl;

}



void handleChallenge(int clientFd, Request request)

{

    Response response;

    response.type = request.type;

    response.status = Status::STATUS_OK;

    response.user = request.user;

    response.user2 = request.user2;

    strcpy(response.message, "Send challenge successfully!");



    size_t packageSize = sizeof(size_t) + sizeof(response);



    int opponentFd = -1;

    for (const auto &client : clients)

    {

        if (strcmp(client.second.username, request.user2.username) == 0)

        {

            opponentFd = client.first;

            break;

        }

    }

    if (opponentFd == -1)

    {

        cout << clientFd << "> handleChallenge(): User not found" << endl;

        response.status = Status::STATUS_ERROR;

        strcpy(response.message, "User not found!");

        send(clientFd, &packageSize, sizeof(packageSize), 0);

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    for (const auto &match : matches)

    {

        if (match.player1 == request.user2 || match.player2 == request.user2)

        {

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



void handleAccept(int clientFd, Request request)

{

    Response response;

    response.type = request.type;

    response.status = Status::STATUS_OK;

    response.user = request.user;

    response.user2 = request.user2;

    strcpy(response.message, "Accepted!");



    size_t packageSize = sizeof(size_t) + sizeof(response);



    int opponentFd = -1;

    for (const auto &client : clients)

    {

        if (strcmp(client.second.username, request.user2.username) == 0)

        {

            opponentFd = client.first;

            break;

        }

    }

    if (opponentFd == -1)

    {

        cout << clientFd << "> handleAccept(): User not found" << endl;

        response.status = Status::STATUS_ERROR;

        strcpy(response.message, "User not found!");

        send(clientFd, &packageSize, sizeof(packageSize), 0);

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    bool found = false;

    for (const auto &match : matches)

    {

        if (match.player1 == request.user || match.player2 == request.user)

        {

            found = true;

            break;

        }

    }



    if (!found)

    {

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



void handleDecline(int clientFd, Request request)

{

    Response response;

    response.type = request.type;

    response.status = Status::STATUS_OK;

    response.user = request.user;

    response.user2 = request.user2;

    strcpy(response.message, "Rejects!");



    size_t packageSize = sizeof(size_t) + sizeof(response);



    int opponentFd = -1;

    for (const auto &client : clients)

    {

        if (strcmp(client.second.username, request.user2.username) == 0)

        {

            opponentFd = client.first;

            break;

        }

    }

    if (opponentFd == -1)

    {

        cout << clientFd << "> handleDecline(): User not found" << endl;

        response.status = Status::STATUS_ERROR;

        strcpy(response.message, "User not found!");

        send(clientFd, &packageSize, sizeof(packageSize), 0);

        send(clientFd, &response, sizeof(response), 0);

        return;

    }



    bool found = false;

    for (const auto &match : matches)

    {

        if (match.player1 == request.user || match.player2 == request.user)

        {

            found = true;

            break;

        }

    }



    if (!found)

    {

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



void handleQuickMatch(int clientFd, Request request)

{

    unordered_map<int, User>::iterator it = clients.find(clientFd);

    waitings.insert({it->first, it->second});

    int elo = it->second.elo;

    for (const auto &client : waitings)

    {

        int client_elo = client.second.elo;

        if (client.first != clientFd && client_elo >= elo - 10 && client_elo <= elo + 10)

        {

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



void handleCancel(int clientFd, Request request)

{

    for (const auto &client : clients)

    {

        if (strcmp(request.user.username, client.second.username) == 0)

        {

            waitings.erase(client.first);

        }

    }

}



int main()

{

    if (createDatabase() != SQLITE_OK ||

        createUserTable() != SQLITE_OK || createMatchesTable() != SQLITE_OK || createMovesTable())

    {

        return EXIT_FAILURE;

    }



    cout << "> Init database successfully!" << endl;



    long port = 7200;



    struct sockaddr_in serverAddr

    {

    };



    serverFd = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;

    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    serverAddr.sin_port = htons(port);



    if (bind(serverFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) == -1)

    {

        cerr << "> Bind error!" << endl;

        exit(0);

    }



    listen(serverFd, SOMAXCONN);



    fd_set readFds;

    Request request;



    cout << "> Starting on port " << port << endl;



    while (true)

    {

        FD_ZERO(&readFds);

        FD_SET(serverFd, &readFds);

        for (size_t i = 0; i < clientsFd.size(); i++)

        {

            FD_SET(clientsFd[i], &readFds);

        }



        select(getMaxFd(), &readFds, nullptr, nullptr, nullptr);

        if (FD_ISSET(serverFd, &readFds))

        {

            if (addClient() == -1)

            {

                cerr << "> Server is full!" << endl;

                continue;

            }

        }



        for (size_t i = 0; i < clientsFd.size(); i++)

        {

            if (FD_ISSET(clientsFd[i], &readFds))

            {

                memset(&request, 0x00, sizeof(request));

                ssize_t size = recv(clientsFd[i], &request, sizeof(request), 0);

                if (size > 0)

                {

                    cout << clientsFd[i] << "> recv(): " << size << ", " << request.type << ", "

                         << request.user.username << ", " << request.user.password << endl;



                    switch (request.type)

                    {

                    case REQUEST_SIGN_IN:

                        handleSignIn(clientsFd[i], request);

                        notifyOnOff(clientsFd[i]);

                        break;



                    case REQUEST_SIGN_UP:

                        handleSignUp(clientsFd[i], request);

                        break;



                    case REQUEST_SIGN_OUT:

                        notifyOnOff(clientsFd[i], false);

                        handleSignOut(clientsFd[i], request);

                        break;



                    case REQUEST_GET_USERS:

                        handleGetUsers(clientsFd[i], request);

                        break;



                    case REQUEST_CHALLENGE:

                        handleChallenge(clientsFd[i], request);

                        break;



                    case REQUEST_ACCEPT:

                        handleAccept(clientsFd[i], request);

                        break;



                    case REQUEST_DECLINE:

                        handleDecline(clientsFd[i], request);

                        break;



                    case REQUEST_QUICK_MATCH:

                        handleQuickMatch(clientsFd[i], request);

                        break;



                    case REQUEST_CANCEL:

                        handleCancel(clientsFd[i], request);

                        break;



                    default:

                        break;

                    }

                }

                else

                {

                    notifyOnOff(clientsFd[i], false);

                    removeClient(clientsFd[i]);

                }

            }

        }

    }



    return EXIT_SUCCESS;

}



int createDatabase()

{

    sqlite3 *db;



    int code = sqlite3_open(databaseName, &db);

    if (code != SQLITE_OK)

    {

        cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;

    }



    sqlite3_close(db);

    return code;

}



int createUserTable()

{

    sqlite3 *db;

    string sql = "CREATE TABLE IF NOT EXISTS Users(username TEXT NOT NULL PRIMARY KEY, password TEXT NOT NULL, elo INT DEFAULT 0);";



    try

    {

        int code;

        char *errMsg = nullptr;



        code = sqlite3_open(databaseName, &db);

        if (code != SQLITE_OK)

        {

            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;

            return code;

        }



        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);

        if (code != SQLITE_OK)

        {

            cerr << "> SQL error: " << errMsg << endl;

            sqlite3_free(errMsg);

        }



        sqlite3_close(db);

        return code;

    }

    catch (const exception &e)

    {

        cerr << "> Exception: " << e.what() << endl;

        return SQLITE_ERROR;

    }

}



int userCallback(void *notUsed, int argc, char **argv, char **azColName)

{

    if (argc < 3)

    {

        cerr << "> userCallback(): Invalid number of columns" << endl;

        return SQLITE_ERROR;

    }



    User user;

    strcpy(user.username, argv[0]);

    strcpy(user.password, argv[1]);

    user.elo = stoi(argv[2]);

    userResults.push_back(user);

    return SQLITE_OK;

}



int insertUser(const char *username, const char *password)

{

    sqlite3 *db;

    string sql =

        "INSERT INTO Users(username, password) VALUES('" + string(username) + "', '" + string(password) + "');";



    try

    {

        int code;

        char *errMsg = nullptr;



        code = sqlite3_open(databaseName, &db);

        if (code != SQLITE_OK)

        {

            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;

            return code;

        }



        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);

        if (code != SQLITE_OK)

        {

            cerr << "> SQL error: " << errMsg << endl;

            sqlite3_free(errMsg);

        }



        sqlite3_close(db);

        return code;

    }

    catch (const exception &e)

    {

        cerr << "> Exception: " << e.what() << endl;

        return SQLITE_ERROR;

    }

}



int getUser(const char *username)

{

    sqlite3 *db;

    string sql = "SELECT * FROM Users WHERE username = '" + string(username) + "';";



    try

    {

        int code;

        char *errMsg = nullptr;



        code = sqlite3_open(databaseName, &db);

        if (code != SQLITE_OK)

        {

            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;

            return code;

        }



        userResults.clear();



        code = sqlite3_exec(db, sql.c_str(), userCallback, nullptr, &errMsg);

        if (code != SQLITE_OK)

        {

            cerr << "> SQL error: " << errMsg << endl;

            sqlite3_free(errMsg);

        }



        sqlite3_close(db);

        return code;

    }

    catch (const exception &e)

    {

        cerr << "> Exception: " << e.what() << endl;

        return SQLITE_ERROR;

    }

}



int createMatchesTable()

{

    sqlite3 *db;

    string sql = "CREATE TABLE IF NOT EXISTS Matches("

                 "id INTEGER PRIMARY KEY AUTOINCREMENT, "

                 "player1 TEXT NOT NULL, "

                 "player2 TEXT NOT NULL, "

                 "init1 TEXT NOT NULL, "

                 "init2 TEXT NOT NULL, "

                 "point1 INT DEFAULT 0, "

                 "point2 INT DEFAULT 0, "

                 "winner INT DEFAULT -1);";



    try

    {

        int code;

        char *errMsg = nullptr;



        code = sqlite3_open(databaseName, &db);

        if (code != SQLITE_OK)

        {

            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;

            return code;

        }



        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);

        if (code != SQLITE_OK)

        {

            cerr << "> SQL error: " << errMsg << endl;

            sqlite3_free(errMsg);

        }



        sqlite3_close(db);

        return code;

    }

    catch (const exception &e)

    {

        cerr << "> Exception: " << e.what() << endl;

        return SQLITE_ERROR;

    }

}



int createMovesTable()

{

    sqlite3 *db;

    string sql = "CREATE TABLE IF NOT EXISTS Moves("

                 "id INTEGER PRIMARY KEY AUTOINCREMENT, "

                 "match_id INT NOT NULL, "

                 "player INT NOT NULL, "

                 "row INT NOT NULL, "

                 "col INT NOT NULL, "

                 "type INT NOT NULL);";



    try

    {

        int code;

        char *errMsg = nullptr;



        code = sqlite3_open(databaseName, &db);

        if (code != SQLITE_OK)

        {

            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;

            return code;

        }



        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);

        if (code != SQLITE_OK)

        {

            cerr << "> SQL error: " << errMsg << endl;

            sqlite3_free(errMsg);

        }



        sqlite3_close(db);

        return code;

    }

    catch (const exception &e)

    {

        cerr << "> Exception: " << e.what() << endl;

        return SQLITE_ERROR;

    }

}
