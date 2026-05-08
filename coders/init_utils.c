#include "codexion.h"


int		init_entities(t_sim *sim, int i)
{
	memset(&sim->coders[i], 0, sizeof(t_coder));
	sim->coders[i].id = i + 1;
	sim->coders[i].sim = sim;
	memset(&sim->dongles[i], 0, sizeof(t_dongle));
	pthread_mutex_init(&sim->dongles[i].mtx, NULL);
	pthread_cond_init(&sim->dongles[i].cond, NULL);
	sim->dongles[i].owner = -1;
	if (pq_init(&sim->dongles[i].waiters,
			sim->params.n_coders) != 0)
		return (fprintf(stderr, "ERROR: pq_init failed.\n"), 1);
	return (0);
}

int	entry_less(t_entry a, t_entry b)
{
	if (a.key < b.key)
		return (1);
	if (a.key > b.key)
		return (0);
	return (a.secondary_key < b.secondary_key);
}
