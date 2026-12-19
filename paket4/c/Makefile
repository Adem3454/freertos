CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2
SRC     = main.c sensor_proc.c flight_fsm.c telemetry.c sim_flight.c

saero_fc: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o saero_fc -lm

test: test_telemetry.c telemetry.c
	$(CC) $(CFLAGS) test_telemetry.c telemetry.c -o test_telemetry && ./test_telemetry

telemetri.txt: saero_fc
	./saero_fc > telemetri.txt

clean:
	rm -f saero_fc test_telemetry
