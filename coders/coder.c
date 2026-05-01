#include "codexion.h"

static long get_key(t_coder *c)
{
    t_sim   *sim;

    sim = c->sim;
    if (sim->params.use_edf)
        return (c->last_compile_start + sim->params.time_to_burnout);
    return (now_ms());
}

static void get_dongle_indices(t_coder *c, int *first, int *second)
{
    int left;
    int right;
    int n;

    n = c->sim->params.n_coders;
    left = c->id - 1;
    right = c->id % n;
    if (left < right)
    {
        *first = left;
        *second = right;
    }
    else
    {
        *first = right;
        *second = left;
    }
}

void	release_dongles(t_sim *sim, int *first, int *second)
{
	release_dongle(&sim->dongles[*second], sim);
	release_dongle(&sim->dongles[*first], sim);
}

void	update_and_sleep(t_coder *c, t_sim *sim)
{
	c->last_compile_start = now_ms();
	c->compile_count++;
	usleep(sim->params.time_to_compile * 1000);
}

static void do_compile(t_coder *c)
{
    t_sim   *sim;
    int     first;
    int     second;
    long    key;

    sim = c->sim;
    get_dongle_indices(c, &first, &second);
    key = get_key(c);
    acquire_dongle(&sim->dongles[first], c, sim, key);
    if (sim_stopped(sim))
        return ;
    if (first != second)
    {
        acquire_dongle(&sim->dongles[second], c, sim, key);
        if (sim_stopped(sim))
        {
            release_dongles(sim, &first, &second);
            return ;
        }
    }
    log_state(sim, c->id, "is compiling");
    update_and_sleep(c, sim);
    if (first != second)
        release_dongle(&sim->dongles[second], sim);
    release_dongle(&sim->dongles[first], sim);
}

void	*coder_thread(void *arg)
{
    t_coder *c;
    t_sim   *sim;

    c = (t_coder *)arg;
    sim = c->sim;
    while (!sim_stopped(sim))
    {
        do_compile(c);
        if (sim_stopped(sim))
            break ;
        log_state(sim, c->id, "is debugging");
        usleep(sim->params.time_to_debug * 1000);
        if (sim_stopped(sim))
            break ;
        log_state(sim, c->id, "is refactoring");
        usleep(sim->params.time_to_refactor * 1000);
    }
    return (NULL);
}
