#ifndef PROOF_H
#define PROOF_H

#include "common.h"

typedef struct Proof Proof;

typedef struct {
    int vertex;
    unsigned char color;
    int verified;
    char hash[65];
    char salt[65];
} RevealedColor;

typedef struct {
    Edge edge;
    RevealedColor ends[2];
} Round;

int proof_round(const Proof *proof, Round *round);
int run_gui(const Proof *proof, int n, int m, const Edge edges[], int rounds);

#endif
