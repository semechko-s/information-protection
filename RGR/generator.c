#include "common.h"

int main(int argc, char *argv[])
{
    int n, m;
    if (argc != 3 || !parse_int(argv[1], 0, MAX_VERTICES, &n)
        || !parse_int(argv[2], 0, n * n, &m)) {
        fprintf(stderr, "Использование: %s число_вершин число_рёбер\n", argv[0]);
        return 2;
    }

    int colors[MAX_VERTICES + 1];
    for (int v = 1; v <= n; v++) {
        colors[v] = (v - 1) % COLOR_COUNT + 1;
    }
    for (int i = n; i > 1; i--) {
        int j = random_index(i) + 1;
        int color = colors[i];
        colors[i] = colors[j];
        colors[j] = color;
    }

    static Edge edges[MAX_VERTICES * (MAX_VERTICES - 1) / 2];
    int count = 0;
    for (int u = 1; u <= n; u++) {
        for (int v = u + 1; v <= n; v++) {
            if (colors[u] != colors[v]) {
                edges[count++] = (Edge){u, v};
            }
        }
    }
    if (m > count) {
        fprintf(stderr, "Для %d вершин можно сгенерировать не более %d рёбер.\n",
                n, count);
        return 2;
    }

    printf("%d %d\n", n, m);
    for (int i = 0; i < m; i++) {
        int j = i + random_index(count - i);
        Edge edge = edges[j];
        edges[j] = edges[i];
        printf("%d %d\n", edge.u, edge.v);
    }
    for (int v = 1; v <= n; v++) {
        printf("%d%c", colors[v], v == n ? '\n' : ' ');
    }
    if (fflush(stdout) == EOF || ferror(stdout)) {
        perror("Ошибка записи графа");
        return 2;
    }
    return 0;
}
