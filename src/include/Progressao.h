#pragma once

#include "Jogador.h"
#include "raylib.h"
#include <stdbool.h>

#define QTD_MAX_ORBS_XP    512
#define QTD_OPCOES_UPGRADE 3

typedef struct OrbXP {
    Vector2 posicao;
    int valor;
    float tempo;
} OrbXP;

typedef enum TipoUpgrade {
    UP_DANO,
    UP_CADENCIA,
    UP_VELOCIDADE,
    UP_PV_MAX,
    UP_COLETA,
    UP_NOVA_ARMA,
    QTD_TIPOS_UPGRADE
} TipoUpgrade;

typedef struct SistemaProgressao {
    OrbXP orbs[QTD_MAX_ORBS_XP];
    int qtdOrbsAtivos;

    TipoUpgrade opcoes[QTD_OPCOES_UPGRADE];
    IdentificadorArma armaSorteada;
} SistemaProgressao;

void inicializarProgressao( SistemaProgressao *sp );
void spawnOrbXP( SistemaProgressao *sp, Vector2 posicao, int valor );
void atualizarOrbsXP( SistemaProgressao *sp, Jogador *jogador, float delta );
void desenharOrbsXP( const SistemaProgressao *sp );

void sortearUpgrades( SistemaProgressao *sp, const Jogador *jogador );
const char *nomeUpgrade( TipoUpgrade t );
const char *descUpgrade( TipoUpgrade t );
void aplicarUpgrade( TipoUpgrade tipo, Jogador *jogador, IdentificadorArma armaSorteada );
void desenharMenuLevelUp( const SistemaProgressao *sp );