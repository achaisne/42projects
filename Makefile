NAME := ft_traceroute
CC := cc
CFLAGS := -Wall -Wextra -Werror -std=c11
INCLUDES := -Iinclude
SRCS := \
	src/main.c \
	src/args.c \
	src/resolve.c \
	src/traceroute.c \
	src/probe.c \
	src/timing.c \
	src/output.c

OBJS := $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
