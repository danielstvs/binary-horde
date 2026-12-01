#pragma once

#include "raylib.h"
#include <stdbool.h>

#define TAM_INIMIGO 32

typedef enum TipoInimigo {
    INIMIGO_NORMAL,
    INIMIGO_RAPIDO,
    INIMIGO_TANQUE,
    INIMIGO_CHEFE,      // NOVO
    QTD_TIPOS_INIMIGO
} TipoInimigo;

typedef struct Inimigo {
    Vector2 posicao;
    int idInimigo;
    TipoInimigo tipo;
    float raio;
    float velocidade;
    float pontosVida;
    float pontosVidaMaximo;
    int valorXP;
} Inimigo;

/**
 * @brief Cria inimigo comum. Aplica multiplicador de dificuldade
 * baseado em tempoDecorrido (segundos desde o início da partida).
 */
Inimigo criarInimigo( Vector2 posJogador, int tipoInimigo, int id, float tempoDecorrido );

/**
 * @brief Cria um chefe. Escala com tempoDecorrido e com 'nivel'
 * (1 = primeiro chefe, 2 = segundo, ...).
 */
Inimigo criarChefe( Vector2 posJogador, int id, float tempoDecorrido, int nivel );

void atualizarPosInimigo( Inimigo *inimigo, Vector2 posJogador, float delta );
void desenharInimigo( Inimigo *inimigo );