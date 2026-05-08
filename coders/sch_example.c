#include "codexion.h"

void	scheduler_enter(t_sim *sim, t_coder *c, long key)
{
	t_entry	e;

	e.coder_id = c->id;
	e.key = key;
	pthread_mutex_lock(&sim->order_mtx);
	e.order = sim->enqueue_order++;
	pthread_mutex_unlock(&sim->order_mtx);
	pthread_mutex_lock(&sim->sched_mtx);
	pq_push(&sim->sched_queue, e);
	while (!sim_stopped(sim))
	{
		if (sim->active_coder == -1
			&& pq_peek(&sim->sched_queue).coder_id == c->id)
		{
			pq_pop(&sim->sched_queue);
			sim->active_coder = c->id;
			break ;
		}
		pthread_cond_wait(&sim->sched_cond, &sim->sched_mtx);
	}
	pthread_mutex_unlock(&sim->sched_mtx);
}

void	scheduler_leave(t_sim *sim)
{
	pthread_mutex_lock(&sim->sched_mtx);
	sim->active_coder = -1;
	pthread_cond_broadcast(&sim->sched_cond);
	pthread_mutex_unlock(&sim->sched_mtx);
}