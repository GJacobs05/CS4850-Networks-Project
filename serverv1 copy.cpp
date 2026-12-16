// Gregory Jacobs
// Date: 10/17/2026
// Description: Server program for a simple chat application. This program listens for 
 //incoming connections from clients, allows users to login, create new users, send messages, and logout. 
// The program uses sockets for communication with clients. The program also performs 
// input validation to ensure that the user's input is valid before processing it. 
// The program uses the C++14 language standard.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include <signal.h>

// Define constants for server port, maximum pending connections, maximum line length,
// maximum message length, maximum username and password lengths, and minimum username 
// and password lengths
#define SERVER_PORT   10271
#define MAX_PENDING   5
#define MAX_LINE      256
#define MAX_MSG       256
#define MAX_USERNAME  32
#define MAX_PASSWORD  8
#define MIN_PASSWORD  4
#define MIN_USERNAME  3
#define MAX_CMD_LENGTH  8

// Logic to check if a user exists in a file
bool userExists(const char *user) {
    char buf[MAX_LINE];
    char storedUser[MAX_LINE];
    if(user == NULL){
        return false;
    }
    FILE *file = fopen("users.txt", "r");
    if(file == NULL){
        return false;
    }
    if(file){
        while(fgets(buf, MAX_LINE, file) != NULL) {
            if (sscanf(buf, "%32s", storedUser) == 1 && strcmp(storedUser, user) == 0) {
                fclose(file);
                return true;
            }
        }
    }
    fclose(file);
    return false;
    }

//creates a new user and adds it to the users.txt file
void createUser(const char *user, const char *pass) {
    // Implement your logic to create a new user
    // For example, add the user to a database or file
    if(user == NULL || pass == NULL){
        return;
    }
    FILE *file = fopen("users.txt", "a");
    if(file){
        fprintf(file, "%s %s\n", user, pass);
        fclose(file);
    }
}

