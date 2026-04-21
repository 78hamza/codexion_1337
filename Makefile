NAME 	= codexion
CC 		= cc
CFLAGS 	= -Wall -Wextra -Werror
SRCDIR 	= coders
SRC 	= $(SRCDIR)/main.c		\
		  $(SRCDIR)/init.c		\
		  $(SRCDIR)/dongle.c	\
		  $(SRCDIR)/monitor.c	\
		  $(SRCDIR)/pqueue.c	\
		  $(SRCDIR)/logger.c	\
		  $(SRCDIR)/utils.c		\
OBJ = $(SRC:.c=.o)

all = $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) -o $(NAME)

$(SRCDIR)/%.o: $(SRCDIR)/%.c $(SRCDIR)/codexion.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re:	fclean all

.PHONY: all clean fclean re