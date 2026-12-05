/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akihiro <akihiro@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 00:00:00 by akihiro           #+#    #+#             */
/*   Updated: 2026/12/04 00:00:00 by akihiro          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	parse_scheduler(char *s)
{
	if (strcmp(s, "fifo") == 0)
		return (SCH_FIFO);
	if (strcmp(s, "edf") == 0)
		return (SCH_EDF);
	return (-1);
}

long	scheduler_key(int scheduler, long deadline, long ticket)
{
	if (scheduler == SCH_EDF)
		return (deadline);
	return (ticket);
}
