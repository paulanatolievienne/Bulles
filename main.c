#include "jeu.h"
#include <stdio.h>

/* ================================================================ main */
int main(void){
    allegro_init();
    install_keyboard();
    install_mouse();
    install_timer();
    install_sound(DIGI_AUTODETECT, MIDI_AUTODETECT, NULL);

    set_color_depth(32);
    srand(time(NULL));

    int deskw, deskh;
    get_desktop_resolution(&deskw, &deskh);

    int ok = 0;
    if(!ok) ok = set_gfx_mode(GFX_AUTODETECT_FULLSCREEN, deskw, deskh, 0, 0) == 0;
    if(!ok) ok = set_gfx_mode(GFX_AUTODETECT_WINDOWED,   LARGEUR, HAUTEUR, 0, 0) == 0;

    if(!ok){
        printf("Erreur mode graphique\n");
        return -1;
    }

    Assets a;
    memset(&a, 0, sizeof(a));
    a.voice = -1;

    /* ---- bitmaps ---- */
    a.menu_bg        = load_bitmap("les simpson fonds d'ecran.bmp", NULL);
    a.nuages_bg      = load_bitmap("Nuage.bmp",                     NULL);
    a.bg[0]          = load_bitmap("Simpson.bmp",                   NULL);
    a.bg[1]          = load_bitmap("canapé homer.bmp",              NULL);
    a.bg[2]          = load_bitmap("Canapé 2 .bmp",                 NULL);
    a.bg[3]          = load_bitmap("Canapée niv 4.BMP",             NULL);

    a.homer          = load_bitmap("homer.bmp",                     NULL);
    a.homer_immortel = load_bitmap("Homer surpuissant .bmp",        NULL);
    a.homer_droite   = load_bitmap("Homer vers la droite.bmp",      NULL);
    a.homer_gauche   = load_bitmap("Homer vers la gauche.bmp",      NULL);
    a.choix_maggie   = load_bitmap("Choix perso maggie.bmp",        NULL);
    a.choix_marge    = load_bitmap("Choix perso marge.bmp",         NULL);

    a.donut          = load_bitmap("canette duff.bmp",              NULL);
    a.bulle_img      = load_bitmap("Balle simpson .bmp",            NULL);
    a.boss_img       = load_bitmap("Boss finale.bmp",               NULL);
    a.feu_img        = load_bitmap("Feux.bmp",                      NULL);
    a.cd_attentifs   = load_bitmap("attentifs.bmp",                 NULL);
    a.cd_trois       = load_bitmap("Troix.bmp",                     NULL);
    a.cd_deux        = load_bitmap("Deux.bmp",                      NULL);
    a.cd_un          = load_bitmap("Un.bmp",                        NULL);
    a.gameover_bg    = load_bitmap("Fonds d'ecran game over.bmp",   NULL);
    a.youwinn_bg     = load_bitmap("You win.bmp",                   NULL);
    a.highscore_bg   = load_bitmap("moto en feu.bmp",               NULL);

    /* ---- son ---- */
    a.musique_menu     = load_sample("generique.wav");
    a.son_countdown    = load_sample("cerveau_atoidejouer.wav");
    a.son_laser        = load_sample("ou_jaietelaserifie.wav");
    a.son_niveau_gagne = load_sample("ouff_cestfini.wav");
    if(!a.musique_menu) a.musique_menu = load_sample("simpsons.wav");
    if(!a.musique_menu) a.musique_menu = load_sample("generique_simpsons.wav");
    if(!a.musique_menu)
        allegro_message("Musique introuvable (generique.wav). Le menu sera silencieux.");

    /* ---- verifications essentielles ---- */
    if(!a.menu_bg || !a.bg[0] || !a.homer || !a.homer_immortel || !a.donut){
        allegro_message("Erreur chargement images essentielles !");
        return -1;
    }

    /* ---- avertissements non bloquants ---- */
    if(!a.nuages_bg)    allegro_message("'Nuage.bmp' introuvable.");
    if(!a.bg[1])        allegro_message("'canapé homer.bmp' introuvable.");
    if(!a.bg[2])        allegro_message("'Canapé 2 .bmp' introuvable.");
    if(!a.bg[3])        allegro_message("'Canapée niv 4.BMP' introuvable.");
    if(!a.homer_droite) allegro_message("'Homer vers la droite.bmp' introuvable - sprite neutre utilise.");
    if(!a.homer_gauche) allegro_message("'Homer vers la gauche.bmp' introuvable - sprite neutre utilise.");
    if(!a.bulle_img)    allegro_message("'Balle simpson .bmp' introuvable.");
    if(!a.boss_img)     allegro_message("'Boss finale.bmp' introuvable.");
    if(!a.feu_img)      allegro_message("'Feux.bmp' introuvable.");
    if(!a.gameover_bg)  allegro_message("'Fonds d'ecran game over.bmp' introuvable.");
    if(!a.youwinn_bg)   allegro_message("'You win.bmp' introuvable.");
    if(!a.highscore_bg) allegro_message("'moto en feu.bmp' introuvable.");

    /* ---- splash puis boucle principale ---- */
    afficher_splash(a.menu_bg, &a);

    while(1){
        int niv = 1, sc = 0;
        int choix = menu(&a);

        if(choix == 0){
            /* nouvelle partie 1 joueur */
            char pseudo[32] = "";
            int perso = 0;
            saisir_pseudo(a.nuages_bg, pseudo, sizeof(pseudo), &perso, &a);
            if(!strlen(pseudo)) strcpy(pseudo, "Joueur");
            int score_total = 0;
            int bonus_used[3] = {0,0,0};
            int res = 1;
            for(int n = 1; n <= MAX_LEVELS && res == 1; n++)
                res = jouer_niveau(&a, n, &score_total, pseudo, bonus_used, perso);

        } else if(choix == 1){
            /* 2 JOUEURS : co-op */
            char pseudo1[32] = "", pseudo2[32] = "";
            int perso1 = 0, perso2 = 0;
            saisir_pseudo(a.nuages_bg, pseudo1, sizeof(pseudo1), &perso1, &a);
            if(!strlen(pseudo1)) strcpy(pseudo1, "Joueur1");
            saisir_pseudo(a.nuages_bg, pseudo2, sizeof(pseudo2), &perso2, &a);
            if(!strlen(pseudo2)) strcpy(pseudo2, "Joueur2");
            int score_total = 0;
            int res = 1;
            for(int n = 1; n <= MAX_LEVELS && res == 1; n++)
                res = jouer_niveau_2joueurs(&a, n, &score_total, pseudo1, pseudo2, perso1, perso2);

        } else if(choix == 2){
            /* REPRENDRE PARTIE */
            char pseudo[32] = "";
            int niv_save = 0, score_save = 0;
            reprendre_partie(a.nuages_bg, pseudo, sizeof(pseudo), &niv_save, &score_save);
            if(niv_save > 0){
                int score_total = score_save;
                int bonus_used[3] = {0,0,0};
                int res = 1;
                for(int n = niv_save; n <= MAX_LEVELS && res == 1; n++)
                    res = jouer_niveau(&a, n, &score_total, pseudo, bonus_used, 0);
            }

        } else if(choix == 3){
            /* CHOISIR NIVEAU */
            choisir_niveau(a.nuages_bg, &niv, &sc);
            if(niv != 0){
                char pseudo[32] = "";
                int perso = 0;
                saisir_pseudo(a.nuages_bg, pseudo, sizeof(pseudo), &perso, &a);
                if(!strlen(pseudo)) strcpy(pseudo, "Joueur");
                int score_total = sc;
                int bonus_used[3] = {0,0,0};
                int res = 1;
                for(int n = niv; n <= MAX_LEVELS && res == 1; n++)
                    res = jouer_niveau(&a, n, &score_total, pseudo, bonus_used, perso);
            }
        } else if(choix == 4){
            afficher_regles(a.nuages_bg);
        } else if(choix == 5){
            afficher_highscores(a.highscore_bg);
        } else {
            break; /* QUITTER (choix == 6) ou ESC */
        }
    }

    /* ---- liberation memoire ---- */
    destroy_bitmap(a.menu_bg);
    if(a.nuages_bg)    destroy_bitmap(a.nuages_bg);
    for(int i = 0; i < 4; i++) if(a.bg[i]) destroy_bitmap(a.bg[i]);
    destroy_bitmap(a.homer);
    destroy_bitmap(a.homer_immortel);
    if(a.homer_droite)  destroy_bitmap(a.homer_droite);
    if(a.homer_gauche)  destroy_bitmap(a.homer_gauche);
    if(a.choix_maggie)  destroy_bitmap(a.choix_maggie);
    if(a.choix_marge)   destroy_bitmap(a.choix_marge);
    destroy_bitmap(a.donut);
    if(a.bulle_img)    destroy_bitmap(a.bulle_img);
    if(a.boss_img)     destroy_bitmap(a.boss_img);
    if(a.feu_img)      destroy_bitmap(a.feu_img);
    if(a.cd_attentifs) destroy_bitmap(a.cd_attentifs);
    if(a.cd_trois)     destroy_bitmap(a.cd_trois);
    if(a.cd_deux)      destroy_bitmap(a.cd_deux);
    if(a.cd_un)        destroy_bitmap(a.cd_un);
    if(a.gameover_bg)  destroy_bitmap(a.gameover_bg);
    if(a.youwinn_bg)   destroy_bitmap(a.youwinn_bg);
    if(a.highscore_bg) destroy_bitmap(a.highscore_bg);
    if(a.musique_menu)     destroy_sample(a.musique_menu);
    if(a.son_countdown)    destroy_sample(a.son_countdown);
    if(a.son_laser)        destroy_sample(a.son_laser);
    if(a.son_niveau_gagne) destroy_sample(a.son_niveau_gagne);

    return 0;
}
END_OF_MAIN()