/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils4.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hbouzian <hbouzian@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 02:36:36 by hbouzian          #+#    #+#             */
/*   Updated: 2026/05/09 02:39:34 by hbouzian         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	is_valid_int(char *s)
{
	int	i;

	if (!s || !s[0])
		return (0);
	i = 0;
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
			return (0);
		i++;
	}
	return (1);
}

int	check_args(char **av)
{
	if (!is_valid_int(av[1]) || !is_valid_int(av[2]))
		return (0);
	if (!is_valid_int(av[3]) || !is_valid_int(av[4]))
		return (0);
	if (!is_valid_int(av[5]) || !is_valid_int(av[6]))
		return (0);
	if (!is_valid_int(av[7]))
		return (0);
	return (1);
}

int	parse_scheduler(t_params *p, char *scheduler)
{
	if (strcmp(scheduler, "edf") == 0)
		p->use_edf = 1;
	else if (strcmp(scheduler, "fifo") == 0)
		p->use_edf = 0;
	else
	{
		fprintf(stderr,
			"ERROR: scheduler must fifo or edf in lower case!\n");
		return (1);
	}
	return (0);
}
