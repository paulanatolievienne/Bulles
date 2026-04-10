#include <allegro.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define LARGEUR    800
#define HAUTEUR    600
#define MAX_TIRS   50
#define MAX_BULLES 50
#define MAX_LEVELS 3

/* ------------------------------------------------------------------ types */

typedef struct {
    int x, y, vx, vy, taille, active;
} Bulle;
rrr
typedef struct {
    BITMAP *menu_bg, *bg[3], *homer, *homer_immortel;
    BITMAP *donut, *bulle_img, *gameover_bg, *youwinn_bg;
} Assets;

/* --------------------------------------------------------------- utilitaires */

static int bubble_radius(int taille) {
    int table[][2] = { {2,30},{4,40},{8,50},{16,60},{32,70} };
    for (int i = 0; i < 5; i++)
        if (table[i][0] == taille) return table[i][1];
    return 40;
}

/* ------------------------------------------------------------ highscores */

static void load_scores(int scores[MAX_LEVELS]) {
    for (int i = 0; i < MAX_LEVELS; i++) scores[i] = 0;
    FILE *f = fopen("highscore.txt", "r");
    if (f) { for (int i = 0; i < MAX_LEVELS; i++) fscanf(f, "%d", &scores[i]); fclose(f); }
}

static int  load_highscore(int niveau) { int s[MAX_LEVELS]; load_scores(s); return s[niveau-1]; }

static void save_highscore(int niveau, int score) {
    int s[MAX_LEVELS]; load_scores(s);
    if (score > s[niveau-1]) s[niveau-1] = score;
    FILE *f = fopen("highscore.txt", "w");
    if (f) { for (int i = 0; i < MAX_LEVELS; i++) fprintf(f, "%d ", s[i]); fclose(f); }
}

/* ----------------------------------------------------------- rendu texte */

static void draw_big_text(BITMAP *dst, const char *txt, int cx, int cy, int scale, int col) {
    int len = strlen(txt);
    int sx = cx - len * 8 * scale / 2;
    int sy = cy - 8 * scale / 2;
    int offsets[8][2] = {{-scale,0},{scale,0},{0,-scale},{0,scale},{-scale,-scale},{scale,-scale},{-scale,scale},{scale,scale}};
    for (int o = 0; o < 8; o++)
        for (int i = 0; i < len; i++)
            for (int py = 0; py < 8; py++)
                for (int px = 0; px < 8; px++)
                    textprintf_ex(dst, font, sx+i*8*scale+px*scale+offsets[o][0], sy+py*scale+offsets[o][1], makecol(0,0,0), -1, "%c", txt[i]);
    for (int i = 0; i < len; i++)
        for (int py = 0; py < 8; py++)
            for (int px = 0; px < 8; px++)
                textprintf_ex(dst, font, sx+i*8*scale+px*scale, sy+py*scale, col, -1, "%c", txt[i]);
}

/* ------------------------------------------------------------ ecrans communs */

static void countdown(BITMAP *buf, BITMAP *bg) {
    for (int c = 3; c > 0; c--) {
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, LARGEUR, HAUTEUR);
        char cs[2] = { '0'+c, '\0' };
        draw_big_text(buf, cs, LARGEUR/2, HAUTEUR/2, 20, makecol(128,0,128));
        blit(buf, screen, 0, 0, 0, 0, LARGEUR, HAUTEUR);
        rest(1000);
    }
}

static void show_bravo(BITMAP *buf, BITMAP *bg, int score, int niveau, BITMAP *youwinn_bg) {
    save_highscore(niveau, score);
    while (!key[KEY_ENTER] && !key[KEY_ESC]) {
        clear_bitmap(buf);
        stretch_sprite(buf, youwinn_bg ? youwinn_bg : bg, 0, 0, LARGEUR, HAUTEUR);
        textprintf_centre_ex(buf, font, LARGEUR/2, HAUTEUR-60, makecol(255,255,255), -1, "Score : %d", score);
        textprintf_centre_ex(buf, font, LARGEUR/2, HAUTEUR-40, makecol(255,220,0),   -1, "Meilleur score Niv %d : %d", niveau, load_highscore(niveau));
        textprintf_centre_ex(buf, font, LARGEUR/2, HAUTEUR-20, makecol(200,200,200), -1, "ENTREE pour continuer");
        blit(buf, screen, 0, 0, 0, 0, LARGEUR, HAUTEUR);
        rest(16);
    }
    while (key[KEY_ENTER] || key[KEY_ESC]) rest(10);
}

