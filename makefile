sysmonitor: main.c sysmonitor.c sysmonitor.h
	gcc -pthread main.c sysmonitor.c -o sysmonitor

run: sysmonitor
	./sysmonitor

clean:
	rm -f sysmonitor
