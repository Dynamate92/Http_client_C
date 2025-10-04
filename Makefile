# Makefile pentru client http in c

CC = gcc
CFLAGS = -Wall -Wextra -g

# fisiere sursa
SRCS = client.c helper.c requests.c buffer.c parson.c
# obiecte generate
OBJS = $(SRCS:.c=.o)
# executabil
EXEC = client

# tinta implicita
all: $(EXEC)

# legare obiecte in executabil
$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# compilare fiecare .c in .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# stergere fisiere generate
clean:
	rm -f $(OBJS) $(EXEC)

.PHONY: all clean
