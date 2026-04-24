/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/24 09:38:40 by hbouzian          #+#    #+#             */
/*   Updated: 2026/04/24 09:45:56 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	sift_up(t_pqueue *pq, int i)
{
	int		parent;
	t_entry	tmp;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (pq->heap[parent].key <= pq->heap[i].key)
			break ;
		tmp = pq->heap[parent];
		pq->heap[parent] = pq->heap[i];
		pq->heap[i] = tmp;
		i = parent;
	}
}

void	sift_down(t_pqueue *pq, int i)
{
	int		left;
	int		right;
	int		smallest;
	t_entry	tmp;

	while (1)
	{
		left = 2 * i + 1;
		right = 2 * i + 2;
		smallest = i;
		if (left < pq->size && pq->heap[left].key < pq->heap[smallest].key)
			smallest = left;
		if (right < pq->size && pq->heap[right].key < pq->heap[smallest].key)
			smallest = right;
		if (smallest == i)
			break ;
		tmp = pq->heap[smallest];
		pq->heap[smallest] = pq->heap[i];
		pq->heap[i] = tmp;
		i = smallest;
	}
}

long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((long)tv.tv_sec * 1000 + tv.tv_usec / 10000);
}

void	log_state(t_sim *sim, int id, const char *msg)
{
	long	ts;

	pthread_mutex_lock(&sim->log_mtx);
	ts = now_ms() - sim->start_ms;
	printf("%ld %d %s\n", ts, id, msg);
	pthread_mutex_unlock(&sim->log_mtx);
}

int	sim_stopped(t_sim *sim)
{
	int	s;

	pthread_mutex_lock(&sim->stop_mtx);
	s = sim->stop;
	pthread_mutex_unlock(&sim->stop_mtx);
	return (s);
}
