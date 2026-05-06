#ifndef JEU_H
#define JEU_H

#include <allegro.h>

/* ================================================================ constantes */
#define LARGEUR    800
#define HAUTEUR    600
#define MAX_TIRS     120
#define MAX_BULLES   50
#define MAX_LEVELS   4

#define VY_BOUNCE    (-30)
#define BOSS_HP_MAX  30

/* highscores objectifs */
#define HS_NIV1  8
#define HS_NIV2  18
#define HS_NIV3  36
#define HS_NIV4  66

/* tir normal 0.4s = 24 frames ; rafale 0.3s = 18 frames */
#define TIR_NORMAL   24
#define TIR_RAFALE   8
/* duree bonus 5s = 300 frames */
#define DUR_BONUS    300

/* taille Homer agrandie */
#define HOMER_W      65
#define HOMER_H      65

/* ================================================================ types */
typedef struct { int x,y,vx,vy,taille,active,hp; } Bulle;

/* chaque tir a sa propre vitesse x/y */
typedef struct { int x,y,vx,vy,active; } Tir;

typedef struct {
    BITMAP *menu_bg, *nuages_bg, *bg[4];
    BITMAP *homer, *homer_immortel;
    BITMAP *homer_droite, *homer_gauche;   /* NEW : sprites directionnels */
    BITMAP *donut, *bulle_img, *boss_img, *feu_img;
    BITMAP *gameover_bg, *youwinn_bg, *highscore_bg;
    BITMAP *cd_attentifs, *cd_trois, *cd_deux, *cd_un;
    SAMPLE *musique_menu;                  /* NEW : generique Simpsons */
    int voice;

} Assets;

/* ================================================================ prototypes utilitaires */
int  rayon_bulles(int t);

/* ================================================================ prototypes highscores */
void charger_scores(int s[MAX_LEVELS]);
int  charger_hs(int niv);
void sauvegarder_hs(int niv, int score);

/* ================================================================ prototypes affichage */
void grd_texte(BITMAP *dst, const char *txt, int cx, int cy, int sc, int col);
void afficher_splash(BITMAP *bg, Assets *a);
void compte_a_rebours(BITMAP *buf, Assets *a);
void saisir_pseudo(BITMAP *bg, char *pseudo, int maxlen);
void afficher_victoire(BITMAP *buf, BITMAP *bg, BITMAP *win_bg, int score, const char *pseudo);
void afficher_gameover(BITMAP *buf, BITMAP *go_bg, int score, int niv,
                   const char *pseudo, Assets *a);
void afficher_timeout(BITMAP *buf, BITMAP *go_bg, int score, int niv,
                  const char *pseudo, Assets *a);

/* ================================================================ prototypes menus */
int  menu(Assets *a);                      /* MODIFIE : reçoit Assets* pour la musique */
void choisir_niveau(BITMAP *bg, int *niv_out, int *score_out);
void afficher_regles(BITMAP *bg);
void afficher_highscores(BITMAP *hs_bg);

/* ================================================================ prototypes bulles */
int  compter_bulles(Bulle *b);
void apparition_bulles(Bulle *b, int niv);
void separer_bulle(Bulle *b, int idx);

/* ================================================================ prototypes bonus */
void bonus_boutons(BITMAP *buf,
    int used_r, int used_b, int used_v,
    int active_r, int active_b, int active_v,
    int timer_r, int timer_b, int timer_v);

/* ================================================================ prototype jeu */
int jouer_niveau(Assets *a, int niv, int *score_total, const char *pseudo, int *bonus_used);

#endif /* JEU_H */