/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/24 12:46:24 by hbouzian          #+#    #+#             */
/*   Updated: 2026/04/24 12:46:25 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	i_am_head(t_dongle *d, t_coder *c)
{
	if (d->waiters.size == 0)
		return (0);
	return (pq_peek(&d->waiters).coder_id == c->id);
}

static int	cooldown_finished(t_dongle *d, t_sim *sim)
{
	if (d->released_at == 0)
		return (1);
	return (now_ms() - d->released_at
		>= sim->params.dongle_cooldown);
}

static void	make_deadline(struct timespec *ts, long ms)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	ts->tv_sec = tv.tv_sec + (tv.tv_usec / 1000 + ms) / 1000;
	ts->tv_nsec = ((tv.tv_usec / 1000 + ms) % 1000) * 1000000;
}

void	acquire_dongle(t_dongle *d, t_coder *c,
			t_sim *sim, long key)
{
	t_entry			e;
	struct timespec	deadline;

	e.coder_id = c->id;
	e.key = key;
	pthread_mutex_lock(&sim->order_mtx);
	e.order = sim->enqueue_order++;
	pthread_mutex_unlock(&sim->order_mtx);
	pthread_mutex_lock(&d->mtx);
	pq_push(&d->waiters, e);
	while (!sim_stopped(sim))
	{
		if (i_am_head(d, c) && cooldown_finished(d, sim)
			&& d->owner == -1)
			break ;
		make_deadline(&deadline, 2);
		pthread_cond_timedwait(&d->cond, &d->mtx, &deadline);
	}
	if (!sim_stopped(sim))
	{
		pq_pop(&d->waiters);
		d->owner = c->id;
	}
	pthread_mutex_unlock(&d->mtx);
	if (!sim_stopped(sim))
		log_state(sim, c->id, "has taken a dongle");
}

void	release_dongle(t_dongle *d, t_sim *sim)
{
	(void)sim;
	pthread_mutex_lock(&d->mtx);
	d->owner = -1;
	d->released_at = now_ms();
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mtx);
}
