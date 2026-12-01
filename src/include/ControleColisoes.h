#pragma once

#include "Jogador.h"
#include "Inimigo.h"
#include "Armas.h"
#include "Progressao.h"
#include "GradeEspacial.h"

void verificarColisoesProjeteis(
    Projetil projeteis[], int qtdProjeteis,
    Inimigo inimigos[], int *qtdInimigos,
    SistemaProgressao *sp,
    const GradeEspacial *grade
);

void verificarColisaoJogadorInimigos(
    Jogador *jogador,
    Inimigo inimigos[], int qtdInimigos,
    const GradeEspacial *grade
);