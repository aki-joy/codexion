/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atajima <atajima@student.42tokyo.jp>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 15:27:09 by atajima           #+#    #+#             */
/*   Updated: 2026/12/05 15:27:10 by atajima          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	req_less(t_req *a, t_req *b);
static void	swap_req(t_req *a, t_req *b);

static int	req_less(t_req *a, t_req *b)
{
	if (a->key < b->key)
		return (1);
	if (a->key > b->key)
		return (0);
	return (a->ticket < b->ticket);
}

static void	swap_req(t_req *a, t_req *b)
{
	t_req	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

void	sift_up(t_heap *h, int i)
{
	int	parent;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!req_less(&h->data[i], &h->data[parent]))
			return ;
		swap_req(&h->data[i], &h->data[parent]);
		i = parent;
	}
}

void	sift_down(t_heap *h, int i)
{
	int	l;
	int	r;
	int	m;

	while (1)
	{
		l = 2 * i + 1;
		r = 2 * i + 2;
		m = i;
		if (l < h->size && req_less(&h->data[l], &h->data[m]))
			m = l;
		if (r < h->size && req_less(&h->data[r], &h->data[m]))
			m = r;
		if (m == i)
			return ;
		swap_req(&h->data[i], &h->data[m]);
		i = m;
	}
}

void	heap_remove(t_heap *h, int coder_id)
{
	int	i;

	i = 0;
	while (i < h->size && h->data[i].coder_id != coder_id)
		i++;
	if (i == h->size)
		return ;
	h->size--;
	if (i == h->size)
		return ;
	h->data[i] = h->data[h->size];
	sift_down(h, i);
	sift_up(h, i);
}
