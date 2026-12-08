/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 17:07:08 by atajima           #+#    #+#             */
/*   Updated: 2026/12/08 17:12:49 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	destroy_locks(t_sim *sim, int n)
{
	if (n >= 1)
		pthread_mutex_destroy(&sim->stop_lock);
	if (n >= 2)
		pthread_mutex_destroy(&sim->print_lock);
	if (n >= 3)
		pthread_mutex_destroy(&sim->ticket_lock);
}

void	destroy_dongles(t_sim *sim, int n)
{
	int	i;

	i = 0;
	while (i < n)
	{
		pthread_mutex_destroy(&sim->dongles[i].lock);
		pthread_cond_destroy(&sim->dongles[i].cond);
		heap_free(&sim->dongles[i].queue);
		i++;
	}
	free(sim->dongles);
	sim->dongles = NULL;
}

void	destroy_coders(t_sim *sim, int n)
{
	int	i;

	i = 0;
	while (i < n)
	{
		pthread_mutex_destroy(&sim->coders[i].state_lock);
		i++;
	}
	free(sim->coders);
	sim->coders = NULL;
}

void	cleanup_sim(t_sim *sim)
{
	destroy_coders(sim, sim->cfg.n_coders);
	destroy_dongles(sim, sim->cfg.n_coders);
	destroy_locks(sim, 3);
}
