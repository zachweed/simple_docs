ssps: ssps.o
	cc -Wall -Wextra -g client.c client_pool.c colorlib.c server.c socklib.c ssps.c cursor.c screen.c -o ssps -lncurses

sspc: sspc.o
	cc -Wall -Wextra -g sspc.c client.c client_pool.c colorlib.c server.c socklib.c cursor.c screen.c -o sspc -lncurses

clean:
	rm -rf ssps sspc