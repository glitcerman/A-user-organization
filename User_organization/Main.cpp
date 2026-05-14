// Code représente un système de gestion d'utilisateurs

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstring>
#include "Classes.hpp"
#include "Functions.hpp"
#include "Storage.hpp"
#include "Network.hpp"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "../imgui/imgui.h"
#include "../imgui/backends/imgui_impl_glfw.h"
#include "../imgui/backends/imgui_impl_opengl3.h"

using namespace std;

#define print(x) cout << x << endl;

int main(void) {
    vector<A> users;
    vector<A>* users_ptr = &users;
    load_users(users_ptr, "users.txt");

    bool show_private = false;
    string current_user_pseudo = "";
    string operation_status = "";
    float status_timer = 0.0f;
    ChatNetwork chat_network;

    // GLFW init
    if (!glfwInit()) {
        cerr << "Error: Failed to initialize GLFW" << endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    GLFWwindow* window = glfwCreateWindow(800, 600, "User Manager", NULL, NULL);
    if (!window) {
        cerr << "Error: Failed to create GLFW window" << endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    if (glewInit() != GLEW_OK) {
        cerr << "Error: Failed to initialize GLEW" << endl;
        glfwTerminate();
        return -1;
    }

    // ImGui init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("User Manager");

        if (ImGui::Button("Add user")) {
            ImGui::OpenPopup("Add User");
        }
        if (ImGui::BeginPopupModal("Add User", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            static char pseudo[128] = "";
            static int level = 0;
            static char password[128] = "";
            ImGui::InputText("Pseudo", pseudo, 128);
            ImGui::InputInt("Level", &level);
            ImGui::InputText("Password", password, 128);
            if (ImGui::Button("Add")) {
                add_A(users_ptr, std::string(pseudo), level, std::string(password));
                memset(pseudo, 0, sizeof(pseudo));
                level = 0;
                memset(password, 0, sizeof(password));
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (ImGui::Button("Delete user")) {
            ImGui::OpenPopup("Delete User");
        }
        if (ImGui::BeginPopupModal("Delete User", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            static char pseudo[128] = "";
            ImGui::InputText("Pseudo to delete", pseudo, 128);
            if (ImGui::Button("Delete")) {
                delete_A(users_ptr, std::string(pseudo));
                memset(pseudo, 0, sizeof(pseudo));
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (ImGui::Button("Enter private area")) {
            ImGui::OpenPopup("Enter Private");
        }
        if (ImGui::BeginPopupModal("Enter Private", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            static char pseudo[128] = "";
            static char password[128] = "";
            ImGui::InputText("Pseudo", pseudo, 128);
            ImGui::InputText("Password", password, 128, ImGuiInputTextFlags_Password);
            if (ImGui::Button("Enter")) {
                bool found = false;
                for (auto& user : *users_ptr) {
                    if (user.pseudo == std::string(pseudo)) {
                        if (user.getPassword() == std::string(password)) {
                            show_private = true;
                            current_user_pseudo = user.pseudo;
                            ImGui::CloseCurrentPopup();
                        } else {
                            ImGui::Text("Wrong password");
                        }
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    ImGui::Text("User not found");
                }
                memset(pseudo, 0, sizeof(pseudo));
                memset(password, 0, sizeof(password));
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (ImGui::Button("Exit")) {
            save_users(users, "users.txt");
            glfwSetWindowShouldClose(window, true);
        }

        ImGui::End();

        if (show_private) {
            ImGui::Begin("Private Area");
            ImGui::Text("Welcome %s", current_user_pseudo.c_str());

            if (ImGui::Button("Create data")) {
                ImGui::OpenPopup("Create Data");
            }
            if (ImGui::BeginPopupModal("Create Data")) {
                static char file_name[128] = "";
                static char file_data[1024] = "";
                static string create_status = "";
                ImGui::InputText("File name##create", file_name, 128);
                ImGui::InputTextMultiline("Data##create", file_data, 1024, ImVec2(300, 150));
                if (ImGui::Button("Create")) {
                    for (auto& user : *users_ptr) {
                        if (user.pseudo == current_user_pseudo) {
                            user.create_data(std::string(file_name), std::string(file_data));
                            create_status = "File created successfully!";
                            break;
                        }
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    memset(file_name, 0, sizeof(file_name));
                    memset(file_data, 0, sizeof(file_data));
                    create_status = "";
                    ImGui::CloseCurrentPopup();
                }
                if (!create_status.empty()) {
                    ImGui::Text("%s", create_status.c_str());
                }
                ImGui::EndPopup();
            }

            if (ImGui::Button("Delete data")) {
                ImGui::OpenPopup("Delete Data");
            }
            if (ImGui::BeginPopupModal("Delete Data")) {
                static char file_name[128] = "";
                static string delete_status = "";
                ImGui::InputText("File name##delete", file_name, 128);
                if (ImGui::Button("Delete")) {
                    for (auto& user : *users_ptr) {
                        if (user.pseudo == current_user_pseudo) {
                            user.delete_data(std::string(file_name));
                            delete_status = "File deleted successfully!";
                            break;
                        }
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    memset(file_name, 0, sizeof(file_name));
                    delete_status = "";
                    ImGui::CloseCurrentPopup();
                }
                if (!delete_status.empty()) {
                    ImGui::Text("%s", delete_status.c_str());
                }
                ImGui::EndPopup();
            }

            if (ImGui::Button("Open data")) {
                ImGui::OpenPopup("Open Data");
            }
            if (ImGui::BeginPopupModal("Open Data")) {
                static char file_name[128] = "";
                static string open_status = "";
                static string file_content = "";
                ImGui::InputText("File name##open", file_name, 128);
                if (ImGui::Button("Open")) {
                    for (auto& user : *users_ptr) {
                        if (user.pseudo == current_user_pseudo) {
                            file_content = user.read_data(std::string(file_name));
                            open_status = "File opened successfully!";
                            break;
                        }
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    memset(file_name, 0, sizeof(file_name));
                    open_status = "";
                    file_content = "";
                    ImGui::CloseCurrentPopup();
                }
                if (!open_status.empty()) {
                    ImGui::Text("%s", open_status.c_str());
                }
                if (!file_content.empty()) {
                    ImGui::Separator();
                    ImGui::Text("File Content:");
                    ImGui::TextWrapped("%s", file_content.c_str());
                }
                ImGui::EndPopup();
            }

            if (ImGui::Button("Modify data")) {
                ImGui::OpenPopup("Modify Data");
            }
            if (ImGui::BeginPopupModal("Modify Data")) {
                static char file_name[128] = "";
                static char new_content[1024] = "";
                static string modify_status = "";
                ImGui::InputText("File name##modify", file_name, 128);
                ImGui::InputTextMultiline("New content##modify", new_content, 1024, ImVec2(300, 150));
                if (ImGui::Button("Modify")) {
                    for (auto& user : *users_ptr) {
                        if (user.pseudo == current_user_pseudo) {
                            user.modify_data(std::string(file_name), std::string(new_content));
                            modify_status = "File modified successfully!";
                            break;
                        }
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    memset(file_name, 0, sizeof(file_name));
                    memset(new_content, 0, sizeof(new_content));
                    modify_status = "";
                    ImGui::CloseCurrentPopup();
                }
                if (!modify_status.empty()) {
                    ImGui::Text("%s", modify_status.c_str());
                }
                ImGui::EndPopup();
            }

            if (ImGui::Button("Exit")) {
                show_private = false;
                chat_network.stop();
            }

            ImGui::Separator();
            ImGui::Text("Network Chat");
            static char chat_host[128] = "127.0.0.1";
            static int chat_port = 54000;
            static char chat_message[512] = "";
            static string chat_status = "";

            ImGui::InputText("Server IP", chat_host, 128);
            ImGui::InputInt("Port", &chat_port);
            if (!chat_network.isConnected()) {
                if (ImGui::Button("Host")) {
                    if (chat_network.host(static_cast<uint16_t>(chat_port), chat_status)) {
                        chat_status = "Hosting chat on port " + std::to_string(chat_port);
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Join")) {
                    if (chat_network.join(std::string(chat_host), static_cast<uint16_t>(chat_port), chat_status)) {
                        chat_status = "Connected to " + std::string(chat_host) + ":" + std::to_string(chat_port);
                    }
                }
            } else {
                if (ImGui::Button("Leave Chat")) {
                    chat_network.stop();
                    chat_status = "Disconnected from chat.";
                }
            }
            if (!chat_status.empty()) {
                ImGui::Text("%s", chat_status.c_str());
            }

            ImGui::BeginChild("ChatHistory", ImVec2(0, 180), true, ImGuiWindowFlags_HorizontalScrollbar);
            auto chat_messages = chat_network.getMessages();
            for (const auto& line : chat_messages) {
                ImGui::TextWrapped("%s", line.c_str());
            }
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
                ImGui::SetScrollHereY(1.0f);
            }
            ImGui::EndChild();

            ImGui::InputText("Message##chat", chat_message, 512);
            ImGui::SameLine();
            if (ImGui::Button("Send##chat")) {
                if (chat_network.isConnected()) {
                    chat_network.sendMessage(current_user_pseudo, std::string(chat_message));
                    memset(chat_message, 0, sizeof(chat_message));
                } else {
                    chat_status = "Not connected. Host or join a chat first.";
                }
            }

            ImGui::End();
        }

        ImGui::Render();
        glClearColor(0.1f, 0.2f, 0.4f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}