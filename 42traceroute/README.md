# 42traceroute

An IPv4 implementation of traceroute in C. It uses UDP probes and ICMP replies to display the network hops toward a destination.

## Installation

You need Make and a C11 compiler.

```bash
cd src
make
```

## Usage

From [`src/`](src/), use `--help` for command options or pass a hostname or an IPv4 address. Tracing requires permission to open a raw ICMP socket.

```bash
./ft_traceroute --help
./ft_traceroute 127.0.0.1
```
