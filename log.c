/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akihiro <akihiro@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 01:21:55 by atajima           #+#    #+#             */
/*   Updated: 2026/12/06 15:31:24 by akihiro          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	is_stopped(t_sim *sim)
{
	int	stopped;

	pthread_mutex_lock(&sim->stop_lock);
	stopped = sim->stop;
	pthread_mutex_unlock(&sim->stop_lock);
	return (stopped);
}
void	set_stop(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_lock);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->stop_lock);
}
void	print_log(t_coder *c, char *msg)
{
	t_sim	*sim;
	long	ts;

	sim = c->sim;
	pthread_mutex_lock(&sim->print_lock);
	if (!is_stopped(sim))
	{
		ts = get_time_ms() - sim->start;
		printf("%ld %d %s\n", ts, c->id, msg);
	}
	pthread_mutex_unlock(&sim->print_lock);
}
void	print_compile_start(t_coder *c)
{
	t_sim	*sim;
	long	now;

	sim = c->sim;
	pthread_mutex_lock(&sim->print_lock);
	now = get_time_ms();
	pthread_mutex_lock(&c->state_lock);
	c->last_compile_start = now;
	pthread_mutex_unlock(&c->state_lock);
	if (!is_stopped(sim))
	{
		printf("%ld %d %s\n", now - sim->start, c->id, MSG_TAKE);
		printf("%ld %d %s\n", now - sim->start, c->id, MSG_TAKE);
		printf("%ld %d %s\n", now - sim->start, c->id, MSG_COMPILE);
	}
	pthread_mutex_unlock(&sim->print_lock);
}
void	announce_burnout(t_sim *sim, int id)
{
	long ts;

	pthread_mutex_lock(&sim->print_lock);
	set_stop(sim);
	ts = get_time_ms() - sim->start;
	printf("%ld %d %s\n", ts, id, MSG_BURNOUT);
	pthread_mutex_unlock(&sim->print_lock);
}