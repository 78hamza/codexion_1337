#include "codexion.h"

/*
** all_done — returns 1 if every coder has reached the required compile count
*/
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

/*
** set_stop — set the global stop flag under its mutex
*/
static void	set_stop(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mtx);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->stop_mtx);
}

/*
** monitor_thread — checks burnout and completion every 1ms
**
** burnout condition: now - last_compile_start > time_to_burnout
** completion condition: all coders >= n_compiles
**
** must detect burnout within 10ms of actual deadline
*/
void	*monitor_thread(void *arg)
{
	t_sim	*sim;
	int		i;
	long	elapsed;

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
			elapsed = now_ms() - sim->coders[i].last_compile_start;
			if (elapsed > sim->params.time_to_burnout)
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
