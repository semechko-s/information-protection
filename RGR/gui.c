#include <locale.h>
#include <math.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include "proof.h"

enum { MIN_WIDTH = 900, MIN_HEIGHT = 620, SIDE_WIDTH = 356, MAX_DRAWN_EDGES = 1500 };
enum { BG, PANEL, INK, MUTED, LINE, ACCENT, PALE, GOOD, BAD, BLUE, GREEN, ORANGE, COLOR_TOTAL };

typedef struct {
    Display *display;
    Window window;
    Pixmap canvas;
    GC gc;
    XFontSet font;
    XFontSet title_font;
    XFontSet hex_font;
    unsigned long colors[COLOR_TOTAL];
    int width;
    int height;
    int number;
    int rounds;
    int automatic;
    int rejected;
    Round round;
} View;

static XFontSet load_font(Display *display, const char *names)
{
    char **missing = NULL;
    char *replacement;
    int count;
    XFontSet font = XCreateFontSet(display, names, &missing, &count, &replacement);
    if (missing != NULL) {
        XFreeStringList(missing);
    }
    return font;
}

static void fill(const View *v, int x, int y, int w, int h, int color)
{
    XSetForeground(v->display, v->gc, v->colors[color]);
    XFillRectangle(v->display, v->canvas, v->gc, x, y, (unsigned)w, (unsigned)h);
}

static void draw_text(const View *v, XFontSet font, int x, int y, int color, const char *s)
{
    XSetForeground(v->display, v->gc, v->colors[color]);
    Xutf8DrawString(v->display, v->canvas, font, v->gc, x, y, s, (int)strlen(s));
}

static void text(const View *v, int x, int y, int color, const char *s)
{
    draw_text(v, v->font, x, y, color, s);
}

static void draw_edge(const View *v, const XPoint points[], Edge e)
{
    XPoint a = points[e.u], b = points[e.v];
    if (e.u == e.v) {
        XDrawArc(v->display, v->canvas, v->gc, a.x - 12, a.y - 31, 24, 24, 0, 360 * 64);
    } else {
        XDrawLine(v->display, v->canvas, v->gc, a.x, a.y, b.x, b.y);
    }
}

static void draw_node(const View *v, XPoint p, int vertex, int color, int radius)
{
    XSetForeground(v->display, v->gc, v->colors[color]);
    XFillArc(v->display, v->canvas, v->gc, p.x - radius, p.y - radius,
             2U * radius, 2U * radius, 0, 360 * 64);
    if (radius > 4) {
        char label[12];
        int length = snprintf(label, sizeof label, "%d", vertex);
        int width = Xutf8TextEscapement(v->font, label, length);
        text(v, p.x - width / 2, p.y + 5, color == PALE ? INK : PANEL, label);
    }
}

static void draw_graph(const View *v, int n, int m, const Edge edges[], int width)
{
    int height = v->height - 180;
    fill(v, 24, 94, width, height, PANEL);
    text(v, 42, 126, INK, "Граф");
    if (m > MAX_DRAWN_EDGES) {
        text(v, 42, 150, MUTED, "Показана часть рёбер");
    }
    if (n == 0) {
        text(v, 42, 182, MUTED, "Граф без вершин");
        return;
    }

    XPoint points[MAX_VERTICES + 1];
    int cx = 24 + width / 2, cy = 94 + height / 2;
    int r = (width < height ? width : height) / 2 - 70;
    const double pi = 3.14159265359;
    const double golden_angle = 2.39996322973;
    double angle_step = n <= 36 ? 2 * pi / n : golden_angle;
    for (int i = 1; i <= n; i++) {
        double angle = -pi / 2 + (i - 1) * angle_step;
        double distance = n <= 36 ? r : r * sqrt((double)i / n);
        if (n == 1) {
            distance = 0;
        }
        points[i] = (XPoint){(short)(cx + distance * cos(angle)), (short)(cy + distance * sin(angle))};
    }

    XSetForeground(v->display, v->gc, v->colors[LINE]);
    XSetLineAttributes(v->display, v->gc, 2, LineSolid, CapButt, JoinMiter);
    int shown = m < MAX_DRAWN_EDGES ? m : MAX_DRAWN_EDGES;
    for (int i = 0; i < shown; i++) {
        draw_edge(v, points, edges[(long long)i * m / shown]);
    }
    if (v->number > 0) {
        XSetForeground(v->display, v->gc, v->colors[ACCENT]);
        XSetLineAttributes(v->display, v->gc, 4, LineSolid, CapRound, JoinRound);
        draw_edge(v, points, v->round.edge);
        XSetLineAttributes(v->display, v->gc, 1, LineSolid, CapButt, JoinMiter);
    }

    int radius = n <= 12 ? 20 : n <= 36 ? 12 : 3;
    for (int i = 1; i <= n; i++) {
        draw_node(v, points[i], i, PALE, radius);
    }
    if (v->number > 0) {
        const int palette[] = {ACCENT, BLUE, GREEN, ORANGE};
        for (int i = 0; i < 2; i++) {
            RevealedColor end = v->round.ends[i];
            int color = end.color <= COLOR_COUNT ? palette[end.color] : ACCENT;
            draw_node(v, points[end.vertex], end.vertex, color, 20);
        }
    }
    text(v, 42, 94 + height - 17, MUTED, "Серые вершины — цвет скрыт");
}

