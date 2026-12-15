/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 14:00:00 by atajima           #+#    #+#             */
/*   Updated: 2026/12/14 14:00:00 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	*solo_routine(t_coder *c);
static int	do_compile(t_coder *c);
static void	do_refactor(t_coder *c);

void	*coder_routine(void *arg)
{
	t_coder	*c;

	c = (t_coder *)arg;
	if (c->sim->cfg.n_coders == 1)
		return (solo_routine(c));
	while (!is_stopped(c->sim))
	{
		if (do_compile(c))
			break ;
		if (is_stopped(c->sim))
			break ;
		do_refactor(c);
	}
	return (NULL);
}

static void	*solo_routine(t_coder *c)
{
	print_log(c, MSG_TAKE);
	smart_sleep(c->sim, c->sim->cfg.t_burnout + 10);
	return (NULL);
}

static int	do_compile(t_coder *c)
{
	if (request_dongles(c))
		return (1);
	pthread_mutex_lock(&c->state_lock);
	c->last_compile_start = get_time_ms();
	pthread_mutex_unlock(&c->state_lock);
	print_compile_start(c);
	smart_sleep(c->sim, c->sim->cfg.t_compile);
	pthread_mutex_lock(&c->state_lock);
	c->compile_count++;
	pthread_mutex_unlock(&c->state_lock);
	print_log(c, MSG_DEBUG);
	release_dongles(c);
	smart_sleep(c->sim, c->sim->cfg.t_debug);
	return (0);
}

static void	do_refactor(t_coder *c)
{
	print_log(c, MSG_REFACTOR);
	smart_sleep(c->sim, c->sim->cfg.t_refactor);
}
