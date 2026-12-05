/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 15:26:41 by atajima           #+#    #+#             */
/*   Updated: 2026/12/05 15:26:55 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_init(t_heap *h, int cap)
{
	h->data = malloc(sizeof(t_req) * cap);
	if (!h->data)
		return (output_error_msg("malloc failed", NULL));
	h->size = 0;
	h->cap = cap;
	return (0);
}

void	heap_free(t_heap *h)
{
	free(h->data);
	h->data = NULL;
	h->size = 0;
	h->cap = 0;
}

int	heap_push(t_heap *h, t_req req)
{
	if (h->size >= h->cap)
		return (output_error_msg("heap is full", NULL));
	h->data[h->size] = req;
	h->size++;
	sift_up(h, h->size - 1);
	return (0);
}

void	heap_pop(t_heap *h)
{
	if (h->size == 0)
		return ;
	h->size--;
	h->data[0] = h->data[h->size];
	sift_down(h, 0);
}

t_req	*heap_top(t_heap *h)
{
	if (h->size == 0)
		return (NULL);
	return (&h->data[0]);
}
