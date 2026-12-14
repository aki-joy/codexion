/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 14:00:00 by atajima           #+#    #+#             */
/*   Updated: 2026/12/14 14:00:00 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	request_dongles(t_coder *c)
{
	long	deadline;
	t_req	req;

	pthread_mutex_lock(&c->state_lock);
	deadline = c->last_compile_start + c->sim->cfg.t_burnout;
	pthread_mutex_unlock(&c->state_lock);
	pthread_mutex_lock(&c->sim->table_lock);
	req = new_request(c, deadline);
	heap_push(&c->first->queue, req);
	heap_push(&c->second->queue, req);
	pthread_mutex_unlock(&c->sim->table_lock);
	return (wait_dongles(c));
}

int	wait_dongles(t_coder *c)
{
	while (1)
	{
		pthread_mutex_lock(&c->sim->table_lock);
		if (can_take(c))
		{
			heap_remove(&c->first->queue, c->id);
			heap_remove(&c->second->queue, c->id);
			c->first->in_use = 1;
			c->second->in_use = 1;
			pthread_mutex_unlock(&c->sim->table_lock);
			return (0);
		}
		pthread_mutex_unlock(&c->sim->table_lock);
		if (is_stopped(c->sim))
			return (1);
		usleep(WAIT_STEP_US);
	}
}

/*
** called with table_lock held.
** both dongles must be free, and no waiting neighbour with a higher
** priority may be able to start right now.
*/
int	can_take(t_coder *c)
{
	t_req	*top;
	long	now;

	now = get_time_ms();
	if (!is_ready(c, now))
		return (0);
	top = heap_top(&c->first->queue);
	if (top->coder_id != c->id
		&& is_ready(&c->sim->coders[top->coder_id - 1], now))
		return (0);
	top = heap_top(&c->second->queue);
	if (top->coder_id != c->id
		&& is_ready(&c->sim->coders[top->coder_id - 1], now))
		return (0);
	return (1);
}

/* called with table_lock held */
int	is_ready(t_coder *c, long now)
{
	if (c->first->in_use || c->second->in_use)
		return (0);
	if (now < c->first->available_at || now < c->second->available_at)
		return (0);
	return (1);
}

void	release_dongles(t_coder *c)
{
	long	available_at;

	pthread_mutex_lock(&c->sim->table_lock);
	available_at = get_time_ms() + c->sim->cfg.t_cooldown;
	c->first->in_use = 0;
	c->second->in_use = 0;
	c->first->available_at = available_at;
	c->second->available_at = available_at;
	pthread_mutex_unlock(&c->sim->table_lock);
}
