#include "FilaEventos.h"
#include <stddef.h>

void inicializarFilaEventos( FilaEventos *f ) {
    f->qtd = 0;
}

static void trocar( Evento *a, Evento *b ) {
    Evento t = *a;
    *a = *b;
    *b = t;
}

static void siftUp( FilaEventos *f, int i ) {
    while ( i > 0 ) {
        int pai = ( i - 1 ) / 2;
        if ( f->itens[pai].tempoAlvo <= f->itens[i].tempoAlvo ) break;
        trocar( &f->itens[pai], &f->itens[i] );
        i = pai;
    }
}

static void siftDown( FilaEventos *f, int i ) {
    while ( 1 ) {
        int esq = 2 * i + 1;
        int dir = 2 * i + 2;
        int menor = i;

        if ( esq < f->qtd && f->itens[esq].tempoAlvo < f->itens[menor].tempoAlvo )
            menor = esq;
        if ( dir < f->qtd && f->itens[dir].tempoAlvo < f->itens[menor].tempoAlvo )
            menor = dir;
        if ( menor == i ) break;

        trocar( &f->itens[i], &f->itens[menor] );
        i = menor;
    }
}

bool agendarEvento( FilaEventos *f, Evento e ) {
    if ( f->qtd >= FILA_MAX_EVENTOS ) return false;
    f->itens[f->qtd] = e;
    siftUp( f, f->qtd );
    f->qtd++;
    return true;
}

bool topoFilaEvento( const FilaEventos *f, Evento *saida ) {
    if ( f->qtd <= 0 ) return false;
    if ( saida ) *saida = f->itens[0];
    return true;
}

bool desenfileirarSePronto( FilaEventos *f, float tempoAtual, Evento *saida ) {
    if ( f->qtd <= 0 ) return false;
    if ( f->itens[0].tempoAlvo > tempoAtual ) return false;

    if ( saida ) *saida = f->itens[0];

    f->itens[0] = f->itens[f->qtd - 1];
    f->qtd--;
    if ( f->qtd > 0 ) siftDown( f, 0 );
    return true;
}

bool filaEventosVazia( const FilaEventos *f ) {
    return f->qtd == 0;
}