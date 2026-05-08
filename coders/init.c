/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hamzabouzian <hamzabouzian@student.42.f    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/01 18:24:19 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/08 18:54:37 by hamzabouzia      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	is_valid_int(char *s)
{
	int	i;

	if (!s || !s[0])
		return (0);
	i = 0;
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
			return (0);
		i++;
	}
	return (1);
}

static int	parse_params(t_params *p, int ac, char **av)
{
	if (ac != 9)
		return (fprintf(stderr,
				"USAGE: codexion N ttb ttc ttd ttr ncr dc scheduler\n"), 1);
	if (!is_valid_int(av[1]) || !is_valid_int(av[2])
		|| !is_valid_int(av[3]) || !is_valid_int(av[4])
		|| !is_valid_int(av[5]) || !is_valid_int(av[5])
		|| !is_valid_int(av[6]) || !is_valid_int(av[7]))
		return (fprintf(stderr, "ERROR: Invalid arguments\n"), 1);
	if (strcmp(av[8], "fifo") != 0 && strcmp(av[8], "edf") != 0)
		return (fprintf(stderr,
				"ERROR: scheduler must fifo or edf in lower case!\n"), 1);
	p->n_coders = atoi(av[1]);
	p->time_to_burnout = atoi(av[2]);
	p->time_to_compile = atoi(av[3]);
	p->time_to_debug = atoi(av[4]);
	p->time_to_refactor = atoi(av[5]);
	p->n_compiles = atoi(av[6]);
	if (p->n_compiles == 0)
			return (fprintf(stderr, "n_compile must > 0!\n"), 1);
	p->dongle_cooldown = atoi(av[7]);
	if (strcmp(av[8], "edf") == 0)
		p->use_edf = 1;
	else if (strcmp(av[8], "fifo") == 0)
		p->use_edf = 0;
	return (0);
}

int	init_sim(t_sim *sim, int ac, char **av)
{
	int	i;

	memset(sim, 0, sizeof(t_sim));
	if (parse_params(&sim->params, ac, av) != 0)
		return (1);
	sim->coders = malloc(sim->params.n_coders * sizeof(t_coder));
	sim->dongles = malloc(sim->params.n_coders * sizeof(t_dongle));
	if (!sim->coders || !sim->dongles)
		return (fprintf(stderr, "ERROR: malloc failed.\n"), 1);
	pthread_mutex_init(&sim->order_mtx, NULL);
	pthread_mutex_init(&sim->sched_mtx, NULL);
	pthread_cond_init(&sim->sched_cond, NULL);
	pthread_mutex_init(&sim->log_mtx, NULL);
	pthread_mutex_init(&sim->stop_mtx, NULL);
	if (pq_init(&sim->sched_queue, sim->params.n_coders) != 0)
		return (fprintf(stderr, "ERROR: sched pq_init failed.\n"), 1);
	sim->active_coder = -1;
	i = 0;
	while (i < sim->params.n_coders)
	{
		if (init_entities(sim, i) != 0)
			return (1);
		i++;
	}
	return (0);
}

void	free_sim(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.n_coders)
	{
		pthread_mutex_destroy(&sim->dongles[i].mtx);
		pthread_cond_destroy(&sim->dongles[i].cond);
		pq_free(&sim->dongles[i].waiters);
		i++;
	}
	pthread_mutex_destroy(&sim->log_mtx);
	pthread_mutex_destroy(&sim->stop_mtx);
	pthread_mutex_destroy(&sim->order_mtx);
	pthread_mutex_destroy(&sim->sched_mtx);
	pthread_cond_destroy(&sim->sched_cond);
	pq_free(&sim->sched_queue);
	free(sim->coders);
	free(sim->dongles);
}
