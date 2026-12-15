/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akihiro <akihiro@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 17:50:43 by atajima           #+#    #+#             */
/*   Updated: 2026/11/30 21:07:53 by akihiro          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	check_digit(char **argv);
static void	parse_args(char **argv, t_config *configs);

int	args_validator(int argc, char **argv, t_config *configs)
{
	if (argc != 9)
	{
		output_error_msg("wrong number of arguments", NULL);
		return (print_usage());
	}
	if (check_digit(argv))
		return (1);
	if (parse_scheduler(argv[8]) < 0)
		return (output_error_msg("unknown scheduler", argv[8]));
	parse_args(argv, configs);
	if (configs->n_coders < 1)
		return (output_error_msg("number_of_coders must be at least 1",
				argv[1]));
	return (0);
}

static int	check_digit(char **argv)
{
	int	i;
	int	j;

	i = 1;
	while (i < 8)
	{
		if (!argv[i][0])
			return (output_error_msg("argument must not be empty", NULL));
		j = 0;
		while (argv[i][j])
		{
			if (argv[i][j] < '0' || argv[i][j] > '9')
				return (output_error_msg("not a non-negative integer",
						argv[i]));
			j++;
		}
		if (j > 10 || (j == 10 && strcmp(argv[i], "2147483647") > 0))
			return (output_error_msg("value exceeds INT_MAX", argv[i]));
		i++;
	}
	return (0);
}

static void	parse_args(char **argv, t_config *configs)
{
	configs->n_coders = atoi(argv[1]);
	configs->t_burnout = atoi(argv[2]);
	configs->t_compile = atoi(argv[3]);
	configs->t_debug = atoi(argv[4]);
	configs->t_refactor = atoi(argv[5]);
	configs->n_compiles = atoi(argv[6]);
	configs->t_cooldown = atoi(argv[7]);
	configs->scheduler = parse_scheduler(argv[8]);
}
