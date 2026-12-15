/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 00:00:00 by atajima           #+#    #+#             */
/*   Updated: 2026/12/08 17:07:58 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static long	scheduler_key(int scheduler, long deadline, long ticket);

int	parse_scheduler(char *s)
{
	if (strcmp(s, "fifo") == 0)
		return (SCH_FIFO);
	if (strcmp(s, "edf") == 0)
		return (SCH_EDF);
	return (-1);
}

static long	scheduler_key(int scheduler, long deadline, long ticket)
{
	if (scheduler == SCH_EDF)
		return (deadline);
	return (ticket);
}

t_req	new_request(t_coder *c, long deadline)
{
	t_req	req;
	t_sim	*sim;

	sim = c->sim;
	pthread_mutex_lock(&sim->ticket_lock);
	req.ticket = sim->next_ticket;
	sim->next_ticket++;
	pthread_mutex_unlock(&sim->ticket_lock);
	req.coder_id = c->id;
	req.key = scheduler_key(sim->cfg.scheduler, deadline, req.ticket);
	return (req);
}
