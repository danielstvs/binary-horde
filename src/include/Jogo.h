#pragma once

#include "Inimigo.h"
#include "Jogador.h"
#include "Armas.h"
#include "Progressao.h"
#include "GradeEspacial.h"
#include "FilaEventos.h"
#include "PilhaEstados.h"
#include "raylib.h"
#include <stdbool.h>

#define QTD_MAX_INIMIGOS          5000
#define TAXA_INIMIGO_POR_SEGUNDO  5.75f
#define INTERVALO_CHEFE_SEGUNDOS  180.0f

typedef struct Jogo {
    Jogador jogador;
    Camera2D camera;

    Inimigo inimigo[QTD_MAX_INIMIGOS];
    Projetil projeteis[QTD_MAX_PROJETEIS];
    SistemaProgressao progressao;

    GradeEspacial grade;
    FilaEventos filaEventos;
    PilhaEstados pilhaEstados;

    int contIdInimigos;
    int qtdInimigosAtivos;
    int qtdProjeteis;
    int killCount;
    int chefeAtual;              // 0 = nenhum; 1 = primeiro chefe; etc.

    float acumuladorNascInimigos;
    float velSuavidadeCamera;
    float tempoDecorrido;
} Jogo;

Jogo *criarJogo( void );
void atualizarJogo( Jogo *jogo, float delta );
void desenharJogo( Jogo *jogo );
void destruirJogo( Jogo *jogo );