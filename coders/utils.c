#include "codexion.h"

void    sift_up(t_pqueue *pq, int i)
{
    int     parent;
    t_entry tmp;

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

void    sift_down(t_pqueue *pq, int i)
{
    int     left;
    int     right;
    int     smallest;
    t_entry tmp;

    while (1)
    {
        left = (i * 2) + 1;
        right = (i * 2) + 2;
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
