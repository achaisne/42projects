OBJ = \
	srcs/ai.o \
	srcs/game.o \
	srcs/initDisplayer.o \
	srcs/initPlayer.o \
	srcs/main.o \
	srcs/move.o \
	srcs/sharedMemory.o

all: submodule lemipc

submodule:
	git submodule update --init --recursive

lemipc: $(OBJ)
	make -C srcs/42libft/
	gcc -Wall -Wextra -Werror -Isrcs/include $^ -Lsrcs/42libft/ft_printf/ -lftprintf -o $@

%.o: %.c
	gcc -Wall -Wextra -Werror -Isrcs/include -c $^ -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f lemipc

re: fclean lemipc

.PHONY: clean fclean re