static void draw_opening(const View *v, int x, int y, const RevealedColor *end)
{
    char label[96];
    fill(v, x, y, SIDE_WIDTH - 36, 112, BG);
    snprintf(label, sizeof label, "Вершина %d · цвет %u", end->vertex, (unsigned)end->color);
    text(v, x + 10, y + 18, INK, label);
    draw_text(v, v->hex_font, x + 211, y + 18, end->verified ? GOOD : BAD,
              end->verified ? "Хеш совпал" : "Хеш не совпал");
    text(v, x + 10, y + 41, MUTED, "Хеш");
    snprintf(label, sizeof label, "%.32s", end->hash);
    draw_text(v, v->hex_font, x + 57, y + 41, MUTED, label);
    draw_text(v, v->hex_font, x + 57, y + 57, MUTED, end->hash + 32);
    text(v, x + 10, y + 81, MUTED, "Соль");
    snprintf(label, sizeof label, "%.32s", end->salt);
    draw_text(v, v->hex_font, x + 57, y + 81, MUTED, label);
    draw_text(v, v->hex_font, x + 57, y + 97, MUTED, end->salt + 32);
}

static int finished(const View *v)
{
    return v->rejected || v->number == v->rounds;
}

static void redraw(const View *v, int n, int m, const Edge edges[])
{
    char label[128];
    int side = v->width - SIDE_WIDTH - 24;
    int footer = v->height - 62;
    fill(v, 0, 0, v->width, v->height, BG);
    draw_text(v, v->title_font, 24, 43, INK, "Доказательство с нулевым знанием");
    snprintf(label, sizeof label, "3-раскраска графа    Вершин: %d    Рёбер: %d", n, m);
    text(v, 24, 70, MUTED, label);

    draw_graph(v, n, m, edges, side - 44);
    fill(v, side, 94, SIDE_WIDTH, v->height - 180, PANEL);
    int x = side + 18;
    snprintf(label, sizeof label, "Раунд %d из %d", v->number, v->rounds);
    text(v, x, 126, INK, label);
    fill(v, x, 140, SIDE_WIDTH - 36, 5, PALE);
    if (v->number > 0) {
        fill(v, x, 140, (int)((long long)(SIDE_WIDTH - 36) * v->number / v->rounds), 5, ACCENT);
        snprintf(label, sizeof label, "Зафиксировано цветов: %d", n);
        text(v, x, 169, MUTED, label);
        snprintf(label, sizeof label, "Выбранное ребро: %d — %d", v->round.edge.u, v->round.edge.v);
        text(v, x, 196, INK, label);
        draw_opening(v, x, 212, &v->round.ends[0]);
        draw_opening(v, x, 336, &v->round.ends[1]);
        text(v, x, 478, v->rejected ? BAD : GOOD,
             v->round.ends[0].color == v->round.ends[1].color ? "Цвета концов совпадают" : "Цвета концов различаются");
    } else if (m > 0) {
        text(v, x, 179, MUTED, "Нажмите «Следующий раунд».");
        text(v, x, 203, MUTED, "Проверяющий выберет случайное ребро.");
    } else {
        text(v, x, 179, MUTED, "В графе нет рёбер для проверки.");
    }

    fill(v, 24, footer, 178, 36, finished(v) || v->automatic ? PALE : ACCENT);
    text(v, 38, footer + 23, finished(v) || v->automatic ? MUTED : PANEL, "Следующий раунд");
    fill(v, 214, footer, 170, 36, PALE);
    text(v, 228, footer + 23, finished(v) ? MUTED : INK, v->automatic ? "Пауза" : "Проверить все");
    fill(v, 396, footer, 98, 36, PALE);
    text(v, 410, footer + 23, INK, "Сначала");

    const char *status = "Ожидание";
    int status_color = MUTED;
    if (v->rejected) {
        status = "Доказательство отклонено";
        status_color = BAD;
    } else if (finished(v)) {
        status = "Доказательство принято";
        status_color = GOOD;
    } else if (v->number > 0) {
        status = "Раунд пройден";
        status_color = GOOD;
    }
    text(v, 520, footer + 23, status_color, status);
    XCopyArea(v->display, v->canvas, v->window, v->gc, 0, 0,
              (unsigned)v->width, (unsigned)v->height, 0, 0);
    XFlush(v->display);
}

static void advance(View *v, const Proof *proof)
{
    v->number++;
    v->rejected = !proof_round(proof, &v->round);
    if (finished(v)) {
        v->automatic = 0;
    }
}

