#include "database.h"
#include <sqlite3.h>
#include <iostream>
#include <string>
#include <sstream>
using namespace std;
const char *databaseName = "file.db";
vector<User> userResults;
vector<Match> matchResults;
vector<Move> moveResults;

int createDatabase() {
    sqlite3 *db;

    int code = sqlite3_open(databaseName, &db);
    if (code != SQLITE_OK) {
        cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
    }

    sqlite3_close(db);
    return code;
}

int createUserTable() {
    sqlite3 *db;
    string sql = "CREATE TABLE IF NOT EXISTS Users(username TEXT NOT NULL PRIMARY KEY, password "
                 "TEXT NOT NULL, elo INT DEFAULT 0);";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int userCallback(void *notUsed, int argc, char **argv, char **azColName) {
    if (argc < 3) {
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

int insertUser(const char *username, const char *password) {
    sqlite3 *db;
    string sql = "INSERT INTO Users(username, password) VALUES('" + string(username) + "', '" +
                 string(password) + "');";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int getUsers() {
    sqlite3 *db;
    string sql = "SELECT * FROM Users ORDER BY elo DESC;";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        userResults.clear();

        code = sqlite3_exec(db, sql.c_str(), userCallback, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int getUser(const char *username) {
    sqlite3 *db;
    string sql = "SELECT * FROM Users WHERE username = '" + string(username) + "';";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        userResults.clear();

        code = sqlite3_exec(db, sql.c_str(), userCallback, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int updateUser(const User &user) {
    sqlite3 *db;
    string sql = "UPDATE Users SET password = '" + string(user.password) + "', " +
                 "elo = " + to_string(user.elo) + " WHERE username = '" + string(user.username) +
                 "';";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int createMatchesTable() {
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

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int matchCallback(void *notUsed, int argc, char **argv, char **azColName) {
    if (argc < 7) {
        cerr << "> matchCallback(): Invalid number of columns" << endl;
        return SQLITE_ERROR;
    }

    string init1, init2;
    Match match;
    match.id = stoi(argv[0]);
    strcpy(match.player1.username, argv[1]);
    strcpy(match.player2.username, argv[2]);
    match.point1 = stoi(argv[5]);
    match.point2 = stoi(argv[6]);
    match.winner = stoi(argv[7]);
    init1 = argv[3];
    init2 = argv[4];
    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        match.init1[i / BOARD_SIZE][i % BOARD_SIZE] = static_cast<CellType>(init1[i] - '0');
        match.init2[i / BOARD_SIZE][i % BOARD_SIZE] = static_cast<CellType>(init2[i] - '0');
    }
    matchResults.push_back(match);
    return SQLITE_OK;
}

int insertMatch(Match &match) {
    string init1, init2;
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            init1 += to_string(match.init1[r][c]);
            init2 += to_string(match.init2[r][c]);
        }
    }

    sqlite3 *db;
    string sql = "INSERT INTO Matches(player1, player2, init1, init2, point1, point2, winner) "
                 "VALUES('" +
                 string(match.player1.username) + "', '" + string(match.player2.username) + "', '" +
                 init1 + "', '" + init2 + "', " + to_string(match.point1) + ", " +
                 to_string(match.point2) + ", " + to_string(match.winner) + ");";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        match.id = sqlite3_last_insert_rowid(db);
        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int getMatches(const User &user) {
    sqlite3 *db;
    string sql = "SELECT * FROM Matches WHERE player1='" + string(user.username) +
                 "' OR player2='" + string(user.username) + "';";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        matchResults.clear();

        code = sqlite3_exec(db, sql.c_str(), matchCallback, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int createMovesTable() {
    sqlite3 *db;
    string sql = "CREATE TABLE IF NOT EXISTS Moves("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                 "match_id INT NOT NULL, "
                 "player INT NOT NULL, "
                 "row INT NOT NULL, "
                 "col INT NOT NULL, "
                 "type INT NOT NULL);";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int moveCallback(void *notUsed, int argc, char **argv, char **azColName) {
    if (argc < 6) {
        cerr << "> moveCallback(): Invalid number of columns" << endl;
        return SQLITE_ERROR;
    }

    Move move;
    move.matchID = stoi(argv[1]);
    move.player = stoi(argv[2]);
    move.row = stoi(argv[3]);
    move.col = stoi(argv[4]);
    move.type = static_cast<CellType>(stoi(argv[5]));
    moveResults.push_back(move);
    return SQLITE_OK;
}

int insertMoves(const Match &match, const vector<Move> &values) {
    if (values.empty()) {
        return SQLITE_OK;
    }

    sqlite3 *db;
    string sql = "INSERT INTO Moves(match_id, player, row, col, type) VALUES ";
    sql += "(" + to_string(match.id) + ", " + to_string(values[0].player) + ", " +
           to_string(values[0].row) + ", " + to_string(values[0].col) + ", " +
           to_string(values[0].type) + ")";
    for (int i = 1; i < values.size(); i++) {
        sql += ", (" + to_string(match.id) + ", " + to_string(values[i].player) + ", " +
               to_string(values[i].row) + ", " + to_string(values[i].col) + ", " +
               to_string(values[i].type) + ")";
    }
    sql += ";";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}

int getMoves(int matchID) {
    sqlite3 *db;
    string sql = "SELECT * FROM Moves WHERE match_id=" + to_string(matchID) + ";";

    try {
        int code;
        char *errMsg = nullptr;

        code = sqlite3_open(databaseName, &db);
        if (code != SQLITE_OK) {
            cerr << "> Can't open database: " << sqlite3_errmsg(db) << endl;
            return code;
        }

        moveResults.clear();

        code = sqlite3_exec(db, sql.c_str(), moveCallback, nullptr, &errMsg);
        if (code != SQLITE_OK) {
            cerr << "> SQL error: " << errMsg << endl;
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
        return code;
    } catch (const exception &e) {
        cerr << "> Exception: " << e.what() << endl;
        return SQLITE_ERROR;
    }
}
