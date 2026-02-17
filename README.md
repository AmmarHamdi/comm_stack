# CommStack — Production C++ TLS Client/Server

A cross-platform, enterprise-grade C++ communication stack built on Boost.Asio + OpenSSL.

## Architecture

```
Application Layer  (IClient / IServer — no Boost dependency)
    │
Communication API  (TlsClient / TlsServer)
    │
Connection Layer   (HeartbeatManager / ReconnectPolicy)
    │
Transport Layer    (AsioTlsClient / AsioTlsServer / TlsSession)  ← Boost.Asio contained here
    │
Message Layer      (MessageFramer / MessageSerializer / MessageValidator)
    │
Boost.Asio + OpenSSL
```

## Prerequisites

- CMake ≥ 3.22
- C++17 compiler (GCC 9+, Clang 10+, MSVC 2019+)
- OpenSSL (system-installed or via `OPENSSL_ROOT_DIR`)
- Boost sources in `external_lib/boost/` (from corporate artifactory)
- Ninja (Linux) or Visual Studio 17 (Windows)

## Step 1 — Build Boost (once, before CMake)

**Linux (Red Hat):**
```bash
bash scripts/build_boost_linux.sh
```

**Windows (PowerShell, run as Administrator):**
```powershell
.\scripts\build_boost_windows.ps1
```

Boost will be installed into:
- `external_lib/boost/install/linux/`
- `external_lib/boost/install/windows/`

## Step 2 — Prepare third_party (Windows offline only)

On a networked machine, clone cxxopts once and commit it:
```bash
git clone --depth=1 -b v3.1.1 https://github.com/jarro2783/cxxopts third_party/cxxopts
```

On Linux, CMake will fetch it automatically if not present.

## Step 3 — Configure & Build

**Linux Server:**
```bash
cmake --preset linux-release
cmake --build build/linux-release
```

**Windows Client:**
```powershell
cmake --preset windows-release
cmake --build build\windows-release --config Release
```

**Debug build:**
```bash
cmake --preset linux-debug
cmake --build build/linux-debug
```

## Step 4 — Generate TLS Certificates (development only)

```bash
# CA
openssl genrsa -out ca.key 4096
openssl req -new -x509 -days 3650 -key ca.key -out ca.crt -subj "/CN=DevCA"

# Server
openssl genrsa -out server.key 2048
openssl req -new -key server.key -out server.csr -subj "/CN=localhost"
openssl x509 -req -days 365 -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt
```

## Running

**Server (Linux):**
```bash
./build/linux-release/apps/server/comm_server \
    --port 8443 \
    --cert server.crt \
    --key  server.key \
    --ca   ca.crt
```

**Client (Windows):**
```
comm_client.exe --host 192.168.1.100 --port 8443 --ca ca.crt
```

## Running Tests

```bash
cmake --preset linux-debug
cmake --build build/linux-debug
ctest --test-dir build/linux-debug --output-on-failure
```

## Key Design Decisions

| Decision | Rationale |
|---|---|
| Boost contained in `transport/` layer | Application code has zero Boost dependency |
| Pimpl in `AsioTlsClient` | Prevents Boost headers from leaking into public headers |
| Static Boost linking | Eliminates runtime `.so` dependency; simpler deployment |
| POD messages with CRC32 | Deterministic, language-agnostic wire format |
| Exponential backoff reconnect | Avoids thundering herd on server restart |
| TCP + TLS keepalive | Two-layer liveness detection: OS TCP + application heartbeat |

## Directory Structure

```
external_lib/boost/          Boost sources (from artifactory) + install/
third_party/cxxopts/         Pre-placed on Windows; fetched on Linux
scripts/                     build_boost_linux.sh, build_boost_windows.ps1
cmake/                       BoostConfig, ThirdParty, CompilerOptions
src/api/                     Public interfaces (IClient, IServer, Message, …)
src/message/                 Framing, serialization, validation
src/transport/               Boost.Asio internals (never exposed)
src/connection/              Heartbeat, reconnect policy
src/comm/                    TlsClient / TlsServer (IClient/IServer impls)
apps/client/                 Windows client entry point
apps/server/                 Linux server entry point
tests/                       Unit + integration tests (GTest)
```
