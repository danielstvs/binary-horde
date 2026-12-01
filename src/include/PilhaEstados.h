#pragma once
#include <stdbool.h>

#define PILHA_MAX_ESTADOS 8

typedef enum EstadoJogo {
    ESTADO_RODANDO,
    ESTADO_LEVEL_UP,
    ESTADO_GAME_OVER
} EstadoJogo;

typedef struct PilhaEstados {
    EstadoJogo itens[PILHA_MAX_ESTADOS];
    int qtd;
} PilhaEstados;

void inicializarPilhaEstados( PilhaEstados *p );
void empilharEstado( PilhaEstados *p, EstadoJogo e );
bool desempilharEstado( PilhaEstados *p );
bool topoEstado( const PilhaEstados *p, EstadoJogo *saida );
bool pilhaEstadoVazia( const PilhaEstados *p );
void limparPilhaEstados( PilhaEstados *p );