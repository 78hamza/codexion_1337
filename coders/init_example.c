#include "codexion.h"

/*
** now_ms — current wall-clock time in milliseconds
** every timestamp in the project goes through here
*/
long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((long)tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

/*
** sim_stopped — thread-safe read of the stop flag
** always use this, never read sim->stop directly
*/
int	sim_stopped(t_sim *sim)
{
	int	s;

	pthread_mutex_lock(&sim->stop_mtx);
	s = sim->stop;
	pthread_mutex_unlock(&sim->stop_mtx);
	return (s);
}

/*
** log_state — the ONLY function that writes to stdout
** locks log_mtx so no two lines ever interleave
** format: "timestamp_ms X msg\n"
*/
void	log_state(t_sim *sim, int id, const char *msg)
{
	long	ts;

	pthread_mutex_lock(&sim->log_mtx);
	ts = now_ms() - sim->start_ms;
	printf("%ld %d %s\n", ts, id, msg);
	pthread_mutex_unlock(&sim->log_mtx);
}