static void resize(View *v, int width, int height)
{
    if (v->canvas != None) {
        XFreePixmap(v->display, v->canvas);
    }
    v->width = width < MIN_WIDTH ? MIN_WIDTH : width;
    v->height = height < MIN_HEIGHT ? MIN_HEIGHT : height;
    int depth = DefaultDepth(v->display, DefaultScreen(v->display));
    v->canvas = XCreatePixmap(v->display, v->window, (unsigned)v->width, (unsigned)v->height, (unsigned)depth);
}

int run_gui(const Proof *proof, int n, int m, const Edge edges[], int rounds)
{
    if (setlocale(LC_CTYPE, "C.UTF-8") == NULL) {
        setlocale(LC_CTYPE, "");
    }
    View v = {.display = XOpenDisplay(NULL), .rounds = m > 0 ? rounds : 0};
    if (v.display == NULL) {
        fprintf(stderr, "Не удалось открыть окно X11. Для запуска без окна добавьте --batch.\n");
        return 2;
    }

    v.font = load_font(v.display, "-misc-fixed-medium-r-normal--15-*-*-*-*-*-iso10646-1,fixed");
    v.title_font = load_font(v.display, "-misc-fixed-medium-r-normal--24-*-*-*-*-*-iso10646-1,fixed");
    v.hex_font = load_font(v.display, "-misc-fixed-medium-r-normal--13-*-*-*-*-*-iso10646-1,fixed");
    if (v.font == NULL || v.title_font == NULL || v.hex_font == NULL) {
        fprintf(stderr, "Не удалось загрузить шрифты X11. Установите пакет xfonts-base.\n");
        XCloseDisplay(v.display);
        return 2;
    }

    int screen = DefaultScreen(v.display);
    const char *palette[] = {
        "#eef2f7", "#ffffff", "#172338", "#4e5d73", "#bac6d7", "#244b96", "#e0e8f3",
        "#176847", "#a5283c", "#2559ad", "#15734d", "#a34619"
    };
    for (int i = 0; i < COLOR_TOTAL; i++) {
        XColor actual, exact;
        v.colors[i] = XAllocNamedColor(v.display, DefaultColormap(v.display, screen), palette[i],
                                       &actual, &exact) ? actual.pixel : BlackPixel(v.display, screen);
    }
    v.window = XCreateSimpleWindow(v.display, RootWindow(v.display, screen), 0, 0,
                                   960, 640, 0, v.colors[INK], v.colors[BG]);
    XStoreName(v.display, v.window, "ZK Color");
    Atom close = XInternAtom(v.display, "WM_DELETE_WINDOW", False);
    Atom protocols = XInternAtom(v.display, "WM_PROTOCOLS", False);
    XSetWMProtocols(v.display, v.window, &close, 1);
    XSizeHints hints = {.flags = PMinSize, .min_width = MIN_WIDTH, .min_height = MIN_HEIGHT};
    XSetWMNormalHints(v.display, v.window, &hints);
    XSelectInput(v.display, v.window, ExposureMask | StructureNotifyMask | ButtonPressMask | KeyPressMask);
    v.gc = XCreateGC(v.display, v.window, 0, NULL);
    resize(&v, 960, 640);
    XMapWindow(v.display, v.window);

    for (;;) {
        if (v.automatic && XPending(v.display) == 0) {
            advance(&v, proof);
            if (!v.automatic || v.number % 32 == 0) {
                redraw(&v, n, m, edges);
            }
            continue;
        }

        XEvent event;
        XNextEvent(v.display, &event);
        if (event.type == DestroyNotify
            || (event.type == ClientMessage && event.xclient.message_type == protocols
                && (Atom)event.xclient.data.l[0] == close)) {
            break;
        }
        if (event.type == ConfigureNotify) {
            resize(&v, event.xconfigure.width, event.xconfigure.height);
        } else if (event.type == KeyPress || event.type == ButtonPress) {
            KeySym key = NoSymbol;
            if (event.type == KeyPress) {
                key = XLookupKeysym(&event.xkey, 0);
            } else if (event.xbutton.button == Button1
                       && event.xbutton.y >= v.height - 62 && event.xbutton.y < v.height - 26) {
                int x = event.xbutton.x;
                if (x >= 24 && x < 202) key = XK_space;
                if (x >= 214 && x < 384) key = XK_a;
                if (x >= 396 && x < 494) key = XK_r;
            }
            if (key == XK_Escape) break;
            if (key == XK_r) {
                v.number = v.automatic = v.rejected = 0;
            } else if (!finished(&v)) {
                if (key == XK_a) v.automatic = !v.automatic;
                if (key == XK_space && !v.automatic) advance(&v, proof);
            }
        } else if (event.type != Expose || event.xexpose.count != 0) {
            continue;
        }
        redraw(&v, n, m, edges);
    }

    XFreePixmap(v.display, v.canvas);
    XFreeGC(v.display, v.gc);
    XFreeFontSet(v.display, v.hex_font);
    XFreeFontSet(v.display, v.title_font);
    XFreeFontSet(v.display, v.font);
    XCloseDisplay(v.display);
    return v.rejected ? 1 : finished(&v) ? 0 : 2;
}
