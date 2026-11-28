#pragma once

#include "Inimigo.h"
#include "raylib.h"
#include <stdbool.h>

#define QTD_MAX_ARMAS_JOGADOR    6
#define QTD_MAX_PROJETEIS        256
#define MAX_INIMIGOS_ACERTADOS   32
#define MAX_ALVOS_TELEGUIADO     32

typedef enum IdentificadorArma {
    // --- ORIGINAIS ---
    ARMA_VARINHA,
    ARMA_TREM,
    ARMA_ESPIRITO,
    ARMA_QUEIMAR,
    ARMA_ELETRICA,
    ARMA_CHICOTE,
    // --- NOVAS ---
    ARMA_BUMERANGUE,
    ARMA_LASER,
    ARMA_ESPINHOS,
    ARMA_GRANADA,
    ARMA_ESPADA,
    ARMA_METRALHADORA,
    QTD_TIPOS_ARMA
} IdentificadorArma;

typedef enum TipoAtaque {
    PROJETIL_TELEGUIADO,
    PROJETIL_DIRECIONADO,
    PROJETIL_ORBITAL,
    AURA,
    GOLPE_INSTANTANEO,
    AREA_LANCADA,
    PROJETIL_BUMERANGUE,
    FEIXE_INSTANTANEO,
    PROJETIL_EXPLOSIVO,
    GOLPE_CIRCULAR,
    PROJETIL_CIRCULAR
} TipoAtaque;

typedef struct Arma {
    IdentificadorArma id;
    TipoAtaque comportamento;
    int nivel;

    float recargaBase;
    float recargaRestante;
    float dano;
    float velocidade;
    float areaAlcance;
    float duracao;
    int qtdProjeteis;
    int perfuracao;

    bool ativa;
} Arma;

typedef struct Projetil {
    TipoAtaque comportamento;
    Vector2 posicao;
    Vector2 direcao;
    Vector2 offsetJogador;
    Vector2 posicaoOrigem;

    float dano;
    float velocidade;
    float raio;
    float raioOrbita;
    float anguloOrbita;
    float tempoVidaRestante;
    float tempoVidaTotal;
    float atrasoAtivacao;
    float raioExplosao;
    float comprimentoFeixe;
    int perfuracaoRestante;

    int  inimigosAcertados[MAX_INIMIGOS_ACERTADOS];
    int  qtdAcertados;

    bool indoVoltando;
    bool podeCausarDano;
    bool ativo;   // flag "marcar para remoção"; compactado no fim do frame
    Color cor;
} Projetil;

// --- Arsenal ---
Arma criarArma( IdentificadorArma id );
bool equiparArma( Arma arsenal[], int *qtdArmasAtivas, IdentificadorArma id );
void evoluirArma( Arma *arma );

// --- Combate ---
void atualizarArmas( Arma arsenal[],
                     Vector2 posJogador, Vector2 direcaoJogador,
                     Projetil projeteis[], int *qtdProjeteis,
                     const Inimigo inimigos[], int qtdInimigosAtivos,
                     float delta );

void atualizarProjeteis( Projetil projeteis[], int *qtdProjeteis,
                         Vector2 posJogador, float delta );

void compactarProjeteis( Projetil projeteis[], int *qtdProjeteis );

void desenharProjeteis( const Projetil projeteis[], int qtdProjeteis );