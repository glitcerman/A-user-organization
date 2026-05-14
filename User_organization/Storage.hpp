#pragma once

#include "Classes.hpp"
#include <fstream>
#include <vector>
#include <string>

using namespace std;

inline bool save_users(const vector<A>& users, const string& filename = "users.txt") {
    ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    for (const auto& user : users) {
        out << user.pseudo << ' ' << user.level << ' ' << user.getPassword() << '\n';
    }
    return true;
}

inline bool load_users(vector<A>* users, const string& filename = "users.txt") {
    ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    users->clear();
    string pseudo;
    int level;
    string password;
    while (in >> pseudo >> level >> password) {
        users->emplace_back(pseudo, level, password);
    }
    return true;
}