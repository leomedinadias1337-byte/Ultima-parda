#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "route.h"

#define STEP_COST 4
#define INF (1 << 29)

static int adjacent(int a, int b) {
    int dc = NODES[a].c - NODES[b].c, dr = NODES[a].r - NODES[b].r;
    if (dc < 0) dc = -dc;
    if (dr < 0) dr = -dr;
    return dc + dr == 1;
}

int node_by_name(const char* name) {
    for (int i = 0; i < NNODES; i++)
        if (strcmp(NODES[i].name, name) == 0) return i;
    return -1;
}

int route_find(int from, int to, const int* blocked, Route* out) {
    int dist[NNODES], prev[NNODES], done[NNODES];
    for (int i = 0; i < NNODES; i++) { dist[i] = INF; prev[i] = -1; done[i] = 0; }
    dist[from] = 0;
    for (;;) {
        int u = -1;
        for (int i = 0; i < NNODES; i++)
            if (!done[i] && dist[i] < INF && (u < 0 || dist[i] < dist[u])) u = i;
        if (u < 0 || u == to) break;
        done[u] = 1;
        for (int v = 0; v < NNODES; v++) {
            if (!adjacent(u, v) || blocked[v]) continue;
            if (dist[u] + STEP_COST < dist[v]) { dist[v] = dist[u] + STEP_COST; prev[v] = u; }
        }
    }
    if (dist[to] >= INF) return 0;
    int tmp[NNODES], n = 0;
    for (int x = to; x >= 0; x = prev[x]) tmp[n++] = x;
    out->cost = dist[to];
    out->len = n;
    for (int i = 0; i < n; i++) out->path[i] = tmp[n - 1 - i];
    return 1;
}

static const char* dir_name(char k) {
    switch (k) {
        case 'd': return "para a direita";
        case 'e': return "para a esquerda";
        case 'b': return "para baixo";
        default:  return "para cima";
    }
}

int route_text(const Route* r, char* out, int cap) {
    char kinds[NNODES]; int counts[NNODES]; int ns = 0;
    for (int i = 1; i < r->len; i++) {
        const Node *a = &NODES[r->path[i - 1]], *b = &NODES[r->path[i]];
        int dc = b->c - a->c, dr = b->r - a->r;
        char k = dc > 0 ? 'd' : dc < 0 ? 'e' : dr > 0 ? 'b' : 'c';
        if (ns > 0 && kinds[ns - 1] == k) counts[ns - 1]++;
        else { kinds[ns] = k; counts[ns] = 1; ns++; }
    }
    if (ns == 0) return snprintf(out, cap, "já está aqui");
    int pos = 0;
    for (int j = 0; j < ns; j++) {
        pos += snprintf(out + pos, cap - pos, "%s%d quadra%s %s",
                        j ? ", depois " : "", counts[j], counts[j] > 1 ? "s" : "",
                        dir_name(kinds[j]));
        if (pos >= cap) break;
    }
    return pos;
}
