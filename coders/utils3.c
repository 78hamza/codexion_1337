/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils3.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:28:36 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:32:28 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	release_dongles(t_sim *sim, int *first, int *second)
{
	release_dongle(&sim->dongles[*second], sim);
	release_dongle(&sim->dongles[*first], sim);
}

void	update_and_sleep(t_coder *c, t_sim *sim)
{
	c->last_compile_start = now_ms();
	c->compile_count++;
	usleep(sim->params.time_to_compile * 1000);
}

int	acquire_second_dongle(t_coder *c,
				t_sim *sim, int first, int second)
{
	if (first == second)
		return (0);
	acquire_dongle(&sim->dongles[second], c, sim);
	if (sim_stopped(sim))
	{
		release_dongles(sim, &first, &second);
		return (1);
	}
	return (0);
}

void	make_deadline(struct timespec *ts, long ms)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	ts->tv_sec = tv.tv_sec
		+ (tv.tv_usec / 1000 + ms) / 1000;
	ts->tv_nsec = ((tv.tv_usec / 1000
				+ ms) % 1000) * 1000000;
}

void	init_entry(t_entry *e, t_coder *c)
{
	e->coder_id = c->id;
	e->key = 0;
	e->secondary_key = 0;
}
