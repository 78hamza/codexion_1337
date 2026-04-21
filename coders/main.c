#include "codexion.h"


int main(int ac, char **av)
{
	t_sim sim;

	if (init_sim(&sim, ac, av) != 0)
		return (1);
	sim.start_ms = now_ms();
	int i = 0;
	while (i < sim.params.n_coders)
	{
		sim.coders[i].last_compile_start = sim.start_ms;
		pthread_create(
			&sim.coders[i].thread,
			NULL,
			coder_thread,
			&sim.coders[i]
		);
		i++;
	}
	// monitor runs in main thread
	monitor_thread(&sim);
	i = 0;
	while (i < sim.params.n_coders)
		pthread_join(sim.coders[i++].thread, NULL);
	free_sim(&sim);
	return (0);
}
