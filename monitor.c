/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 17:40:09 by atajima           #+#    #+#             */
/*   Updated: 2026/12/08 17:40:10 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	check_coder(t_coder *c, int *all_done);

void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	int		all_done;
	int		i;

	sim = (t_sim *)arg;
	while (1)
	{
		all_done = 1;
		i = 0;
		while (i < sim->cfg.n_coders)
		{
			if (check_coder(&sim->coders[i], &all_done))
			{
				announce_burnout(sim, sim->coders[i].id);
				return (NULL);
			}
			i++;
		}
		if (all_done)
		{
			set_stop(sim);
			return (NULL);
		}
		usleep(MONITOR_STEP_US);
	}
}

static int	check_coder(t_coder *c, int *all_done)
{
	long	last;
	int		count;

	pthread_mutex_lock(&c->state_lock);
	last = c->last_compile_start;
	count = c->compile_count;
	pthread_mutex_unlock(&c->state_lock);
	if (get_time_ms() - last >= c->sim->cfg.t_burnout)
		return (1);
	if (count < c->sim->cfg.n_compiles)
		*all_done = 0;
	return (0);
}
