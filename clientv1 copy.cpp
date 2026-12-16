//Name: Gregory Jacobs
//Date: 10/17/2026
//Description: Client program for a simple chat application. This program connects to a server, allows
//the user to login, create a new user, send messages, and logout. The program uses sockets for
//communication with the server. The program also performs input validation to ensure that the
//user's input is valid before sending it to the server. The program uses the C++14 language standard.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <signal.h>

// Define constants for server port, maximum line length, maximum username 
// and password lengths, and maximum command length
#define SERVER_PORT  10271 //
#define MAX_LINE      256
#define MAX_USERNAME  32
#define MAX_PASSWORD  8
#define MIN_PASSWORD  4
#define MIN_USERNAME  3
#define MAX_CMD_LENGTH  8
#define MAX_MSG 256

int main(int argc, char **argv) {
    signal(SIGPIPE, SIG_IGN); //helps with client quitting unexpectly

    if (argc < 2) {
        printf("\nUsage: client serverName\n");
        return 1;
    }
    // Translate the server name or IP address to resolved IP address
    unsigned int ipaddr;
    if (isalpha(argv[1][0])) {   // host address is a name  
        struct hostent* remoteHost = gethostbyname(argv[1]);
        if (remoteHost == NULL) {
            printf("Host not found\n");
            return 1;
        }
        memcpy(&ipaddr, remoteHost->h_addr, remoteHost->h_length);
    }
    else { // e.g., "127.0.0.1"
        ipaddr = inet_addr(argv[1]);
        if(ipaddr == INADDR_NONE) {
            printf("Invalid IP address\n");
            return 1;
        }
    }

    // Create a socket
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        printf("Error creating socket\n");
        return 1;
    }

    // Connect to server
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ipaddr;
    addr.sin_port = htons(SERVER_PORT);

    if (connect(s, (struct sockaddr*) &addr, sizeof(addr)) < 0) {
        printf("Failed to connect.\n");
        close(s);
        return 1;
    }
    // Set up buffers and variables for communication
    char buf[MAX_MSG + 64];
    char cmd[MAX_LINE], user[MAX_LINE], pass[MAX_LINE], line[MAX_MSG + 32];
    char out[MAX_LINE+16];
    bool login = false;

    printf("My chat room client. Version One.\n");
    printf("\n");

    // Send and receive data
    while(fgets(line, sizeof(line), stdin) != NULL){
        cmd[0] = user[0] = pass[0] = '\0'; // Clear previous command and arguments
        line[strcspn(line, "\r\n")] = '\0'; // strips newline characters from the input line
        int count = sscanf(line, "%255s %255s %255s", cmd, user, pass); // count number of arguments parsed
        // Validate command length
        if(strlen(cmd) > MAX_CMD_LENGTH) {
            printf("Command exceeds maximum length.\n");
            continue;
        }
        // Validate command format for login and newuser commands
        if(count < 3 && strcmp(cmd, "login") == 0) {
            printf("Invalid command format. Usage: login <username> <password>\n");
            continue;
        }
        // Validate command format for newuser command
        if(count < 3 && strcmp(cmd, "newuser") == 0) {
            printf("Invalid command format. Usage: newuser <username> <password>\n");
            continue;
        }
        // Check if the user is already logged in before allowing newuser command
        if(strcmp(cmd, "newuser") == 0 && login) {
            printf("Denied. Please logout first.\n");
            continue;
        }
         // Handle commands based on the parsed input: login
        if (count == 3 && strcmp(cmd, "login") == 0) {
            int n = snprintf(out, sizeof(out), "login %s %s\n", user, pass);
            //check if user is already logged in
            if(login) {
                printf("You are already logged in. Please logout first.\n");
                continue;
            }
            //check if username exceeds maximum length
            if(strlen(user) > MAX_USERNAME) {
                printf("Username exceeds maximum length.\n");
                continue;
            }
            //check if password exceeds maximum length
            if(strlen(pass) > MAX_PASSWORD) {
                printf("Password exceeds maximum length.\n");
                continue;
            }
            //check if username is too short
            if(strlen(user) < MIN_USERNAME) {
                printf("Username is too short.\n");
                continue;
            }
            //check if password is too short
            if(strlen(pass) < MIN_PASSWORD) {
                printf("Password is too short.\n");
                continue;
            }
            //check if the command is too long
            if(n >= (int)sizeof(out)) {
                printf("Command is too long.\n");
                continue;
            }
            // Send the login command to the server and wait for a response
            send(s, out, n, 0);
            int len = recv(s, buf, sizeof(buf)-1, 0);
            // Check if the server responded and print the response to the user
            if(len > 0) {
                buf[len] = '\0';
                printf("%s", buf);
                if(strncmp(buf, "login confirmed", 15) == 0){login = true;} // Set login to true if login is successful
            }
            // If the server did not respond, print an error message and exit the loop
            else {
                printf("The server failed to respond.\n");
                break;
            }
        }
        // Handle commands based on the parsed input: logout
        else if (count == 1 && strcmp(cmd, "logout") == 0) {
            int n = snprintf(out, sizeof(out), "logout\n");
            //check if the command is too long
            if(n >= (int)sizeof(out)) {
                printf("Command is too long.\n");
                continue;
            }
            //check if user is logged in
            if(!login) {
                printf("You are not logged in. Please login first.\n");
                continue;
            }
            // Send the logout command to the server and wait for a response
            send(s, out, n, 0);
            int len = recv(s, buf, sizeof(buf)-1, 0);
            // Check if the server responded and print the response to the user
            if(len > 0) {
                buf[len] = '\0';
                printf("%s", buf);
            }
            // If the server did not respond, print an error message and exit the loop
            else {
                printf("The server failed to respond.\n");
                break;
            }
            break; // Exit the loop after sending logout command
        }
        // Handle commands based on the parsed input: newuser
        else if (count == 3 && strcmp(cmd, "newuser") == 0) {
            int n = snprintf(out, sizeof(out), "newuser %s %s\n", user, pass);
            //check if username exceeds maximum length
            if(strlen(user) > MAX_USERNAME) {
                printf("Username exceeds maximum length.\n");
                continue;
            }
            //check if password exceeds maximum length
            if(strlen(pass) > MAX_PASSWORD) {
                printf("Password exceeds maximum length.\n");
                continue;
            }
            //check if username is too short
            if(strlen(user) < MIN_USERNAME) {
                printf("Username is too short.\n");
                continue;
            }
            //check if password is too short
            if(strlen(pass) < MIN_PASSWORD) {
                printf("Password is too short.\n");
                continue;
            }
            if(n >= (int)sizeof(out)) {
                printf("Command is too long.\n");
                continue;
            }
            // Send the newuser command to the server and wait for a response
            send(s, out, n, 0);
            int len = recv(s, buf, sizeof(buf)-1, 0);
            // Check if the server responded and print the response to the user
            if(len > 0) {
                buf[len] = '\0';
                printf("%s", buf);
            }
            // If the server did not respond, print an error message and exit the loop
            else {
                printf("The server failed to respond.\n");
                break;
            }
        }
        // Handle commands based on the parsed input: send
        else if (count >= 1 && strcmp(cmd, "send") == 0) {
            //check if user is logged in
            if(!login) {
                printf("Denied. Please login first.\n");
                continue;
            }
            //check if the command has the correct number of arguments
            if(count < 2) {
                printf("Invalid command format. Usage: send <message>\n");
                continue;
            }
            // makes sure " send *message*" is allowed
            const char *message = strstr(line, "send") + 4;
            message += strspn(message, " \t");
            //check if the message exceeds maximum length
            if(strlen(message) > MAX_MSG) {
                printf("Message exceeds maximum length.\n");
                continue;
            }
            // Send the send command to the server and wait for a response
            int n = snprintf(out, sizeof(out), "send %s\n", message);
            //check if the command is too long
            if (n >= (int)sizeof(out)) {
                printf("Message is too long.\n");
                continue;
            }
            send(s, out, n, 0);
            int len = recv(s, buf, sizeof(buf)-1, 0);
            // Check if the server responded and print the response to the user
            if(len > 0) {
                buf[len] = '\0';
                printf("%s", buf);
            }
            // If the server did not respond, print an error message and exit the loop
            else {
                printf("The server failed to respond.\n");
                break;
            }
        }
        // If the command is not recognized, print an error message
        else {
            printf("Unknown command or invalid format: %s\n", line);
        }
    }
    // Close the socket and exit the program when user logs out 
    // or if there is an error in communication with the server
    close(s);
    return 0;
}