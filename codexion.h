/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 16:02:09 by atajima           #+#    #+#             */
/*   Updated: 2026/12/08 16:02:10 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <limits.h>
# include <sys/time.h>

# define SCH_FIFO 0
# define SCH_EDF 1

# define MSG_TAKE "has taken a dongle"
# define MSG_COMPILE "is compiling"
# define MSG_DEBUG "is debugging"
# define MSG_REFACTOR "is refactoring"
# define MSG_BURNOUT "burned out"

# define WAIT_STEP_MS 1
# define MONITOR_STEP_US 500
# define SLEEP_STEP_US 500

typedef struct s_req
{
	int		coder_id;
	long	key;
	long	ticket;
}	t_req;

typedef struct s_heap
{
	t_req	*data;
	int		size;
	int		cap;
}	t_heap;

typedef struct s_dongle
{
	pthread_mutex_t	lock;
	pthread_cond_t	cond;
	int				in_use;
	long			available_at;
	t_heap			queue;
}	t_dongle;

typedef struct s_config
{
	int		n_coders;
	long	t_burnout;
	long	t_compile;
	long	t_debug;
	long	t_refactor;
	int		n_compiles;
	long	t_cooldown;
	int		scheduler;
}	t_config;

typedef struct s_sim	t_sim;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	t_dongle		*first;
	t_dongle		*second;
	long			last_compile_start;
	int				compile_count;
	pthread_mutex_t	state_lock;
	t_sim			*sim;
}	t_coder;

struct s_sim
{
	t_config		cfg;
	long			start;
	int				stop;
	pthread_mutex_t	stop_lock;
	pthread_mutex_t	print_lock;
	long			next_ticket;
	pthread_mutex_t	ticket_lock;
	t_dongle		*dongles;
	t_coder			*coders;
	pthread_t		monitor;
};

/* codexion.c */
int		start_threads(t_sim *sim);
void	join_coders(t_sim *sim, int n);

/* parse.c */
int		args_validator(int argc, char **argv, t_config *configs);
int		check_digit(char **argv);
void	parse_args(char **argv, t_config *configs);

/* error_msg.c */
int		output_error_msg(char *msg, char *arg);
int		print_usage(void);

/* scheduler.c */
int		parse_scheduler(char *s);
long	scheduler_key(int scheduler, long deadline, long ticket);
void	enqueue_request(t_coder *c, long deadline);

/* init.c */
int		init_sim(t_sim *sim);
int		init_locks(t_sim *sim);
int		init_dongles(t_sim *sim);
int		init_one_dongle(t_dongle *d);

/* init_coders.c */
int		init_coders(t_sim *sim);
int		init_one_coder(t_sim *sim, int i);

/* cleanup.c */
void	destroy_locks(t_sim *sim, int n);
void	destroy_dongles(t_sim *sim, int n);
void	destroy_coders(t_sim *sim, int n);
void	cleanup_sim(t_sim *sim);

/* time.c */
long	get_time_ms(void);
void	smart_sleep(t_sim *sim, long ms);
void	make_timeout(struct timespec *ts, long ms);

/* log.c */
int		is_stopped(t_sim *sim);
void	set_stop(t_sim *sim);
void	print_log(t_coder *c, char *msg);
void	print_compile_start(t_coder *c);
void	announce_burnout(t_sim *sim, int id);

/* heap.c */
int		heap_init(t_heap *h, int cap);
void	heap_free(t_heap *h);
int		heap_push(t_heap *h, t_req req);
void	heap_pop(t_heap *h);
t_req	*heap_top(t_heap *h);

/* heap_utils.c */
int		req_less(t_req *a, t_req *b);
void	sift_up(t_heap *h, int i);
void	sift_down(t_heap *h, int i);
void	swap_req(t_req *a, t_req *b);

/* dongle.c */
int		request_dongles(t_coder *c);
int		wait_turn(t_coder *c);
int		can_take(t_coder *c);
void	take_both(t_coder *c);
void	release_dongles(t_coder *c);

/* coder.c */
void	*coder_routine(void *arg);
void	*solo_routine(t_coder *c);
int		do_compile(t_coder *c);
void	do_refactor(t_coder *c);

/* monitor.c */
void	*monitor_routine(void *arg);
int		check_coder(t_coder *c, int *all_done);

#endif
