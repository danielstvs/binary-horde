#include "PilhaEstados.h"
#include <stddef.h>

void inicializarPilhaEstados( PilhaEstados *p ) {
    p->qtd = 0;
}

void empilharEstado( PilhaEstados *p, EstadoJogo e ) {
    if ( p->qtd >= PILHA_MAX_ESTADOS ) return;
    p->itens[p->qtd++] = e;
}

bool desempilharEstado( PilhaEstados *p ) {
    if ( p->qtd <= 0 ) return false;
    p->qtd--;
    return true;
}

bool topoEstado( const PilhaEstados *p, EstadoJogo *saida ) {
    if ( p->qtd <= 0 ) return false;
    if ( saida ) *saida = p->itens[p->qtd - 1];
    return true;
}

bool pilhaEstadoVazia( const PilhaEstados *p ) {
    return p->qtd == 0;
}

void limparPilhaEstados( PilhaEstados *p ) {
    p->qtd = 0;
}