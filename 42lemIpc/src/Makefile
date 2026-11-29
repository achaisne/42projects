OBJ = \
	srcs/ai.o \
	srcs/game.o \
	srcs/initDisplayer.o \
	srcs/initPlayer.o \
	srcs/main.o \
	srcs/move.o \
	srcs/sharedMemory.o

all: lemipc

lemipc: $(OBJ)
	gcc -Wall -Wextra -Werror -Isrcs/include $^ -o $@

%.o: %.c
	gcc -Wall -Wextra -Werror -Isrcs/include -c $^ -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f lemipc

re: fclean lemipc

.PHONY: clean fclean re