# ChatRoom Version 1

CS 4850/7850 Computer Networks I, by Gregory Jacobs

A simple chat room made of two console programs that talk over TCP sockets:

- `serverv1.cpp` is the server. It listens for a client, handles accounts, and echoes messages back with the sender's name in front.
- `clientv1.cpp` is the client. It checks what you type, sends it to the server, and prints the server's reply.

Only one client is active at a time. When a client logs out or disconnects, the server keeps running and waits for the next one.

## Files

| File | Purpose |
|------|---------|
| `serverv1.cpp` | Server source code |
| `clientv1.cpp` | Client source code |
| `users.txt` | Stored accounts, one `name password` pair per line |

`users.txt` starts with these accounts:

```
Tom Tom11
David David22
Beth Beth33
```

New accounts made with `newuser` are added to the end of this file, so they are still there after the server restarts. The server looks for `users.txt` in the folder it is started from, so always start it from the folder that contains the file.

## Requirements

The programs use POSIX sockets (`sys/socket.h`, `unistd.h`, `netdb.h`), so they build on macOS and Linux as they are. They do not build with Visual Studio or MinGW on Windows without code changes. On Windows, run them inside WSL (see below).

You need a C++ compiler (`g++`) and two terminal windows.

## macOS

### 1. Install the compiler (once)

Open Terminal and check whether `g++` is already installed:

```
g++ --version
```

If it is not, install Apple's command line tools and follow the prompts:

```
xcode-select --install
```

### 2. Compile

In Terminal, go to the folder with the three files:

```
cd path/to/ChatRoom
g++ -Wall -o server serverv1.cpp
g++ -Wall -o client clientv1.cpp
```

This creates two programs named `server` and `client`. There should be no warnings.

### 3. Run

Use two Terminal windows, both in the same folder.

Window 1, start the server first:

```
./server
```

Window 2, then start the client:

```
./client 127.0.0.1
```

`127.0.0.1` is the address of your own computer. It is what you use when the client and server run on the same machine.

## Windows (using WSL)

WSL (Windows Subsystem for Linux) gives you a Linux terminal inside Windows, and the code builds there without changes.

### 1. Install WSL (once)

Open PowerShell as Administrator and run:

```
wsl --install
```

Restart the computer if it asks you to, then open **Ubuntu** from the Start menu and create a username and password when prompted.

### 2. Install the compiler (once)

In the Ubuntu window:

```
sudo apt update
sudo apt install g++
```

### 3. Get to your files

Your Windows drives appear under `/mnt`. For example, files in `C:\Users\you\ChatRoom` are at:

```
cd /mnt/c/Users/you/ChatRoom
```

If you have trouble running programs from a Windows folder, copy the three files into the Linux home folder (`cp serverv1.cpp clientv1.cpp users.txt ~/`) and work from `~`.

### 4. Compile and run

The commands are the same as on macOS:

```
g++ -Wall -o server serverv1.cpp
g++ -Wall -o client clientv1.cpp
```

Open a second Ubuntu window for the client (search for Ubuntu in the Start menu again, or press the `+` for a new tab in Windows Terminal). Go to the same folder in both windows.

Window 1:

```
./server
```

Window 2:

```
./client 127.0.0.1
```

## Using the chat room

Type these commands into the client. Commands are case-sensitive and use lowercase.

| Command | What it does |
|---------|--------------|
| `newuser UserID Password` | Creates an account. It does not log you in. |
| `login UserID Password` | Logs in with an existing account. |
| `send message` | Sends a message. The server replies with `UserID: message`. |
| `logout` | Logs out, closes the connection, and exits the client. |

Rules:

- A UserID is 3 to 32 characters, and a password is 4 to 8 characters. Both are case-sensitive and cannot contain spaces.
- A message is 1 to 256 characters and may contain spaces.
- While logged out you can only use `login` and `newuser`. While logged in you can only use `send` and `logout`.

### Example session

Client:

```
My chat room client. Version One.

newuser Mike Mike11
New user account created. Please login.
newuser Mike Mike11
Denied. User account already exists.
send
Denied. Please login first.
login Tom Tom12
Denied. User name or password incorrect.
login Tom Tom11
login confirmed
send Hello, is anybody out there?
Tom: Hello, is anybody out there?
send Bye for now
Tom: Bye for now
logout
Tom left.
```

Server:

```
My chat room server. Version One.

New user account created
Tom login.
Tom: Hello, is anybody out there?
Tom: Bye for now
Tom logout
```

## Stopping the programs

- The client exits by itself after `logout`. You can also press `Ctrl+D` to end it, or `Ctrl+C` to stop it.
- The server keeps running until you press `Ctrl+C` in its window.

## Troubleshooting

| Problem | Likely cause and fix |
|---------|----------------------|
| `Failed to connect.` | The server is not running, or it crashed. Start `./server` first, and make sure both programs were compiled from the same source (both use port 10271). |
| `bind() failed.` | The old server is still running. Press `Ctrl+C` in its window and start it again. |
| `Unknown command or invalid format` | Check the spelling. Commands must be lowercase, with single spaces between words. |
| Login never works for the starting accounts | Start the server from the folder that contains `users.txt`, and check that each line is `name password` with a space. |
| `command not found: g++` | Install the compiler (see the setup steps for your system). |
| Changes to the code have no effect | Recompile, and stop and restart the server so it runs the new build. |

## Changing the port

The port number is the `SERVER_PORT` line near the top of both `serverv1.cpp` and `clientv1.cpp`. The two values must match, and both programs must be recompiled after a change.