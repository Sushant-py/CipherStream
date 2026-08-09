# 📡 CipherStream — Secure WebRTC Broadcasting

**Low-latency peer-to-peer video broadcasting platform built from scratch using C, Linux `epoll`, WebSockets, OpenSSL, SQLite, and WebRTC.**

CipherStream is a real-time communication system featuring a custom C-based WebSocket signaling server, event-driven network I/O, TLS-secured signaling, persistent connection logging, and browser-native WebRTC media streaming.

## Key Features

* **Custom C Signaling Server** — Implements TCP socket management and WebSocket signaling without high-level backend frameworks.
* **Event-Driven Networking** — Uses Linux `epoll` with non-blocking sockets for scalable concurrent connection handling.
* **Secure Signaling** — Integrates OpenSSL for TLS-secured WebSocket communication.
* **WebSocket Protocol Handling** — Implements HTTP upgrade handshakes, frame parsing, payload masking/unmasking, and RFC 6455 processing.
* **Peer-to-Peer Streaming** — Uses WebRTC with SDP, ICE, and STUN for low-latency audio/video communication.
* **Persistent Logging** — Uses SQLite to record connection and session metadata.
* **Modern Frontend** — Responsive HTML/CSS/JavaScript interface with real-time connection and media controls.

## Architecture

```text
                 ┌──────────────────┐
                 │   Broadcaster    │
                 │ HTML / WebRTC    │
                 └────────┬─────────┘
                          │
                     WSS Signaling
                          │
                          ▼
              ┌────────────────────────┐
              │   C Signaling Server   │
              │                        │
              │ POSIX Sockets          │
              │ Linux epoll            │
              │ WebSocket              │
              │ OpenSSL / TLS          │
              │ SQLite                 │
              └───────────┬────────────┘
                          │
                     WSS Signaling
                          │
                          ▼
                 ┌──────────────────┐
                 │      Viewer      │
                 │ HTML / WebRTC    │
                 └──────────────────┘

              WebRTC Peer-to-Peer Media
          Broadcaster ═══════════ Viewer
                    Audio / Video
```

The signaling server coordinates WebRTC negotiation, while the media stream is established directly between peers whenever network conditions allow.

## Technology Stack

| Layer         | Technology                   |
| ------------- | ---------------------------- |
| Backend       | C                            |
| Networking    | POSIX Sockets, Linux `epoll` |
| Signaling     | WebSocket                    |
| Security      | OpenSSL, TLS                 |
| Media         | WebRTC                       |
| NAT Traversal | STUN / ICE                   |
| Database      | SQLite3                      |
| Frontend      | HTML5, CSS3, JavaScript      |
| Platform      | Linux / WSL                  |

## Project Structure

```text
CipherStream/
├── main.c
├── database.c
├── database.h
├── broadcaster.html
├── viewer.html
├── cert.pem
├── key.pem
├── logs.db
└── README.md
```

## Build & Run

### Prerequisites

* Linux / WSL
* GCC
* OpenSSL
* SQLite3
* Chrome or Microsoft Edge
* Camera and microphone

Install dependencies on Ubuntu:

```bash
sudo apt update
sudo apt install build-essential libssl-dev libsqlite3-dev sqlite3 openssl
```

### Generate Development Certificate

```bash
openssl req -x509 -newkey rsa:2048 \
  -keyout key.pem \
  -out cert.pem \
  -days 365 \
  -nodes
```

### Compile

```bash
gcc main.c database.c -o secure_server \
  -lsqlite3 -lssl -lcrypto
```

### Start Server

```bash
./secure_server 8080 logs.db cert.pem key.pem
```

For local development, open:

```text
https://127.0.0.1:8080
```

Accept the browser warning for the self-signed certificate.

Then open the client files:

```bash
explorer.exe .
```

Launch:

```text
broadcaster.html
viewer.html
```

Allow camera/microphone access and start the broadcast.

## Database Verification

Connection metadata can be inspected using:

```bash
sqlite3 logs.db "SELECT * FROM logs;"
```

## Engineering Concepts Demonstrated

* Event-driven network programming
* Non-blocking I/O
* TCP socket programming
* Linux `epoll`
* WebSocket protocol implementation
* TLS/OpenSSL integration
* WebRTC signaling and negotiation
* SDP and ICE candidate exchange
* STUN-based connectivity
* SQLite database integration
* Real-time browser media APIs

## Security

The development environment uses a self-signed TLS certificate. Production deployment would require trusted certificates, authentication, authorization, rate limiting, secure secret management, connection controls, and TURN infrastructure where necessary.

## Future Improvements

* Multi-room broadcasting
* User authentication and authorization
* TURN server integration
* Screen sharing
* Stream recording
* Real-time monitoring and WebRTC statistics
* Production deployment and load testing

---

**CipherStream** demonstrates the design and implementation of a low-level, secure, event-driven signaling infrastructure for real-time WebRTC communication.
