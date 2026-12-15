/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akihiro <akihiro@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 17:58:32 by atajima           #+#    #+#             */
/*   Updated: 2026/11/30 21:13:18 by akihiro          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	start_threads(t_sim *sim);
static void	join_coders(t_sim *sim, int n);

int	main(int argc, char **argv)
{
	t_sim	sim;
	int		ret;

	memset(&sim, 0, sizeof(sim));
	if (args_validator(argc, argv, &sim.cfg))
		return (1);
	if (sim.cfg.n_compiles == 0)
		return (0);
	if (init_sim(&sim))
		return (1);
	ret = start_threads(&sim);
	cleanup_sim(&sim);
	return (ret);
}

static int	start_threads(t_sim *sim)
{
	int	i;

	sim->start = get_time_ms();
	i = 0;
	while (i < sim->cfg.n_coders)
	{
		sim->coders[i].last_compile_start = sim->start;
		if (pthread_create(&sim->coders[i].thread, NULL,
				coder_routine, &sim->coders[i]) != 0)
		{
			set_stop(sim);
			join_coders(sim, i);
			return (output_error_msg("pthread_create failed", NULL));
		}
		i++;
	}
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
	{
		set_stop(sim);
		join_coders(sim, sim->cfg.n_coders);
		return (output_error_msg("pthread_create failed", NULL));
	}
	join_coders(sim, sim->cfg.n_coders);
	pthread_join(sim->monitor, NULL);
	return (0);
}

static void	join_coders(t_sim *sim, int n)
{
	int	i;

	i = 0;
	while (i < n)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}