static void show_gameover(BITMAP *buf, BITMAP *gameover_bg, int score, int niveau) {
    save_highscore(niveau, score);
    while (!key[KEY_ENTER] && !key[KEY_ESC]) {
        clear_bitmap(buf);
        if (gameover_bg) stretch_sprite(buf, gameover_bg, 0, 0, LARGEUR, HAUTEUR);
        else             clear_to_color(buf, makecol(20,0,0));
        int gy = HAUTEUR/2 + 120;
        textprintf_centre_ex(buf, font, LARGEUR/2, gy,    makecol(255,255,255), -1, "Score : %d", score);
        textprintf_centre_ex(buf, font, LARGEUR/2, gy+20, makecol(255,220,0),   -1, "Meilleur score Niv %d : %d", niveau, load_highscore(niveau));
        textprintf_centre_ex(buf, font, LARGEUR/2, HAUTEUR-30, makecol(200,200,200), -1, "ENTREE = menu");
        blit(buf, screen, 0, 0, 0, 0, LARGEUR, HAUTEUR);
        rest(16);
    }
    while (key[KEY_ENTER] || key[KEY_ESC]) rest(10);
}

/* -------------------------------------------------------------------- menu */

static int menu(BITMAP *menu_bg) {
    BITMAP *buf = create_bitmap(LARGEUR, HAUTEUR);
    int choix = 0;
    while (key[KEY_ENTER]) rest(10);
    const char *items[3] = {"JOUER", "HIGHSCORE", "QUITTER"};

    while (!key[KEY_ESC]) {
        clear_bitmap(buf);
        stretch_sprite(buf, menu_bg, 0, 0, LARGEUR, HAUTEUR);
        textprintf_centre_ex(buf, font, LARGEUR/2, 100, makecol(255,220,0), -1, "=== SIMPSON BUBBLE ===");
        for (int i = 0; i < 3; i++) {
            int col = (choix == i) ? makecol(255,255,0) : makecol(255,255,255);
            textprintf_centre_ex(buf, font, LARGEUR/2, 200+i*50, col, -1,
                choix == i ? "> %s <" : "  %s  ", items[i]);
        }
        textprintf_centre_ex(buf, font, LARGEUR/2, HAUTEUR-40, makecol(180,180,180), -1, "HAUT/BAS pour naviguer   ENTREE pour valider");
        blit(buf, screen, 0, 0, 0, 0, LARGEUR, HAUTEUR);
        if (key[KEY_DOWN]) { choix = (choix+1)%3; rest(180); }
        if (key[KEY_UP])   { choix = (choix+2)%3; rest(180); }
        if (key[KEY_ENTER]){ destroy_bitmap(buf); return choix; }
        rest(16);
    }
    destroy_bitmap(buf);
    return 2;
}

/* ------------------------------------------------------------------- bulles */

static int count_bulles(Bulle *bulles) {
    int n = 0;
    for (int i = 0; i < MAX_BULLES; i++) if (bulles[i].active) n++;
    return n;
}

static void spawn_bulles(Bulle *bulles, int niveau) {
    for (int i = 0; i < MAX_BULLES; i++) bulles[i].active = 0;
    int configs[3][3] = { {1,8,0}, {1,16,0}, {2,16,16} }; /* nb, taille1, taille2 */
    int nb = configs[niveau-1][0];
    for (int i = 0; i < nb; i++) {
        int t = configs[niveau-1][i+1];
        int r = bubble_radius(t);
        bulles[i] = (Bulle){ rand()%(LARGEUR-r*2)+r, rand()%150+50, (rand()%2?1:-1), -1, t, 1 };
    }
}

static void split_bulle(Bulle *bulles, int idx) {
    int ns = bulles[idx].taille / 2;
    int vx[2] = {-1, 1};
    for (int k = 0, found = 0; k < MAX_BULLES && found < 2; k++) {
        if (!bulles[k].active) {
            bulles[k] = (Bulle){ bulles[idx].x, bulles[idx].y, vx[found], -1, ns, 1 };
            found++;
        }
    }
}

/* jeu niveau */

