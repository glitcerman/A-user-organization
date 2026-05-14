#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <sys/stat.h>
#include <errno.h>

using namespace std;

// Code représente un système de gestion d'utilisateurs

#include <iostream>
#include <string>
#include <vector>
#include <fstream>

using namespace std;

#define print(x) cout << x << endl;
#define CLEAR system("clear")

inline bool create_directory(const string& path) {
    return mkdir(path.c_str(), 0755) == 0 || (errno == EEXIST);
}

class A {
public:
    string pseudo;
    int level; // 0 = admin, 1 = mod, 2 = users

    A(string pseudo, int level, string password) : pseudo(pseudo), level(level), password(password) {
         if (password == "exit") {
            print("Invalid password, default password set (azerty)");
            this->password = "azerty";
        } else {
            this->password = password;
        }
        if (level < 0 || level > 2) {
            print("Invalid level, setting to 2 (users)");
            this->level = 2;
        }
        name = pseudo;
        last_name = "";
        data_path = "./data/" + name + "/";
        create_directory("./data/");
        create_directory(data_path);
    }

    bool enter_private() {
        print("Enter your password: ");
        string password;
        cin >> password;
        if (password == A::password) {
            print("Access granted");
            print("Welcome to your private area, " << pseudo << "!");
            print("1. Create data\n2. Delete data\n3. Open data\n4. Modify data\n5. Exit");
            int choice;
            cin >> choice;
            switch (choice) {
                case 1: {
                    print("Enter the name of the data to create: ");
                    string data_name;
                    cin >> data_name;
                    create_data(data_name);
                    CLEAR;
                    break;
                }
                case 2: {
                    print("Enter the name of the data to delete: ");
                    string data_name;
                    cin >> data_name;
                    delete_data(data_name);
                    CLEAR;
                    break;
                }
                case 3: {
                    print("Enter the name of the data to open: ");
                    string data_name;
                    cin >> data_name;
                    open_data(data_name);
                    CLEAR;
                    break;
                }
                case 4: {
                    print("Enter the name of the data to modify: ");
                    string data_name;
                    cin >> data_name;
                    modify_data(data_name);
                    CLEAR;
                    break;
                }
                case 5: {
                    CLEAR;
                    print("Exiting private area...");
                    return true;
                }
                default:
                    CLEAR;
                    print("Invalid choice");
                    
            }
            return true;
        } else if (password == "exit") {
            print("Exiting...");
            return false;
        } else {
            print("Access denied, please try again.");
            enter_private();
        }
        return false;
    }

    const string& getPassword() const {
        return password;
    }

private:

    string name;
    string last_name;
    string password;
    string data_path = "/" + name + "/" + last_name + "/";
    
    A(string name, string last_name, string password) : name(name),
    last_name(last_name) {
        if (password == "exit") {
            print("Invalid password, default password set (azerty)");
            this->password = "azerty";
        } else {
            this->password = password;
        }
        if (level < 0 || level > 2) {
            print("Invalid level, setting to 2 (users)");
            this->level = 2;
        }
    }

public:
    void create_data(string file_name, string data = "") {
        string path = data_path + file_name;
        ofstream file(data_path + file_name);
        if (file.is_open()) {
            if (!data.empty()) {
                file << data;
            }
            file.close();
            print("File created: " << path);
        } else {
            print("Error creating file: " << path);
        }
    }

    void delete_data(string file_name) {
        string path = data_path + file_name;
        if (remove(path.c_str()) == 0) {
            print("File deleted: " << path);
        } else {
            print("Error deleting file: " << path);
        }
    }

    void open_data(string file_name) {
        string path = data_path + file_name;
        ifstream file(path);
        if (file.is_open()) {
            print("File opened: " << path);
            file.close();
        } else {
            print("Error opening file: " << path);
        }
    }

    string read_data(string file_name) {
        string path = data_path + file_name;
        ifstream file(path);
        if (file.is_open()) {
            string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
            file.close();
            return content;
        } else {
            return "Error: File not found or cannot be opened.";
        }
    }

    void modify_data(string file_name) {
        modify_data(std::move(file_name), string());
    }

    void modify_data(string file_name, const string& data) {
        string path = data_path + file_name;
        ofstream file(path, ios::trunc);
        if (file.is_open()) {
            file << data;
            file.close();
            print("File modified: " << path);
        } else {
            print("Error modifying file: " << path);
        }
    }
};