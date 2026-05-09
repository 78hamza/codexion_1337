NAME     = codexion
TEST	 = test.sh
CC       = cc
CFLAGS   = -Wall -Wextra -Werror -pthread
SRCDIR   = coders
SRCS     = $(SRCDIR)/main.c    \
           $(SRCDIR)/init.c    \
           $(SRCDIR)/utils2.c \
           $(SRCDIR)/utils3.c \
           $(SRCDIR)/utils4.c \
           $(SRCDIR)/scheduler.c \
           $(SRCDIR)/utils.c   \
           $(SRCDIR)/pqueue.c  \
           $(SRCDIR)/dongle.c  \
           $(SRCDIR)/coder.c   \
           $(SRCDIR)/monitor.c
OBJS     = $(SRCS:.c=.o)

all:      $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(SRCDIR)/%.o: $(SRCDIR)/%.c $(SRCDIR)/codexion.h
	$(CC) $(CFLAGS) -c $< -o $@

run_test: $(NAME)
	./$(TEST)

clean:
	rm -f $(OBJS)

fclean:   clean
	rm -f $(NAME)

re:       fclean all

.PHONY:   all clean fclean re