static int play_niveau(Assets *a, int niveau, int *score_total) {
    BITMAP *buf = create_bitmap(LARGEUR, HAUTEUR);
    BITMAP *bg  = a->bg[niveau-1] ? a->bg[niveau-1] : a->bg[0];

    const int HOMER_W = 50, HOMER_H = 50;
    int x = LARGEUR/2, y = HAUTEUR - HOMER_H;
    int tir_x[MAX_TIRS], tir_y[MAX_TIRS], tir_actif[MAX_TIRS];
    for (int i = 0; i < MAX_TIRS; i++) tir_actif[i] = 0;

    Bulle bulles[MAX_BULLES];
    spawn_bulles(bulles, niveau);

    int gameover = 0, gagne = 0;
    int immortal = 1, immortal_timer = 120, compteur = 0;
    const int TIR_INTERVAL = (niveau == 1) ? 24 : 15;

    countdown(buf, bg);

    while (!key[KEY_ESC] && !gameover && !gagne) {

        /* -- deplacement joueur */
        if (key[KEY_LEFT])  x -= 16;
        if (key[KEY_RIGHT]) x += 16;
        if (x < 0)                  x = 0;
        if (x > LARGEUR - HOMER_W)  x = LARGEUR - HOMER_W;

        /* -- tirs automatiques */
        if (++compteur > TIR_INTERVAL) {
            compteur = 0;
            int multi = key[KEY_M];
            int offsets[3] = {0, -20, 20};
            int nb_tirs = multi ? 3 : 1;
            for (int slot = 0, spawned = 0; slot < MAX_TIRS && spawned < nb_tirs; slot++) {
                if (!tir_actif[slot]) {
                    tir_actif[slot] = 1;
                    tir_x[slot] = x + HOMER_W/2 + offsets[spawned];
                    tir_y[slot] = y;
                    spawned++;
                }
            }
        }
        for (int i = 0; i < MAX_TIRS; i++)
            if (tir_actif[i] && (tir_y[i] -= 10) < 0) tir_actif[i] = 0;

        /* -- physique bulles */
        for (int i = 0; i < MAX_BULLES; i++) {
            if (!bulles[i].active) continue;
            int r = bubble_radius(bulles[i].taille);
            bulles[i].x += bulles[i].vx;
            bulles[i].vy += 1;
            bulles[i].y  += bulles[i].vy;
            if (bulles[i].y > HAUTEUR - r*2) { bulles[i].y = HAUTEUR - r*2; bulles[i].vy = -bulles[i].vy; }
            if (bulles[i].y < 0)              { bulles[i].y = 0;             bulles[i].vy = -bulles[i].vy; }
            if (bulles[i].x < 0 || bulles[i].x > LARGEUR - r*2) bulles[i].vx = -bulles[i].vx;
        }

        /* -- collisions tirs / bulles */
        for (int i = 0; i < MAX_BULLES; i++) {
            if (!bulles[i].active) continue;
            int r = bubble_radius(bulles[i].taille);
            for (int j = 0; j < MAX_TIRS; j++) {
                if (!tir_actif[j]) continue;
                if (tir_x[j] > bulles[i].x && tir_x[j] < bulles[i].x + r*2 &&
                    tir_y[j] > bulles[i].y && tir_y[j] < bulles[i].y + r*2) {
                    tir_actif[j] = 0;
                    (*score_total)++;
                    if (bulles[i].taille > 2) split_bulle(bulles, i);
                    bulles[i].active = 0;
                    break;
                }
            }
        }

        if (count_bulles(bulles) == 0) { gagne = 1; continue; }

        /* -- collision joueur / bulles */
        if (!immortal) {
            for (int i = 0; i < MAX_BULLES && !gameover; i++) {
                if (!bulles[i].active) continue;
                int r = bubble_radius(bulles[i].taille);
                if (x + HOMER_W > bulles[i].x && x < bulles[i].x + r*2 &&
                    y + HOMER_H > bulles[i].y && y < bulles[i].y + r*2)
                    gameover = 1;
            }
        } else if (--immortal_timer <= 0) immortal = 0;

        /* -- rendu */
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, LARGEUR, HAUTEUR);
        stretch_sprite(buf, immortal ? a->homer_immortel : a->homer, x, y, HOMER_W, HOMER_H);

        for (int i = 0; i < MAX_TIRS; i++)
            if (tir_actif[i]) stretch_sprite(buf, a->donut, tir_x[i], tir_y[i], 30, 30);

        for (int i = 0; i < MAX_BULLES; i++) {
            if (!bulles[i].active) continue;
            int r = bubble_radius(bulles[i].taille), d = r*2;
            if (a->bulle_img) {
                BITMAP *scaled = create_bitmap(d, d);
                clear_to_color(scaled, makecol(255,0,255));
                stretch_sprite(scaled, a->bulle_img, 0, 0, d, d);
                draw_sprite(buf, scaled, bulles[i].x, bulles[i].y);
                destroy_bitmap(scaled);
            } else {
                circlefill(buf, bulles[i].x+r, bulles[i].y+r, r, makecol(0,150,255));
            }
        }
        textprintf_ex(buf, font, 10, 10, makecol(255,255,255), -1, "Score: %d", *score_total);
        textprintf_ex(buf, font, 10, 22, makecol(255,255,0),   -1, "Niveau: %d", niveau);
        blit(buf, screen, 0, 0, 0, 0, LARGEUR, HAUTEUR);
        rest(16);
    }

    /* -- fin de niveau */
    int resultat;
    if (gagne) {
        if (niveau < MAX_LEVELS) {
            for (int f = 0; f < 120; f++) {
                clear_bitmap(buf);
                stretch_sprite(buf, bg, 0, 0, LARGEUR, HAUTEUR);
                draw_big_text(buf, "NIVEAU SUIVANT !", LARGEUR/2, HAUTEUR/2, 5,
                    (f/15)%2 ? makecol(0,255,0) : makecol(255,255,0));
                blit(buf, screen, 0, 0, 0, 0, LARGEUR, HAUTEUR);
                rest(16);
            }
        } else {
            show_bravo(buf, bg, *score_total, niveau, a->youwinn_bg);
        }
        resultat = 1;
    } else if (gameover) {
        show_gameover(buf, a->gameover_bg, *score_total, niveau);
        resultat = 0;
    } else {
        resultat = -1; /* ESC */
    }

    destroy_bitmap(buf);
    return resultat;
}

