# 42lemIpc

A multiplayer terminal game in which separate processes coordinate through System V shared memory, semaphores, and message queues. A separate process displays the board.

## Installation

You need GCC, Make, Python 3, and a Unix-like system with System V IPC support.

```bash
cd src
make
```

## Usage

From [`src/`](src/) after building, launch a match with three teams and four players per team:

```bash
python3 launch.py 3 4
```
