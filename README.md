# Two-client C++ chat (Render + terminal clients)

This is an educational HTTP-based chat, not a raw TCP listener. Render Web Services expose HTTP(S); the two terminal clients use HTTPS requests to exchange messages.

## Server deployment
1. Push this folder to a GitHub repository.
2. Create a Render Web Service from the repository (Docker runtime).
3. In Render Environment, set `CHAT_PASSWORD` to a long random secret (at least 24 characters). Do not commit it.
4. Keep `IDLE_TIMEOUT_SECONDS=0` on Render. Render expects the service to remain available; exiting on idle can cause failed health checks/restarts. Set it to `60` only for local/self-hosted testing if you want the process to exit after 60 seconds with no active clients.
5. Deploy and copy the `https://...onrender.com` URL.

Only CLIENT-1 and CLIENT-2 are accepted. At most two clients can be connected simultaneously. Disconnected/stale client slots expire after 60 seconds. Message body is limited to 100 bytes (not necessarily 100 Unicode characters). Request bodies are capped at 4 KiB.

## Build terminal client (Linux)
Install dependencies:
    sudo apt update
    sudo apt install g++ cmake libcurl4-openssl-dev

Download nlohmann/json.hpp into a local `include/nlohmann/json.hpp`, then:
    g++ -std=c++17 client.cpp -Iinclude -lcurl -o client

Or use CMake after placing the header at `include/nlohmann/json.hpp`:
    cmake -S . -B build -DCMAKE_PREFIX_PATH=/usr
    cmake --build build

## Run two independent terminals
Terminal 1:
    ./client 1
Terminal 2:
    ./client 2

Each enters the Render HTTPS URL and the shared password. Type a message; `/quit` disconnects.

## Security notes
- HTTPS certificate verification is enabled in the client.
- Password is sent in an Authorization header, never in the URL.
- Server refuses to start without CHAT_PASSWORD.
- Two named client slots, 100-byte message limit, 4 KiB request cap, read/write timeouts, bounded message history, and stale-client expiry are implemented.
- This is still a learning service: a shared password is not per-user identity; no robust DDoS protection is implemented. Use Render/provider edge protections for volumetric attacks. Rate limiting and stronger per-client credentials are next improvements.
- The client polls once per second; avoid running many clients.