int main() {
    signal(SIGPIPE, SIG_IGN); //helps with client quitting unexpectly
    // Create a socket
    int listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket < 0) {
        printf("Error creating socket\n");
        return 1;
    }
    int yes = 1;
    if (setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) {
        printf("setsockopt() failed.\n");
        close(listenSocket);
        return 1;
    }
    // Bind the socket
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY; // use local address
    addr.sin_port = htons(SERVER_PORT);
    //if the bind fails, print an error message and close the socket
    if (bind(listenSocket, (struct sockaddr*) &addr, sizeof(addr)) < 0) {
        printf("bind() failed.\n");
        close(listenSocket);
        return 1;
    }

    // Listen on the socket
    if (listen(listenSocket, MAX_PENDING) < 0) {
        printf("Error listening on socket.\n");
        close(listenSocket);
        return 1;
    }
    printf("My chat room server. Version One.\n");
    printf("\n");
    // Waits for Users and Accept connections
    while (1) {
        char buf[MAX_LINE + 64];
        char cmd[MAX_LINE], user[MAX_LINE], pass[MAX_LINE];
        char line[MAX_MSG + 64];
        char currentuser[MAX_USERNAME + 1];
        char msg[MAX_MSG + MAX_USERNAME + 8];
        currentuser[0] = '\0'; // Initialize to empty string
        bool login = false;
        int s = accept(listenSocket, NULL, NULL);
        if (s < 0) {
            printf("accept() error \n");
            continue;
        }
        // Parse client commands
        //ex) login Tom Tom11 to login-->cmd, Tom-->user, Tom11 -->password
        while (1) {
            cmd[0] = user[0] = pass[0] = '\0';
            int len = recv(s, line, sizeof(line) - 1, 0);
            if (len <= 0) {break;}
            line[len] = '\0';
            line[strcspn(line, "\r\n")] = '\0';
            int count = sscanf(line, "%255s %255s %255s", cmd, user, pass);
            if(count < 1) {
                send(s, "Invalid command format.\n", strlen("Invalid command format.\n"), 0);
                continue;
            }
            //handles newuser commands from Clients and checks for valid input
            //if valid, creates a new user and sends confirmation to client
            //otherwise, sends error message to client
            else if(strcmp(cmd, "newuser") == 0) {
                // Check if the command has the correct number of arguments
                if(login) {
                    send(s, "Denied. Please logout first.\n", strlen("Denied. Please logout first.\n"), 0);
                    continue;
                }
                if(count < 3) {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                    continue;
                }
                // Check if the username and password are valid
                if(strlen(user) < MIN_USERNAME || strlen(pass) < MIN_PASSWORD) {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                    continue;
                }
                //checks if the username and password exceed the maximum length
                else if(strlen(user) > MAX_USERNAME || strlen(pass) > MAX_PASSWORD) {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                    continue;
                }
                // Check if the user already exists
                if(userExists(user)) {
                    send(s, "Denied. User account already exists.\n", strlen("Denied. User account already exists.\n"), 0);
                    continue;
                }
                // If all checks pass, create the new user
                createUser(user, pass);
                printf("New user account created\n");
                send(s, "New user account created. Please login.\n", strlen("New user account created. Please login.\n"), 0);
            }
            //handles login commands from Clients and checks for valid input
            //if valid, sends confirmation to client
            //otherwise the server sends an error message to the client
            else if(strcmp(cmd, "login") == 0) {
                // Check if the command has the correct number of arguments
                if(login) {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                    continue;
                }
                if(count < 3) {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                    continue;
                }
                // Check if the username exists
                if(!userExists(user)) {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                    continue;
                }
                // attempts to open the users.txt file and checks 
                // if the provided username and password match any entry in the file
                FILE *file = fopen("users.txt", "r");
                bool validLogin = false;
                if(file){
                    while(fgets(buf, MAX_LINE, file) != NULL) {
                        char storedUser[MAX_LINE], storedPass[MAX_LINE];
                        sscanf(buf, "%255s %255s", storedUser, storedPass);
                        if(strcmp(storedUser, user) == 0 && strcmp(storedPass, pass) == 0) {
                            validLogin = true;
                            break;
                        }
                    }
                    fclose(file);
                }
                // Sends appropriate response to the client based on the login validation result
                if(validLogin) {
                    currentuser[0] = '\0'; // Clear previous user
                    strncpy(currentuser, user, MAX_USERNAME);
                    currentuser[MAX_USERNAME] = '\0';
                    login = true;
                    printf("%s login.\n", currentuser);
                    send(s, "login confirmed\n", strlen("login confirmed\n"), 0);
                } else {
                    send(s, "Denied. User name or password incorrect.\n", strlen("Denied. User name or password incorrect.\n"), 0);
                }
            }
            // handles the logout command from the client and sends
            // confirmation to the client before closing the connection
            else if(strcmp(cmd, "logout") == 0) {
                if(!login) {
                    send(s, "Denied. Please login first.\n", strlen("Denied. Please login first.\n"), 0);
                    continue;
                }
                if(count > 1) {
                    send(s, "Invalid command format. Usage: logout\n", strlen("Invalid command format. Usage: logout\n"), 0);
                    continue;
                }
                printf("%s logout\n", currentuser);
                int n = snprintf(msg, sizeof(msg), "%s %s\n", currentuser, "left.");
                send(s, msg, n, 0);
                login = false; // Mark as logged out
                break; // Exit the loop after sending logout command
            }
            // handles the send command from the client and checks for valid input
            // if valid, sends confirmation to client
            // otherwise the server sends an error message to the client
            else if(strcmp(cmd, "send") == 0 ) {
                // Check if the command has the correct number of arguments
                if(!login) {
                    send(s, "Denied. Please login first.\n", strlen("Denied. Please login first.\n"), 0);
                    continue;
                }
                if(count < 2) {
                    send(s, "Invalid command format. Usage: send <message>\n", strlen("Invalid command format. Usage: send <message>\n"), 0);
                    continue;
                }
                if(strlen(line + 5) > MAX_MSG) {
                    send(s, "Message is too long.\n", strlen("Message is too long.\n"), 0);
                    continue;
                }
                // sends the message to the client and sends confirmation to the client
                int n = snprintf(msg, sizeof(msg), "%s: %s\n", currentuser, line + 5);
                printf("%s: %s\n", currentuser, line + 5);
                send(s, msg, n, 0);
            }
            else {
                send(s, "Unknown command\n", strlen("Unknown command\n"), 0);
                continue;
            }    
        }
        close(s);
    }
    close(listenSocket);
    return 0;
}