#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <sys/time.h>
# include <stdlib.h>
# include <stdio.h>
# include <string.h>
# include <unistd.h>

// params
typedef struct	s_params
{
	int		n_coders;
	long	time_to_burnout;
	long	time_to_compile;
	long	time_to_debug;
	long	time_to_refactor;
	int		n_compiles;
	long	dongle_cooldown;
	int		use_edf;
}				t_params;

// priority queue entry
typedef struct	s_entry
{
	int		coder_id;
	long	key;
	long	secondary_key;
}				t_entry;

// min-heap priority queue
typedef struct	s_pqueue
{
	t_entry	*heap;
	int		size;
	int		capacity;
}				t_pqueue;

// forward declaration
typedef struct s_sim	t_sim;

// dongle
typedef struct	s_dongle
{
	pthread_mutex_t	mtx;
	pthread_cond_t	cond;
	int				owner;
	long			released_at;
	t_pqueue		waiters;
}				t_dongle;

// coder
typedef struct	s_coder
{
	int			id;
	pthread_t	thread;
	long		last_compile_start;
	int			compile_count;
	t_sim		*sim;
}				t_coder;

// simulation
struct			s_sim
{
	t_params		params;
	t_coder			*coders;
	t_dongle		*dongles;
	volatile int	stop;
	long			enqueue_order;
	pthread_mutex_t	log_mtx;
	pthread_mutex_t	stop_mtx;
	pthread_mutex_t	order_mtx;
	pthread_mutex_t	sched_mtx;
	pthread_cond_t	sched_cond;
	int				active_coder;
	t_pqueue		sched_queue;
	long			start_ms;
};

// utils.c
long	now_ms(void);
void	log_state(t_sim *sim, int id, const char *msg);
int		sim_stopped(t_sim *sim);
void    sift_up(t_pqueue *pq, int i);
void    sift_down(t_pqueue *pq, int i);

// pqueue.c
int		pq_init(t_pqueue *pq, int cap);
void	pq_push(t_pqueue *pq, t_entry e);
t_entry	pq_peek(t_pqueue *pq);
void	pq_pop(t_pqueue *pq);
void	pq_free(t_pqueue *pq);

// init.c
int		init_sim(t_sim *sim, int ac, char **av);
void	free_sim(t_sim *sim);

// dongle.c
void	acquire_dongle(t_dongle *d, t_coder *c, t_sim *sim);
void	release_dongle(t_dongle *d, t_sim *sim);

// coder.c
void	*coder_thread(void *arg);

// monitor.c
void	*monitor_thread(void *arg);

// init_utils.c
int		init_entities(t_sim *sim, int i);
int		entry_less(t_entry a, t_entry b);

void	scheduler_enter(t_sim *sim, t_coder *c, long key, long arrival);
void	scheduler_leave(t_sim *sim);

#endif