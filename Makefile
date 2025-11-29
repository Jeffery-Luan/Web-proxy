CC = gcc
CFLAGS = -Wall -Wextra -std=c99
OBJS = main.o proxy.o util.o cache.o

htproxy: $(OBJS)
	$(CC) $(CFLAGS) -o htproxy $(OBJS)

main.o: main.c proxy.h util.h cache.h
proxy.o: proxy.c proxy.h
util.o: util.c util.h
cache.o: cache.c cache.h proxy.h

clean:
	rm -f *.o htproxy
