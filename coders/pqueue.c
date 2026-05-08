/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   pqueue.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hamzabouzian <hamzabouzian@student.42.fr>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/24 09:46:10 by hbouzian          #+#    #+#             */
/*   Updated: 2026/04/28 14:47:14 by hamzabouzian     ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	pq_init(t_pqueue *pq, int cap)
{
	pq->heap = malloc(sizeof(t_entry) * cap);
	if (!pq->heap)
		return (1);
	pq->size = 0;
	pq->capacity = cap;
	return (0);
}

void	pq_push(t_pqueue *pq, t_entry e)
{
	if (pq->size >= pq->capacity)
	{
		printf("PQ overflows.\n");
		return ;
	}
	pq->heap[pq->size] = e;
	pq->size++;
	sift_up(pq, pq->size - 1);
}

t_entry	pq_peek(t_pqueue *pq)
{
	if (pq->size == 0)
		return ((t_entry){0});
	return (pq->heap[0]);
}

void	pq_pop(t_pqueue *pq)
{
	if (pq->size == 0)
		return ;
	pq->size--;
	pq->heap[0] = pq->heap[pq->size];
	sift_down(pq, 0);
}

void	pq_free(t_pqueue *pq)
{
	free(pq->heap);
	pq->heap = NULL;
	pq->size = 0;
	pq->capacity = 0;
}
