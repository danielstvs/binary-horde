#pragma once

#include "Jogador.h"
#include "Inimigo.h"
#include "Armas.h"
#include "Progressao.h"

void verificarColisoesProjeteis( Projetil projeteis[], int qtdProjeteis,
                                  Inimigo inimigos[], int *qtdInimigos,
                                  SistemaProgressao *sp );

void verificarColisaoJogadorInimigos( Jogador *jogador,
                                       Inimigo inimigos[], int qtdInimigos,
                                       float delta );