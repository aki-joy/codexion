/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error_msg.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akihiro <akihiro@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 18:09:59 by atajima           #+#    #+#             */
/*   Updated: 2026/12/05 01:22:35 by akihiro          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	output_error_msg(char *msg, char *arg)
{
	if (arg)
		fprintf(stderr, "Error: %s: %s\n", msg, arg);
	else
		fprintf(stderr, "Error: %s\n", msg);
	return (1);
}

int	print_usage(void)
{
	fprintf(stderr, "Usage: ./codexion number_of_coders time_to_burnout "
		"time_to_compile time_to_debug time_to_refactor "
		"number_of_compiles_required dongle_cooldown scheduler\n"
		"  scheduler: fifo | edf\n");
	return (1);
}
