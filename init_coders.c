/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init_coders.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 17:03:52 by atajima           #+#    #+#             */
/*   Updated: 2026/12/08 17:12:44 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_one_coder(t_sim *sim, int i);

int	init_coders(t_sim *sim)
{
	int	i;

	sim->coders = malloc(sizeof(t_coder) * sim->cfg.n_coders);
	if (!sim->coders)
		return (output_error_msg("malloc failed", NULL));
	i = 0;
	while (i < sim->cfg.n_coders)
	{
		if (init_one_coder(sim, i))
		{
			destroy_coders(sim, i);
			return (1);
		}
		i++;
	}
	return (0);
}

static int	init_one_coder(t_sim *sim, int i)
{
	t_coder	*c;
	int		n;

	n = sim->cfg.n_coders;
	c = &sim->coders[i];
	c->id = i + 1;
	c->sim = sim;
	c->compile_count = 0;
	c->last_compile_start = 0;
	c->first = &sim->dongles[i];
	c->second = &sim->dongles[(i + 1) % n];
	if (i == n - 1)
	{
		c->first = &sim->dongles[0];
		c->second = &sim->dongles[i];
	}
	if (pthread_mutex_init(&c->state_lock, NULL) != 0)
		return (output_error_msg("mutex init failed", NULL));
	return (0);
}
