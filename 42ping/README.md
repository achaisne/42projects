# 42ping

An IPv4 implementation of ping in C. It sends ICMP echo requests and reports replies, round-trip times, and packet loss.

## Installation

You need Linux, Make, and GCC.

```bash
cd src
make
```

## Usage

From [`src/`](src/), test the local loopback interface. The program needs permission to open a raw ICMP socket. Press Ctrl+C to stop it and display the summary.

```bash
./ft_ping 127.0.0.1
```
