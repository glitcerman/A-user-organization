#pragma once

#include "Classes.hpp"
#include <vector>

using namespace std;

vector<A> add_A(vector<A>* v,string pseudo, int level, string password) {
    v->emplace_back(pseudo, level, password);
    return *v;
}

vector<A> delete_A(vector<A>* v, string pseudo) {
    for (auto it = v->begin(); it != v->end(); ++it) {
        if (it->pseudo == pseudo) {
            v->erase(it);
            break;
        }
    }
    return *v;
}

vector<A> enter_private_A(vector<A>* v, string pseudo) {
    for (auto &user : *v) {
        if (user.pseudo == pseudo) {
            user.enter_private();
            break;
        }
    }
    return *v;
}