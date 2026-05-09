/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:07:55 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:33:42 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static long	get_key(t_coder *c)
{
	t_sim	*sim;

	sim = c->sim;
	if (sim->params.use_edf)
	{
		return (c->last_compile_start
			+ sim->params.time_to_burnout);
	}
	return (now_ms());
}

static void	get_dongle_indices(t_coder *c, int *first, int *second)
{
	int	left;
	int	right;
	int	n;

	n = c->sim->params.n_coders;
	left = c->id - 1;
	right = c->id % n;
	if (left < right)
	{
		*first = left;
		*second = right;
	}
	else
	{
		*first = right;
		*second = left;
	}
}

static void	do_compile(t_coder *c)
{
	t_sim	*sim;
	int		first;
	int		second;

	sim = c->sim;
	get_dongle_indices(c, &first, &second);
	scheduler_enter(sim, c, get_key(c), now_ms());
	acquire_dongle(&sim->dongles[first], c, sim);
	if (sim_stopped(sim))
		return ;
	if (acquire_second_dongle(c, sim, first, second))
		return ;
	scheduler_leave(sim);
	log_state(sim, c->id, "is compiling");
	update_and_sleep(c, sim);
	if (first != second)
		release_dongle(&sim->dongles[second], sim);
	release_dongle(&sim->dongles[first], sim);
}

void	*coder_thread(void *arg)
{
	t_coder	*c;
	t_sim	*sim;

	c = (t_coder *)arg;
	sim = c->sim;
	while (!sim_stopped(sim))
	{
		do_compile(c);
		if (sim_stopped(sim))
			break ;
		log_state(sim, c->id, "is debugging");
		usleep(sim->params.time_to_debug * 1000);
		if (sim_stopped(sim))
			break ;
		log_state(sim, c->id, "is refactoring");
		usleep(sim->params.time_to_refactor * 1000);
	}
	return (NULL);
}
