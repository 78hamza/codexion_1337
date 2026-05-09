/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:45:00 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:20:59 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	create_threads(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.n_coders)
	{
		sim->coders[i].last_compile_start = sim->start_ms;
		pthread_create(&sim->coders[i].thread, NULL,
			coder_thread, &sim->coders[i]);
		i++;
	}
}

static void	join_threads(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.n_coders)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

int	main(int ac, char **av)
{
	t_sim	sim;

	if (init_sim(&sim, ac, av) != 0)
		return (1);
	sim.start_ms = now_ms();
	create_threads(&sim);
	monitor_thread(&sim);
	join_threads(&sim);
	free_sim(&sim);
	return (0);
}