/* -------------------------------------------------------------------- main */

int main(void) {
    allegro_init();
    install_keyboard();
    install_timer();
    set_color_depth(32);
    srand(time(NULL));
    if (set_gfx_mode(GFX_AUTODETECT_WINDOWED, LARGEUR, HAUTEUR, 0, 0) != 0) {
        printf("Erreur mode graphique\n"); return -1;
    }

    Assets a = {0};
    a.menu_bg        = load_bitmap("Canapé famille .bmp",         NULL);
    a.bg[0]          = load_bitmap("Simpson.bmp",                 NULL);
    a.bg[1]          = load_bitmap("Bart .BMP",                   NULL);
    a.bg[2]          = load_bitmap("Canapé 2 .bmp",               NULL);
    a.homer          = load_bitmap("homer.bmp",                   NULL);
    a.homer_immortel = load_bitmap("Homer surpuissant .bmp",      NULL);
    a.donut          = load_bitmap("canette duff.bmp",            NULL);
    a.bulle_img      = load_bitmap("Balle simpson .bmp",          NULL);
    a.gameover_bg    = load_bitmap("Fonds d'ecran game over.bmp", NULL);
    a.youwinn_bg     = load_bitmap("You win.bmp",                 NULL);

    if (!a.menu_bg || !a.bg[0] || !a.homer || !a.homer_immortel || !a.donut) {
        allegro_message("Erreur chargement images !"); return -1;
    }
    if (!a.bg[1])       allegro_message("Attention : 'Bart .BMP' introuvable.");
    if (!a.bg[2])       allegro_message("Attention : 'Canapé 2 .bmp' introuvable.");
    if (!a.bulle_img)   allegro_message("Attention : 'Balle simpson .bmp' introuvable.");
    if (!a.gameover_bg) allegro_message("Attention : 'Fonds d'ecran game over.bmp' introuvable.");
    if (!a.youwinn_bg)  allegro_message("Attention : 'You win.bmp' introuvable.");

    while (1) {
        int choix = menu(a.menu_bg);
        if (choix == 0) {
            int score = 0;
            for (int niv = 1; niv <= MAX_LEVELS && play_niveau(&a, niv, &score) == 1; niv++);
        } else if (choix == 1) {
            clear_to_color(screen, makecol(0,0,0));
            textprintf_centre_ex(screen, font, LARGEUR/2, 150, makecol(255,220,0), -1, "=== MEILLEURS SCORES ===");
            for (int i = 0; i < MAX_LEVELS; i++)
                textprintf_centre_ex(screen, font, LARGEUR/2, 220+i*40, makecol(255,255,255), -1,
                    "Niveau %d  :  %d", i+1, load_highscore(i+1));
            textprintf_centre_ex(screen, font, LARGEUR/2, HAUTEUR-40, makecol(255,255,0), -1,
                "Appuyez sur une touche pour revenir au menu");
            readkey();
        } else break;
    }

    /* liberation memoire */
    destroy_bitmap(a.menu_bg);
    for (int i = 0; i < 3; i++) if (a.bg[i]) destroy_bitmap(a.bg[i]);
    destroy_bitmap(a.homer);
    destroy_bitmap(a.homer_immortel);
    destroy_bitmap(a.donut);
    if (a.bulle_img)   destroy_bitmap(a.bulle_img);
    if (a.gameover_bg) destroy_bitmap(a.gameover_bg);
    if (a.youwinn_bg)  destroy_bitmap(a.youwinn_bg);
    return 0;
}
END_OF_MAIN()