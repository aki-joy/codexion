NAME	= codexion
CC		= cc
CFLAGS	= -Wall -Wextra -Werror -pthread

SRCS	= codexion.c parse.c error_msg.c scheduler.c
OBJS	= $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(OBJS): codexion.h

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
