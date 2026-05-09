/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:09:11 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:39:56 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

typedef struct s_params
{
	int		n_coders;
	long	time_to_burnout;
	long	time_to_compile;
	long	time_to_debug;
	long	time_to_refactor;
	int		n_compiles;
	long	dongle_cooldown;
	int		use_edf;
}	t_params;

typedef struct s_entry
{
	int		coder_id;
	long	key;
	long	secondary_key;
}	t_entry;

typedef struct s_pqueue
{
	t_entry	*heap;
	int		size;
	int		capacity;
}	t_pqueue;

typedef struct s_sim	t_sim;

typedef struct s_dongle
{
	pthread_mutex_t	mtx;
	pthread_cond_t	cond;
	int				owner;
	long			released_at;
	t_pqueue		waiters;
}	t_dongle;

typedef struct s_coder
{
	int			id;
	pthread_t	thread;
	long		last_compile_start;
	int			compile_count;
	t_sim		*sim;
}	t_coder;

typedef struct s_sim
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
}	t_sim;

long	now_ms(void);

void	log_state(t_sim *sim, int id, const char *msg);

int		sim_stopped(t_sim *sim);

void	sift_up(t_pqueue *pq, int i);

void	sift_down(t_pqueue *pq, int i);

int		pq_init(t_pqueue *pq, int cap);

void	pq_push(t_pqueue *pq, t_entry e);

t_entry	pq_peek(t_pqueue *pq);

void	pq_pop(t_pqueue *pq);

void	pq_free(t_pqueue *pq);

int		init_sim(t_sim *sim, int ac, char **av);

void	free_sim(t_sim *sim);

void	acquire_dongle(t_dongle *d, t_coder *c, t_sim *sim);

void	release_dongle(t_dongle *d, t_sim *sim);

void	*coder_thread(void *arg);

void	*monitor_thread(void *arg);

int		init_entities(t_sim *sim, int i);

int		entry_less(t_entry a, t_entry b);

void	scheduler_enter(t_sim *sim,
			t_coder *c, long key, long arrival);

void	scheduler_leave(t_sim *sim);

void	release_dongles(t_sim *sim, int *first, int *second);

void	update_and_sleep(t_coder *c, t_sim *sim);

int		acquire_second_dongle(t_coder *c,
			t_sim *sim, int first, int second);

void	make_deadline(struct timespec *ts, long ms);

void	init_entry(t_entry *e, t_coder *c);

int		is_valid_int(char *s);

int		check_args(char **av);

int		parse_scheduler(t_params *p, char *scheduler);

#endif