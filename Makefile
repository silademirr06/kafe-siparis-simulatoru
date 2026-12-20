kafe_sim: kafe_sim.c
	gcc -Wall -Wextra -O2 -o kafe_sim kafe_sim.c

clean:
	rm -f kafe_sim
