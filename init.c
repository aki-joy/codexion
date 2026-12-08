/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 16:04:05 by atajima           #+#    #+#             */
/*   Updated: 2026/12/08 17:46:21 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	init_sim(t_sim *sim)
{
	if (init_locks(sim))
		return (1);
	if (init_dongles(sim))
	{
		destroy_locks(sim, 3);
		return (1);
	}
	if (init_coders(sim))
	{
		destroy_dongles(sim, sim->cfg.n_coders);
		destroy_locks(sim, 3);
		return (1);
	}
	return (0);
}

int	init_locks(t_sim *sim)
{
	sim->stop = 0;
	sim->next_ticket = 0;
	if (pthread_mutex_init(&sim->stop_lock, NULL) != 0)
		return (output_error_msg("mutex init failed", NULL));
	if (pthread_mutex_init(&sim->print_lock, NULL) != 0)
	{
		destroy_locks(sim, 1);
		return (output_error_msg("mutex init failed", NULL));
	}
	if (pthread_mutex_init(&sim->ticket_lock, NULL) != 0)
	{
		destroy_locks(sim, 2);
		return (output_error_msg("mutex init failed", NULL));
	}
	return (0);
}

int	init_dongles(t_sim *sim)
{
	int	i;

	sim->dongles = malloc(sizeof(t_dongle) * sim->cfg.n_coders);
	if (!sim->dongles)
		return (output_error_msg("malloc failed", NULL));
	i = 0;
	while (i < sim->cfg.n_coders)
	{
		if (init_one_dongle(&sim->dongles[i]))
		{
			destroy_dongles(sim, i);
			return (1);
		}
		i++;
	}
	return (0);
}

int	init_one_dongle(t_dongle *d)
{
	d->in_use = 0;
	d->available_at = 0;
	if (pthread_mutex_init(&d->lock, NULL) != 0)
		return (output_error_msg("mutex init failed", NULL));
	if (pthread_cond_init(&d->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&d->lock);
		return (output_error_msg("cond init failed", NULL));
	}
	if (heap_init(&d->queue, 2))
	{
		pthread_cond_destroy(&d->cond);
		pthread_mutex_destroy(&d->lock);
		return (1);
	}
	return (0);
}
