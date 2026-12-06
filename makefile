CFLAGS = $(shell pkg-config --cflags gtk4) -Wall -Wextra
LIBS   = $(shell pkg-config --libs gtk4)

task-manager: main.c
	gcc $(CFLAGS) -o task-manager.out main.c $(LIBS)

clean:
	rm -f task-manager

.PHONY: clean
