#include "codexion.h"

static int	all_done(t_sim *sim)
{
	int	i;

	if (sim->params.n_compiles == 0)
		return (0);
	i = 0;
	while (i < sim->params.n_coders)
	{
		if (sim->coders[i].compile_count < sim->params.n_compiles)
			return (0);
		i++;
	}
	return (1);
}

static	void	set_stop(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mtx);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->stop_mtx);
}

void	*monitor_thread(void *arg)
{
	t_sim	*sim;
	int		i;
	long	elapside;

	sim = (t_sim *)arg;
	while (!sim_stopped(sim))
	{
		if (all_done(sim))
		{
			set_stop(sim);
			break ;
		}
		i = 0;
		while (i < sim->params.n_coders)
		{
			elapside = now_ms() - sim->coders[i].last_compile_start;
			if (elapside > sim->params.time_to_burnout)
			{
				log_state(sim, sim->coders[i].id, "burned out");
				set_stop(sim);
				return (NULL);
			}
			i++;
		}
		usleep(1000);
	}
	return (NULL);
}
