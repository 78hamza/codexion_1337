#ifndef CODEXION_H
# define CODEXION_H

#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <sys/time.h>
#include <stdio.h>


// params
typedef struct s_params
{
    int     n_coders;
    long    time_to_burnout;
    long    time_to_compile;
    long    time_to_debug;
    long    time_to_refactor;
    int     n_compiles;
    long    dongle_cooldown;
    int     use_edf; // 0=fifo, 1=edf
}           t_params;


// entry queue order
typedef struct s_entry
{
    int     coder_id;
    long    key;
}   t_entry;


// min-heap priority queue
typedef struct s_pqueue
{
    t_entry *heap;
    int     size;
    int     capacity;
}           t_pqueue;


// dongle
typedef struct s_dongle
{
    pthread_mutex_t mtx;
    pthread_cond_t  cond;
    int             owner;
    int             released_at;
    int             waiters;
}                   t_dongle;


typedef struct  s_sim t_sim;


// coder (one thread each)
typedef struct s_coder
{
    int         id;
    pthread_t   thread;
    long        last_compile_start;
    int         compile_count;
    t_sim       *sim;
}               t_coder;


// simulation (shared state)
typedef struct s_sim
{
    t_params        params;
    t_coder         *coders;
    t_dongle        *dongles;
    volatile int    stop;
    pthread_mutex_t log_mtx;
    pthread_mutex_t stop_mtx;
    long            start_ms;
};


// function prototypes
long	now_ms(void);
void	log_state(t_sim *sim, int id, const char *msg);
int		sim_stopped(t_sim *sim);

int		pq_init(t_pqueue *pq, int cap);
void	pg_push(t_pqueue *pq, t_entry e);
t_entry	pq_peek(t_pqueue *pq);
void	pq_pop(t_pqueue *pq);
void	pq_free(t_pqueue *pq);

void    sift_up(t_pqueue *pq, int i);
void    sift_down(t_pqueue *pq, int i);

int		init_sim(t_sim *sim, int ac, char **av);
void	free_sim(t_sim *sim);
void	acquire_dongle(t_dongle *d, t_coder *c, t_sim *sim, long key);
void	release_dongle(t_dongle *d, t_sim *sim);
void	*coder_thread(void *arg);
void	*monitor_thread(void *arg);

#endif