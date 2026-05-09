/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:48:00 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:19:01 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	all_done(t_sim *sim)
{
	int	i;

	if (sim->params.n_compiles == 0)
		return (0);
	i = 0;
	while (i < sim->params.n_coders)
	{
		if (sim->coders[i].compile_count
			< sim->params.n_compiles)
			return (0);
		i++;
	}
	return (1);
}

static void	set_stop(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mtx);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->stop_mtx);
	pthread_mutex_lock(&sim->sched_mtx);
	pthread_cond_broadcast(&sim->sched_cond);
	pthread_mutex_unlock(&sim->sched_mtx);
}

static int	has_burned_out(t_sim *sim, int i)
{
	if ((now_ms() - sim->coders[i].last_compile_start)
		> sim->params.time_to_burnout)
	{
		log_state(sim, sim->coders[i].id, "burned out");
		set_stop(sim);
		return (1);
	}
	return (0);
}

static int	check_burnout(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.n_coders)
	{
		if (has_burned_out(sim, i))
			return (1);
		i++;
	}
	return (0);
}

void	*monitor_thread(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	while (!sim_stopped(sim))
	{
		if (all_done(sim))
		{
			set_stop(sim);
			break ;
		}
		if (check_burnout(sim))
			return (NULL);
		usleep(1000);
	}
	return (NULL);
}
