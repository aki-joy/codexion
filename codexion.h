/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 16:02:09 by atajima           #+#    #+#             */
/*   Updated: 2026/12/15 15:39:28 by atajima          ###   ########.fr       */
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

# define WAIT_STEP_US 500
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
	pthread_mutex_t	table_lock;
	t_dongle		*dongles;
	t_coder			*coders;
	pthread_t		monitor;
};

int		args_validator(int argc, char **argv, t_config *configs);

int		output_error_msg(char *msg, char *arg);
int		print_usage(void);

int		parse_scheduler(char *s);
t_req	new_request(t_coder *c, long deadline);

int		init_sim(t_sim *sim);

int		init_coders(t_sim *sim);

void	destroy_locks(t_sim *sim, int n);
void	destroy_dongles(t_sim *sim, int n);
void	destroy_coders(t_sim *sim, int n);
void	cleanup_sim(t_sim *sim);

long	get_time_ms(void);
void	smart_sleep(t_sim *sim, long ms);

int		is_stopped(t_sim *sim);
void	set_stop(t_sim *sim);
void	print_log(t_coder *c, char *msg);
void	print_compile_start(t_coder *c);
void	announce_burnout(t_sim *sim, int id);

int		heap_init(t_heap *h, int cap);
void	heap_free(t_heap *h);
int		heap_push(t_heap *h, t_req req);
t_req	*heap_top(t_heap *h);

void	sift_up(t_heap *h, int i);
void	sift_down(t_heap *h, int i);
void	heap_remove(t_heap *h, int coder_id);

int		request_dongles(t_coder *c);
void	release_dongles(t_coder *c);

void	*coder_routine(void *arg);

void	*monitor_routine(void *arg);

#endif
