#pragma once
#include <stdbool.h>

#define FILA_MAX_EVENTOS 128

typedef enum TipoEvento {
    EVENTO_CHEFE,
    QTD_TIPOS_EVENTO
} TipoEvento;

typedef struct Evento {
    float tempoAlvo;   // instante em que o evento deve disparar
    TipoEvento tipo;
    int parametro;     // ex: nível do chefe (1, 2, 3...)
} Evento;

// Min-heap ordenada por tempoAlvo
typedef struct FilaEventos {
    Evento itens[FILA_MAX_EVENTOS];
    int qtd;
} FilaEventos;

void inicializarFilaEventos( FilaEventos *f );
bool agendarEvento( FilaEventos *f, Evento e );

/**
 * @brief Remove (e devolve via *saida) o próximo evento cujo tempoAlvo
 * já foi atingido. Retorna false se o próximo ainda não venceu ou
 * se a fila está vazia.
 */
bool desenfileirarSePronto( FilaEventos *f, float tempoAtual, Evento *saida );

bool topoFilaEvento( const FilaEventos *f, Evento *saida );
bool filaEventosVazia( const FilaEventos *f );