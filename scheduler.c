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
