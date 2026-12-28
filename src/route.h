#ifndef ROUTE_H
#define ROUTE_H
#include "data_gen.h"

/* Rota pelo grafo de ruas (Dijkstra). Função pura: não usa o estado do jogo. */
typedef struct {
    int cost;               /* minutos */
    int len;                /* nós no caminho, incluindo origem e destino */
    int path[NNODES];
} Route;

int node_by_name(const char* name);                       /* -1 se não existe */
int route_find(int from, int to, const int* blocked, Route* out); /* 1 = achou */
int route_text(const Route* r, char* out, int cap);       /* texto de orientação */

#endif
