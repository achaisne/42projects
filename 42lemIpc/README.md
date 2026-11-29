# 42lemIpc

A multiplayer terminal game in which separate processes coordinate through System V shared memory, semaphores, and message queues. A separate process displays the board.

## Installation

You need Git, GCC, Make, System V IPC support, and Python 3 for the launcher.

The original `usercrixus/42libft` submodule is currently unavailable. If you have access to a copy containing commit `b26481d07e86a56ccd07c2c6ce3fae0d2d03eca7`, set its URL in the repository root's `.gitmodules`. From the repository root, run:

```bash
git submodule sync
git submodule update --init
make -C 42lemIpc/src
```

## Usage

From [`src/`](src/) after building, launch a match with three teams and four players per team:

```bash
python3 launch.py 3 4
```
