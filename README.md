# Networking

This repository is a collection of C networking experiments using POSIX sockets. It is not a single application: the programs explore UDP message transfer, acknowledgements and retransmission, and a two-player Tic-Tac-Toe game over UDP or TCP.

## Repository layout

### `networks/make_it` — chunked message transfer

These programs read text from the terminal and send it as UDP datagrams. Messages are split into fixed-size chunks with sequence numbers; receivers send acknowledgements, and sender variants retry missing chunks after a timeout. The folder contains several iterations of the protocol, including stop-and-wait and sliding-window approaches, with different client/server roles and port settings.

### `networks/xoxo` — Tic-Tac-Toe over sockets

This folder contains two-player Tic-Tac-Toe prototypes. The server-side programs maintain a 3×3 board, alternate turns, validate moves, and check for wins or draws. Client programs send moves and display server messages or board updates. There are both UDP and TCP implementations, as well as multiple iterations of each.

## Building and running

There is no build system or shared configuration. Each `.c` file is a separate program and should be compiled individually with a C compiler, for example:

```sh
gcc -Wall -Wextra networks/xoxo/ser.c -o /tmp/xoxo-server
```

Run the selected server and client in separate terminals. Before pairing programs, check their source for the expected protocol, IP address, and port: these values are hard-coded and vary between iterations.

## Notes

- Several source files retain older implementations as commented-out code, so the active program is the uncommented code containing `main`.
- Compiled executables are also committed in the project folders. Prefer rebuilding from the corresponding `.c` source rather than relying on those binaries.
- These are experimental examples; some variants may be incomplete or may not interoperate with other files in the repository.
