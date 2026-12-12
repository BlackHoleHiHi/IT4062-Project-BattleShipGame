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





unordered_map<int, User> clients;

vector<int> clientsFd;



int createDatabase();



int createUserTable();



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

                    default:

                        break;

                    }

                }

                else

                {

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
