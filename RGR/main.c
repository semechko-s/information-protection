#include <limits.h>
#include <string.h>

#include <openssl/sha.h>

#include "proof.h"

enum { SALT_SIZE = 32, DEFAULT_ROUNDS = 100 };

/* При раскрытии передаётся один байт цвета и 32 байта соли. */
typedef unsigned char Opening[1 + SALT_SIZE];
typedef unsigned char Commitment[SHA256_DIGEST_LENGTH];

struct Proof {
    int n;
    int m;
    const Edge *edges;
    const int *colors;
};

static int read_int(FILE *file, int min, int max, int *result)
{
    char token[32];
    return fscanf(file, "%31s", token) == 1 && strlen(token) < 31
        && parse_int(token, min, max, result);
}

static int read_graph(FILE *file, int *n, int *m, Edge edges[], int colors[])
{
    if (!read_int(file, 0, MAX_VERTICES, n)
        || !read_int(file, 0, *n * *n, m)) {
        return 0;
    }

    for (int i = 0; i < *m; i++) {
        if (!read_int(file, 1, *n, &edges[i].u)
            || !read_int(file, 1, *n, &edges[i].v)) {
            return 0;
        }
    }
    for (int v = 1; v <= *n; v++) {
        if (!read_int(file, 1, COLOR_COUNT, &colors[v])) {
            return 0;
        }
    }

    char extra;
    return fscanf(file, " %c", &extra) == EOF && !ferror(file);
}

static void commit(const Opening opening, Commitment hash)
{
    if (SHA256(opening, sizeof(Opening), hash) == NULL) {
        fprintf(stderr, "Ошибка SHA-256.\n");
        exit(2);
    }
}

static void prover_commit(int n, const int colors[],
                          Opening openings[], Commitment hashes[])
{
    int permutation[] = {1, 2, 3};
    for (int i = COLOR_COUNT - 1; i > 0; i--) {
        int j = random_index(i + 1);
        int color = permutation[i];
        permutation[i] = permutation[j];
        permutation[j] = color;
    }

    random_bytes(openings + 1, n * sizeof(Opening));
    for (int v = 1; v <= n; v++) {
        openings[v][0] = (unsigned char)permutation[colors[v] - 1];
        commit(openings[v], hashes[v]);
    }
}

static int check_opening(const Opening opening, const Commitment expected)
{
    Commitment hash;
    commit(opening, hash);
    return opening[0] >= 1 && opening[0] <= COLOR_COUNT
        && memcmp(hash, expected, sizeof hash) == 0;
}

static void to_hex(char text[], const unsigned char bytes[], int size)
{
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < size; i++) {
        text[2 * i] = digits[bytes[i] >> 4];
        text[2 * i + 1] = digits[bytes[i] & 15];
    }
    text[2 * size] = '\0';
}

int proof_round(const Proof *proof, Round *round)
{
    Opening openings[MAX_VERTICES + 1];
    Commitment hashes[MAX_VERTICES + 1];
    prover_commit(proof->n, proof->colors, openings, hashes);
    round->edge = proof->edges[random_index(proof->m)];

    int ends[] = {round->edge.u, round->edge.v};
    for (int i = 0; i < 2; i++) {
        int v = ends[i];
        RevealedColor *end = &round->ends[i];
        end->vertex = v;
        end->color = openings[v][0];
        end->verified = check_opening(openings[v], hashes[v]);
        to_hex(end->hash, hashes[v], SHA256_DIGEST_LENGTH);
        to_hex(end->salt, openings[v] + 1, SALT_SIZE);
    }
    return round->ends[0].verified && round->ends[1].verified
        && round->ends[0].color != round->ends[1].color;
}

int main(int argc, char *argv[])
{
    int batch = argc > 1 && strcmp(argv[1], "--batch") == 0;
    int file_arg = batch ? 2 : 1;
    int rounds = DEFAULT_ROUNDS;
    if (argc < file_arg + 1 || argc > file_arg + 2
        || (argc == file_arg + 2 && !parse_int(argv[file_arg + 1], 1, INT_MAX, &rounds))) {
        fprintf(stderr, "Использование: %s [--batch] файл_графа [число_раундов]\n", argv[0]);
        return 2;
    }

    FILE *file = fopen(argv[file_arg], "r");
    if (file == NULL) {
        perror(argv[file_arg]);
        return 2;
    }

    static Edge edges[MAX_VERTICES * MAX_VERTICES];
    int colors[MAX_VERTICES + 1];
    int n, m;
    int valid = read_graph(file, &n, &m, edges, colors);
    fclose(file);
    if (!valid) {
        fprintf(stderr, "Неверный формат графа или раскраски.\n");
        return 2;
    }

    Proof proof = {n, m, edges, colors};
    if (!batch) {
        return run_gui(&proof, n, m, edges, rounds);
    }
    if (m == 0) {
        puts("Доказательство принято: граф без рёбер.");
        return 0;
    }

    Round round;
    for (int i = 0; i < rounds; i++) {
        if (!proof_round(&proof, &round)) {
            printf("Доказательство отклонено в раунде %d (ребро %d %d).\n",
                   i + 1, round.edge.u, round.edge.v);
            return 1;
        }
    }

    printf("Доказательство принято. Пройдено раундов: %d.\n", rounds);
    return 0;
}
