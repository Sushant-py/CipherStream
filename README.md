# 📡 Project CipherStream: Secure WebRTC Broadcasting

**CipherStream** is a high-performance, low-latency real-time video streaming platform. Built entirely from scratch, it features a modern WebRTC frontend powered by a custom-engineered **C and Linux `epoll` WebSocket signaling server**. 

Unlike standard streaming projects that rely on heavy Node.js or Python frameworks, this system handles raw TCP socket management, TLS 1.3 encryption, bitwise WebSocket framing, and SQL database logging at the lowest system level.

---

### ✨ Key Features

* **Custom C Signaling Server:** A highly optimized backend built with POSIX TCP sockets, handling network routing without high-level frameworks.
* **$O(1)$ Event-Driven Concurrency:** Utilizes the Linux `epoll` kernel API to manage concurrent non-blocking connections efficiently on a single thread.
* **OpenSSL TLS 1.3 Encryption:** Wraps raw sockets in secure cryptographic tunnels using self-signed certificates, preventing Man-in-the-Middle (MITM) attacks.
* **Manual WebSocket Framing:** Implements strict RFC 6455 protocols, utilizing **SHA-1 hashing** for HTTP upgrade handshakes and **Bitwise XOR operations** to unmask payload frames.
* **Zero-Latency P2P Video:** Uses WebRTC and STUN servers to establish direct UDP media pipelines between clients, bypassing server bandwidth bottlenecks.
* **Persistent SQLite Auditing:** Automatically logs connection timestamps, socket statuses, and IP metadata to a lightweight, embedded SQLite database (`logs.db`).
* **Modern "Glassmorphism" UI:** A sleek, responsive dark-mode frontend featuring custom SVG iconography (such as dynamic mute/unmute audio toggles) and real-time state feedback.

---

### 🛠️ Tech Stack

* **Backend:** C, POSIX Sockets, Linux `epoll`
* **Security & Database:** OpenSSL, SQLite3
* **Frontend:** HTML5, CSS3, Vanilla JavaScript (WebRTC API)
* **Protocols:** TCP, UDP, WebRTC, WebSockets, TLS/SSL

---

### 🚀 Quick Start Guide (Linux / WSL)

Follow these steps to compile and run the project locally:

#### 1. Clean Slate (Ensure Port 8080 is Free)
```bash
killall -9 secure_server
