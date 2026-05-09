/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:55:00 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:19:51 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	fill_entry(t_entry *e, t_coder *c,
				long key, long arrival)
{
	e->coder_id = c->id;
	e->key = key;
	e->secondary_key = arrival;
}

static int	can_run(t_sim *sim, t_coder *c)
{
	return (sim->active_coder == -1
		&& pq_peek(&sim->sched_queue).coder_id == c->id);
}

void	scheduler_enter(t_sim *sim, t_coder *c,
			long key, long arrival)
{
	t_entry	e;

	fill_entry(&e, c, key, arrival);
	pthread_mutex_lock(&sim->sched_mtx);
	pq_push(&sim->sched_queue, e);
	while (!sim_stopped(sim))
	{
		if (can_run(sim, c))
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
