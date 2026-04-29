NAME     = codexion
CC       = cc
CFLAGS   = -Wall -Wextra -Werror -pthread
SRCDIR   = coders
SRCS     = $(SRCDIR)/main.c    \
           $(SRCDIR)/init.c    \
           $(SRCDIR)/utils.c   \
           $(SRCDIR)/pqueue.c  \
           $(SRCDIR)/dongle.c  \
           $(SRCDIR)/coder.c   \
           $(SRCDIR)/monitor.c
OBJS     = $(SRCS:.c=.o)

all:      $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) -fsanitize=address -g $(OBJS) -o $(NAME)

$(SRCDIR)/%.o: $(SRCDIR)/%.c $(SRCDIR)/codexion.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean:   clean
	rm -f $(NAME)

re:       fclean all

.PHONY:   all clean fclean re