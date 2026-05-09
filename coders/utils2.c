/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils2.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:30:00 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:30:47 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_dongle(t_sim *sim, int i)
{
	memset(&sim->dongles[i], 0, sizeof(t_dongle));
	pthread_mutex_init(&sim->dongles[i].mtx, NULL);
	pthread_cond_init(&sim->dongles[i].cond, NULL);
	sim->dongles[i].owner = -1;
	if (pq_init(&sim->dongles[i].waiters,
			sim->params.n_coders) != 0)
	{
		fprintf(stderr, "ERROR: pq_init failed.\n");
		return (1);
	}
	return (0);
}

int	init_entities(t_sim *sim, int i)
{
	memset(&sim->coders[i], 0, sizeof(t_coder));
	sim->coders[i].id = i + 1;
	sim->coders[i].sim = sim;
	if (init_dongle(sim, i) != 0)
		return (1);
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
