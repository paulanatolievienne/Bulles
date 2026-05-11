#include "jeu.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ================================================================ utilitaires */
int rayon_bulles(int t){
    int tab[][2] = {{2,30},{4,40},{8,50},{16,60},{32,80}};
    for(int i = 0; i < 5; i++) if(tab[i][0] == t) return tab[i][1];
    return 40;
}

/* ================================================================ musique */
void musique_start(Assets *a){
    if(!a->musique_menu) return;
    if(a->voice >= 0 && voice_get_position(a->voice) >= 0) return;
    if(a->voice >= 0){ deallocate_voice(a->voice); a->voice = -1; }
    a->voice = play_sample(a->musique_menu, 220, 128, 1000, TRUE);
}

void musique_stop(Assets *a){
    if(!a->musique_menu) return;
    if(a->voice >= 0){
        voice_stop(a->voice);
        deallocate_voice(a->voice);
        a->voice = -1;
    } else {
        stop_sample(a->musique_menu);
    }
}

/* ================================================================ highscores */
void charger_scores(int s[MAX_LEVELS]){
    for(int i = 0; i < MAX_LEVELS; i++) s[i] = 0;
    FILE *f = fopen("highscore.txt","r");
    if(f){ for(int i = 0; i < MAX_LEVELS; i++) fscanf(f,"%d",&s[i]); fclose(f); }
}

int charger_hs(int niv){
    int s[MAX_LEVELS]; charger_scores(s); return s[niv-1];
}

void sauvegarder_hs(int niv, int score){
    int s[MAX_LEVELS]; charger_scores(s);
    if(score > s[niv-1]) s[niv-1] = score;
    FILE *f = fopen("highscore.txt","w");
    if(f){ for(int i = 0; i < MAX_LEVELS; i++) fprintf(f,"%d ",s[i]); fclose(f); }
}

/* ================================================================ sauvegarde parties */

/* sauvegarde ou mise a jour de la partie dans sauvegardes.txt */
void sauvegarder_partie(const char *pseudo, int niv, int score){
    char pseudos[MAX_SAUVEGARDES][MAX_PSEUDO];
    int  niveaux[MAX_SAUVEGARDES];
    int  scores_sv[MAX_SAUVEGARDES];
    int  nb = 0;

    FILE *f = fopen(SAVE_FILE, "r");
    if(f){
        char ligne[128];
        while(nb < MAX_SAUVEGARDES && fgets(ligne, sizeof(ligne), f)){
            char p[MAX_PSEUDO]; int v, s;
            if(sscanf(ligne, "%31[^;];%d;%d", p, &v, &s) == 3){
                strncpy(pseudos[nb], p, MAX_PSEUDO-1);
                pseudos[nb][MAX_PSEUDO-1] = '\0';
                niveaux[nb]   = v;
                scores_sv[nb] = s;
                nb++;
            }
        }
        fclose(f);
    }

    /* mise a jour ou ajout */
    int trouve = -1;
    for(int i = 0; i < nb; i++)
        if(strcmp(pseudos[i], pseudo) == 0){ trouve = i; break; }

    if(trouve >= 0){
        niveaux[trouve]   = niv;
        scores_sv[trouve] = score;
    } else if(nb < MAX_SAUVEGARDES){
        strncpy(pseudos[nb], pseudo, MAX_PSEUDO-1);
        pseudos[nb][MAX_PSEUDO-1] = '\0';
        niveaux[nb]   = niv;
        scores_sv[nb] = score;
        nb++;
    }

    f = fopen(SAVE_FILE, "w");
    if(f){
        for(int i = 0; i < nb; i++)
            fprintf(f, "%s;%d;%d\n", pseudos[i], niveaux[i], scores_sv[i]);
        fclose(f);
    }
}

/* charge la sauvegarde d'un pseudo, retourne 1 si trouvee */
int charger_partie(const char *pseudo, int *niv_out, int *score_out){
    FILE *f = fopen(SAVE_FILE, "r");
    if(!f) return 0;
    char ligne[128];
    while(fgets(ligne, sizeof(ligne), f)){
        char p[MAX_PSEUDO]; int v, s;
        if(sscanf(ligne, "%31[^;];%d;%d", p, &v, &s) == 3){
            if(strcmp(p, pseudo) == 0){
                *niv_out   = v;
                *score_out = s;
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    return 0;
}

/* ecran de reprise : liste des sauvegardes, HAUT/BAS pour naviguer, ENTREE pour charger */
void reprendre_partie(BITMAP *bg, char *pseudo_out, int maxlen, int *niv_out, int *score_out){
    char pseudos[MAX_SAUVEGARDES][MAX_PSEUDO];
    int  niveaux[MAX_SAUVEGARDES];
    int  scores_sv[MAX_SAUVEGARDES];
    int  nb = 0;

    FILE *f = fopen(SAVE_FILE, "r");
    if(f){
        char ligne[128];
        while(nb < MAX_SAUVEGARDES && fgets(ligne, sizeof(ligne), f)){
            char p[MAX_PSEUDO]; int v, s;
            if(sscanf(ligne, "%31[^;];%d;%d", p, &v, &s) == 3){
                strncpy(pseudos[nb], p, MAX_PSEUDO-1);
                pseudos[nb][MAX_PSEUDO-1] = '\0';
                niveaux[nb]   = v;
                scores_sv[nb] = s;
                nb++;
            }
        }
        fclose(f);
    }

    *niv_out = 0;
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    while(keypressed()) readkey();

    int pw = 500, px = (SCREEN_W - pw) / 2;

    /* --- aucune sauvegarde --- */
    if(nb == 0){
        int ph = 160, py = (SCREEN_H - ph) / 2;
        while(!key[KEY_ENTER] && !key[KEY_ESC]){
            clear_bitmap(buf);
            stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
            rectfill(buf, px, py, px+pw, py+ph, makecol(0,0,0));
            rect(buf,    px, py, px+pw, py+ph, makecol(255,220,0));
            textprintf_centre_ex(buf,font,SCREEN_W/2,py+20, makecol(255,220,0),-1,"REPRENDRE UNE PARTIE");
            hline(buf, px+10, py+40, px+pw-10, makecol(255,220,0));
            textprintf_centre_ex(buf,font,SCREEN_W/2,py+70, makecol(255,80,80),-1,"Aucune sauvegarde trouvee.");
            textprintf_centre_ex(buf,font,SCREEN_W/2,py+ph-25,makecol(200,170,0),-1,"ENTREE / ESC = retour");
            blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
            rest(16);
        }
        while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
        destroy_bitmap(buf);
        return;
    }

    /* --- liste navigable --- */
    const int MAX_VISIBLE = 6;
    const int LINE_H      = 36;
    int ph  = 80 + MAX_VISIBLE * LINE_H;
    int py  = (SCREEN_H - ph) / 2;
    int choix = 0, scroll = 0;

    while(!key[KEY_ESC]){
        /* fenetre de defilement */
        if(choix < scroll)                  scroll = choix;
        if(choix >= scroll + MAX_VISIBLE)   scroll = choix - MAX_VISIBLE + 1;

        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        rectfill(buf, px, py, px+pw, py+ph, makecol(0,0,0));
        rect(buf,    px, py, px+pw, py+ph, makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+15,makecol(255,220,0),-1,"REPRENDRE UNE PARTIE");
        hline(buf, px+10, py+32, px+pw-10, makecol(255,220,0));

        for(int i = scroll; i < scroll + MAX_VISIBLE && i < nb; i++){
            int iy = py + 42 + (i - scroll) * LINE_H;
            if(choix == i){
                rectfill(buf, px+8, iy-2, px+pw-8, iy+LINE_H-8, makecol(50,50,100));
                textprintf_centre_ex(buf,font,SCREEN_W/2,iy+4,makecol(255,255,0),-1,
                    "> %s   Niv.%d   Score %d <", pseudos[i], niveaux[i], scores_sv[i]);
            } else {
                textprintf_centre_ex(buf,font,SCREEN_W/2,iy+4,makecol(200,200,200),-1,
                    "%s   Niv.%d   Score %d", pseudos[i], niveaux[i], scores_sv[i]);
            }
        }

        if(nb > MAX_VISIBLE)
            textprintf_ex(buf,font,px+pw-50,py+45,makecol(200,170,0),-1,"%d/%d",choix+1,nb);

        hline(buf, px+10, py+ph-35, px+pw-10, makecol(200,170,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+ph-20,makecol(200,170,0),-1,
            "HAUT/BAS = naviguer   ENTREE = charger   ESC = retour");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

        if(key[KEY_DOWN]){ choix = (choix + 1) % nb;       rest(180); }
        if(key[KEY_UP])  { choix = (choix - 1 + nb) % nb;  rest(180); }
        if(key[KEY_ENTER]){
            strncpy(pseudo_out, pseudos[choix], maxlen-1);
            pseudo_out[maxlen-1] = '\0';
            *niv_out   = niveaux[choix];
            *score_out = scores_sv[choix];
            while(key[KEY_ENTER]) rest(10);
            destroy_bitmap(buf);
            return;
        }
        rest(16);
    }

    while(key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ grand texte */
void grd_texte(BITMAP *dst, const char *txt, int cx, int cy, int sc, int col){
    int len = strlen(txt);
    int sx = cx - len*8*sc/2, sy = cy - 8*sc/2;
    int off[8][2] = {{-sc,0},{sc,0},{0,-sc},{0,sc},{-sc,-sc},{sc,-sc},{-sc,sc},{sc,sc}};
    for(int o = 0; o < 8; o++)
        for(int i = 0; i < len; i++)
            for(int py = 0; py < 8; py++) for(int px = 0; px < 8; px++)
                textprintf_ex(dst,font,sx+i*8*sc+px*sc+off[o][0],sy+py*sc+off[o][1],
                              makecol(0,0,0),-1,"%c",txt[i]);
    for(int i = 0; i < len; i++)
        for(int py = 0; py < 8; py++) for(int px = 0; px < 8; px++)
            textprintf_ex(dst,font,sx+i*8*sc+px*sc,sy+py*sc,col,-1,"%c",txt[i]);
}

/* ================================================================ splash */
void afficher_splash(BITMAP *bg, Assets *a){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    while(keypressed()) readkey();
    musique_start(a);
    int t = 0;
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        if((t/30)%2 == 0)
            textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-40,
                                 makecol(255,220,0),-1,"Appuyez sur ENTREE pour jouer");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16); t++;
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ countdown */
void compte_a_rebours(BITMAP *buf, Assets *a){
    musique_stop(a);
    if(a->son_countdown)
        play_sample(a->son_countdown, 220, 128, 1000, FALSE);
    if(a->cd_attentifs){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_attentifs,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(2000);
    }
    if(a->cd_trois){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_trois,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(1000);
    }
    if(a->cd_deux){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_deux,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(1000);
    }
    if(a->cd_un){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_un,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(2000);
    }
}

/* ================================================================ pseudo + choix personnage */
void saisir_pseudo(BITMAP *bg, char *pseudo, int maxlen, int *perso_out, Assets *a){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    int len = 0; pseudo[0] = '\0';
    int perso = 0;
    while(keypressed()) readkey();

    const char *noms[3] = {"Homer", "Maggie", "Marge"};
    BITMAP *imgs[3]     = {a->homer, a->choix_maggie, a->choix_marge};
    int port_w = 80, port_h = 80, spacing = 40;
    int total_w = 3*port_w + 2*spacing;
    int port_start_x = SCREEN_W/2 - total_w/2;

    int pw=520, ph=310, px=(SCREEN_W-pw)/2, py=(SCREEN_H-ph)/2, blink=0;
    int prev_click = mouse_b & 1;

    while(1){
        blink++;
        if(keypressed()){
            int k = readkey(); int asc = k&0xFF; int sc = (k>>8)&0xFF;
            if(sc == KEY_ENTER && len > 0) break;
            else if(sc == KEY_LEFT)  perso = (perso - 1 + 3) % 3;
            else if(sc == KEY_RIGHT) perso = (perso + 1) % 3;
            else if(sc == KEY_BACKSPACE && len > 0) pseudo[--len] = '\0';
            else if(asc >= 32 && asc < 127 && len < maxlen-1){ pseudo[len++]=(char)asc; pseudo[len]='\0'; }
        }

        int clicked = (mouse_b & 1) && !prev_click;
        prev_click = mouse_b & 1;
        if(clicked){
            for(int i = 0; i < 3; i++){
                int ppx = port_start_x + i*(port_w+spacing);
                int ppy = py + 150;
                if(mouse_x >= ppx && mouse_x <= ppx+port_w &&
                   mouse_y >= ppy && mouse_y <= ppy+port_h)
                    perso = i;
            }
        }

        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        rectfill(buf, px, py, px+pw, py+ph, makecol(0,0,0));
        rect(buf,    px, py, px+pw, py+ph, makecol(255,220,0));

        textprintf_centre_ex(buf,font,SCREEN_W/2,py+15,makecol(255,220,0),-1,"ENTREZ VOTRE PSEUDO");
        hline(buf, px+10, py+32, px+pw-10, makecol(255,220,0));

        char disp[64];
        snprintf(disp, sizeof(disp), (blink/30)%2==0 ? "%s_" : "%s ", pseudo);
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+60,makecol(255,255,255),-1,"%s",disp);

        hline(buf, px+10, py+100, px+pw-10, makecol(100,100,100));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+115,makecol(200,200,200),-1,
            "Choisir personnage  <  >");

        for(int i = 0; i < 3; i++){
            int ppx = port_start_x + i*(port_w+spacing);
            int ppy = py + 135;
            if(i == perso)
                rectfill(buf, ppx-4, ppy-4, ppx+port_w+4, ppy+port_h+4, makecol(255,220,0));
            if(imgs[i])
                stretch_sprite(buf, imgs[i], ppx, ppy, port_w, port_h);
            else
                circlefill(buf, ppx+port_w/2, ppy+port_h/2, port_w/2, makecol(100,100,200));
            int col_n = (i==perso) ? makecol(255,255,0) : makecol(180,180,180);
            textprintf_centre_ex(buf,font,ppx+port_w/2,ppy+port_h+6,col_n,-1,"%s",noms[i]);
        }

        hline(buf, px+10, py+ph-28, px+pw-10, makecol(100,100,100));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+ph-14,makecol(180,180,180),-1,
            "ENTREE pour valider  (pseudo requis)");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER]) rest(10);
    *perso_out = perso;
    destroy_bitmap(buf);
}

/* ================================================================ victoire */
void afficher_victoire(BITMAP *buf, BITMAP *bg, BITMAP *win_bg, int score, const char *pseudo){
    int t = 0;
    while(!key[KEY_ENTER] && !key[KEY_ESC] && t < 600){
        clear_bitmap(buf);
        stretch_sprite(buf, win_bg ? win_bg : bg, 0, 0, SCREEN_W, SCREEN_H);
        srand(t*7+42);
        for(int i = 0; i < 40; i++){
            int sx = rand()%SCREEN_W, sy = (rand()%SCREEN_H + t*3)%SCREEN_H;
            int col;
            switch(i%4){
                case 0: col=makecol(255,220,0);   break;
                case 1: col=makecol(255,100,100);  break;
                case 2: col=makecol(100,255,100);  break;
                default:col=makecol(100,200,255);
            }
            circlefill(buf, sx, sy, 5, col);
        }
        if((t/20)%2 == 0)
            grd_texte(buf,"VICTOIRE !",SCREEN_W/2,SCREEN_H/2-60,4,makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H/2+20,makecol(255,255,255),-1,"Bravo %s !",pseudo);
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H/2+45,makecol(255,220,0),-1,"Score final : %d",score);
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-40,  makecol(200,200,200),-1,"ENTREE pour revenir au menu");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16); t++;
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
}

/* ================================================================ gameover */
void afficher_gameover(BITMAP *buf, BITMAP *go_bg, int score, int niv,
                       const char *pseudo, Assets *a){
    sauvegarder_hs(niv, score);
    musique_stop(a);
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(go_bg) stretch_sprite(buf,go_bg,0,0,SCREEN_W,SCREEN_H);
        else      clear_to_color(buf, makecol(20,0,0));
        int gy = SCREEN_H/2+80;
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy,    makecol(255,255,255),-1,"Dommage %s...",pseudo);
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy+20, makecol(255,255,255),-1,"Score : %d",score);
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy+40, makecol(255,220,0),-1,
                             "Meilleur score Niv %d : %d",niv,charger_hs(niv));
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-30,makecol(200,200,200),-1,"ENTREE = menu");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    musique_start(a);
}

/* ================================================================ timeout */
void afficher_timeout(BITMAP *buf, BITMAP *go_bg, int score, int niv,
                      const char *pseudo, Assets *a){
    sauvegarder_hs(niv, score);
    musique_stop(a);
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(go_bg) stretch_sprite(buf,go_bg,0,0,SCREEN_W,SCREEN_H);
        else      clear_to_color(buf, makecol(20,0,0));
        int gy = SCREEN_H/2+60;
        grd_texte(buf,"TEMPS ECOULE !",SCREEN_W/2,SCREEN_H/2-40,3,makecol(255,80,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy,    makecol(255,255,255),-1,"%s - Score : %d",pseudo,score);
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy+20, makecol(255,220,0),-1,
                             "Meilleur score Niv %d : %d",niv,charger_hs(niv));
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-30,makecol(200,200,200),-1,"ENTREE = menu");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    musique_start(a);
}

/* ================================================================ menu */
int menu(Assets *a){
    BITMAP *bg  = a->nuages_bg;
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    musique_start(a);

    int choix    = 0;
    int nb_items = 7;
    int spacing  = 44;
    int cx       = SCREEN_W / 2;
    const char *items[] = {"JOUER","2 JOUEURS","REPRENDRE PARTIE","CHOISIR NIVEAU","REGLES DU JEU","HIGHSCORE","QUITTER"};

    while(key[KEY_ENTER]) rest(10);
    int prev_click = 0;
    int prev_mx = mouse_x, prev_my = mouse_y;

    while(!key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg) stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        else   clear_to_color(buf, makecol(0,0,120));

        int start_y = (SCREEN_H - nb_items*spacing) / 2;

        /* survol souris uniquement si elle a bouge */
        if(mouse_x != prev_mx || mouse_y != prev_my){
            prev_mx = mouse_x; prev_my = mouse_y;
            for(int i = 0; i < nb_items; i++){
                int iy = start_y + i*spacing;
                if(mouse_y >= iy - spacing/2 && mouse_y < iy + spacing/2 &&
                   mouse_x > cx-160 && mouse_x < cx+160)
                    choix = i;
            }
        }

        for(int i = 0; i < nb_items; i++){
            int iy = start_y + i*spacing;
            if(choix == i)
                textprintf_centre_ex(buf,font,cx,iy,makecol(255,255,0),-1,"> %s <",items[i]);
            else
                textprintf_centre_ex(buf,font,cx,iy,makecol(255,220,0),-1,"%s",items[i]);
        }
        hline(buf, cx-120, SCREEN_H-45, cx+120, makecol(200,170,0));
        textprintf_centre_ex(buf,font,cx,SCREEN_H-30,makecol(200,170,0),-1,"HAUT / BAS / SOURIS   ENTREE / CLIC");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

        if(key[KEY_DOWN]){ choix=(choix+1)%nb_items;          rest(180); }
        if(key[KEY_UP])  { choix=(choix-1+nb_items)%nb_items; rest(180); }
        if(key[KEY_ENTER]){ destroy_bitmap(buf); return choix; }

        int clicked = (mouse_b & 1) && !prev_click;
        prev_click  = (mouse_b & 1);
        if(clicked){ destroy_bitmap(buf); return choix; }

        rest(16);
    }
    destroy_bitmap(buf);
    return 6; /* QUITTER */
}

/* ================================================================ choisir niveau */
void choisir_niveau(BITMAP *bg, int *niv_out, int *score_out){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    int choix = 0;
    while(key[KEY_ENTER]) rest(10);
    int seuils[4]         = {0, HS_NIV1, HS_NIV2, HS_NIV3};
    const char *labels[5] = {"NIVEAU 1","NIVEAU 2","NIVEAU 3","BOSS","RETOUR"};
    int cx = SCREEN_W/2;
    int prev_click = 0;
    int prev_mx = mouse_x, prev_my = mouse_y;
    while(!key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg) stretch_sprite(buf,bg,0,0,SCREEN_W,SCREEN_H);
        else   clear_to_color(buf,makecol(0,0,120));

        /* survol souris uniquement si elle a bouge */
        if(mouse_x != prev_mx || mouse_y != prev_my){
            prev_mx = mouse_x; prev_my = mouse_y;
            for(int i = 0; i < 5; i++){
                int iy = 140+i*60;
                if(mouse_y >= iy-20 && mouse_y < iy+40 && mouse_x > cx-120 && mouse_x < cx+120)
                    choix = i;
            }
        }

        for(int i = 0; i < 5; i++){
            int iy = 140+i*60;
            if(choix == i)
                textprintf_centre_ex(buf,font,cx,iy,makecol(255,255,0),-1,"> %s <",labels[i]);
            else
                textprintf_centre_ex(buf,font,cx,iy,makecol(255,220,0),-1,"%s",labels[i]);
            if(i < 4){
                int col = (choix==i) ? makecol(180,255,180) : makecol(180,160,80);
                textprintf_centre_ex(buf,font,cx,iy+18,col,-1,"score depart: %d",seuils[i]);
            }
        }
        hline(buf,cx-120,SCREEN_H-45,cx+120,makecol(200,170,0));
        textprintf_centre_ex(buf,font,cx,SCREEN_H-30,makecol(200,170,0),-1,"HAUT / BAS / SOURIS   ENTREE / CLIC");
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H);
        if(key[KEY_DOWN]){ choix=(choix+1)%5; rest(180); }
        if(key[KEY_UP])  { choix=(choix+4)%5; rest(180); }
        int clicked = (mouse_b & 1) && !prev_click;
        prev_click  = (mouse_b & 1);
        if(key[KEY_ENTER] || clicked){
            *niv_out   = (choix < 4) ? choix+1 : 0;
            *score_out = (choix < 4) ? seuils[choix] : 0;
            while(key[KEY_ENTER]) rest(10);
            destroy_bitmap(buf); return;
        }
        rest(16);
    }
    while(key[KEY_ESC]) rest(10);
    *niv_out = 0; *score_out = 0;
    destroy_bitmap(buf);
}

/* ================================================================ regles */
void afficher_regles(BITMAP *bg){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    while(key[KEY_ENTER]) rest(10);
    int cx = SCREEN_W/2;
    const char *l[] = {
        "REGLES DU JEU","",
        "- Evite les bulles !",
        "- Tir auto toutes les 0.4s","",
        "Temps : Niv1=30s  Niv2=45s",
        "        Niv3=60s  Boss=75s","",
        "- Invincible au debut du niveau","",
        "- Boss : 30 HP",
        "- LASER VERT toutes les 10s !",
        "- Niv 2+ : armes tombantes (R/B/T) !","",
        "BONUS clavier (1 fois chacun) :",
        "  Q = Rafale rouge  (5s)",
        "  S = Invincible bleu ciel (5s)",
        "  D = Triple tir violet (5s)","",
        "Bonne chance !","",
        "ENTREE pour revenir"
    };
    int nb      = sizeof(l)/sizeof(l[0]);
    int spacing = 20;
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg) stretch_sprite(buf,bg,0,0,SCREEN_W,SCREEN_H);
        else   clear_to_color(buf,makecol(0,0,120));
        int start_y = (SCREEN_H - nb*spacing) / 2;
        for(int i = 0; i < nb; i++){
            int iy  = start_y + i*spacing;
            int col = (i==0) ? makecol(255,255,0) : (i==nb-1) ? makecol(200,170,0) : makecol(255,220,0);
            textprintf_centre_ex(buf,font,cx,iy,col,-1,"%s",l[i]);
        }
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ highscores */
void afficher_highscores(BITMAP *hs_bg){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    int cx              = SCREEN_W*3/4;
    const char *noms[4] = {"Niveau 1","Niveau 2","Niveau 3","Boss"};
    int seuils[4]       = {HS_NIV1,HS_NIV2,HS_NIV3,HS_NIV4};
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(hs_bg) stretch_sprite(buf,hs_bg,0,0,SCREEN_W,SCREEN_H);
        else      clear_to_color(buf,makecol(200,200,200));
        for(int i = 0; i < MAX_LEVELS; i++){
            int sc = charger_hs(i+1), iy = 150+i*65;
            textprintf_centre_ex(buf,font,cx,iy,   makecol(0,0,0),-1,"%s  (objectif: %d)",noms[i],seuils[i]);
            if(sc > 0) textprintf_centre_ex(buf,font,cx,iy+20,makecol(40,40,40),-1,"%d pts",sc);
            else       textprintf_centre_ex(buf,font,cx,iy+20,makecol(100,100,100),-1,"- aucun -");
        }
        hline(buf,cx-120,SCREEN_H-45,cx+120,makecol(0,0,0));
        textprintf_centre_ex(buf,font,cx,SCREEN_H-30,makecol(0,0,0),-1,"ENTREE pour revenir");
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ bulles */
int compter_bulles(Bulle *b){
    int n = 0;
    for(int i = 0; i < MAX_BULLES; i++) if(b[i].active) n++;
    return n;
}

void apparition_bulles(Bulle *b, int niv){
    for(int i = 0; i < MAX_BULLES; i++) b[i].active = 0;
    if(niv == 4){
        int r = rayon_bulles(32);
        b[0] = (Bulle){rand()%(SCREEN_W-r*2)+r, rand()%150+50, (rand()%2?2:-2), VY_BOUNCE, 32, 1, BOSS_HP_MAX};
    } else {
        int tailles[3][2] = {{8,0},{8,4},{16,8}};
        int nb[3]         = {1,2,2};
        for(int i = 0; i < nb[niv-1]; i++){
            int t = tailles[niv-1][i], r = rayon_bulles(t);
            b[i] = (Bulle){rand()%(SCREEN_W-r*2)+r, rand()%150+50, (rand()%2?2:-2), VY_BOUNCE, t, 1, 1};
        }
    }
}

void separer_bulle(Bulle *b, int idx){
    int ns = b[idx].taille/2; if(ns < 2) return;
    int vx[2] = {-2, 2};
    for(int k=0, found=0; k<MAX_BULLES && found<2; k++)
        if(!b[k].active){ b[k]=(Bulle){b[idx].x,b[idx].y,vx[found],VY_BOUNCE,ns,1,1}; found++; }
}

/* ================================================================ boutons bonus */
void bonus_boutons(BITMAP *buf,
    int used_r, int used_b, int used_v,
    int active_r, int active_b, int active_v,
    int timer_r, int timer_b, int timer_v)
{
    int cy       = SCREEN_H-35;
    int cxs[3]   = {SCREEN_W-130, SCREEN_W-80, SCREEN_W-30};
    int cols[3];
    cols[0] = used_r ? makecol(80,80,80) : (active_r ? makecol(255,80,80)   : makecol(200,50,50));
    cols[1] = used_b ? makecol(80,80,80) : (active_b ? makecol(80,220,255)  : makecol(50,150,200));
    cols[2] = used_v ? makecol(80,80,80) : (active_v ? makecol(210,100,255) : makecol(150,80,200));
    const char *ltrs[3]  = {"Q","S","D"};
    int timers[3]  = {timer_r, timer_b, timer_v};
    int actives[3] = {active_r, active_b, active_v};
    for(int i = 0; i < 3; i++){
        circlefill(buf, cxs[i], cy, 22, cols[i]);
        circle(buf,     cxs[i], cy, 22, makecol(255,255,255));
        textprintf_centre_ex(buf,font,cxs[i],cy-3, makecol(255,255,255),-1,"%s",ltrs[i]);
        if(actives[i])
            textprintf_centre_ex(buf,font,cxs[i],cy+10,makecol(255,255,0),-1,"%ds",timers[i]/60+1);
    }
}

/* ================================================================
   dessiner_laser
   Laser vert fluorescent vertical sur toute la hauteur de l'ecran.
   Clignotement rapide, coeur blanc, halo vert decroissant.
   ================================================================ */
static void dessiner_laser(BITMAP *buf, int lx, int frames_restants){
    int flicker = (frames_restants % 6) < 3;

    /* couleurs selon le clignotement */
    int col_ext   = flicker ? makecol(0, 120, 30)   : makecol(0, 80, 10);
    int col_halo  = flicker ? makecol(0, 255, 80)   : makecol(60, 200, 80);
    int col_coeur = makecol(255, 255, 255);

    /* halo exterieur large */
    for(int dx = -(LASER_LARGEUR+3); dx <= (LASER_LARGEUR+3); dx++)
        vline(buf, lx+dx, 0, SCREEN_H, col_ext);

    /* corps vert fluo */
    for(int dx = -LASER_LARGEUR; dx <= LASER_LARGEUR; dx++)
        vline(buf, lx+dx, 0, SCREEN_H, col_halo);

    /* coeur blanc central (3 px) */
    vline(buf, lx-1, 0, SCREEN_H, col_coeur);
    vline(buf, lx,   0, SCREEN_H, col_coeur);
    vline(buf, lx+1, 0, SCREEN_H, col_coeur);
}

/* ================================================================ armes tombantes */

static int bonus_tomb_ajouter(ListeBonus *l, int x, int y, int type){
    NoeudBonus *n = malloc(sizeof(NoeudBonus));
    if(!n) return 0;
    n->x = x; n->y = y; n->type = type; n->actif = 1;
    n->suivant = l->tete;
    l->tete = n;
    l->compte++;
    return 1;
}

static void bonus_tomb_nettoyer(ListeBonus *l){
    NoeudBonus **p = &l->tete;
    while(*p){
        if(!(*p)->actif){
            NoeudBonus *tmp = *p;
            *p = tmp->suivant;
            free(tmp);
            l->compte--;
        } else {
            p = &(*p)->suivant;
        }
    }
}

static void bonus_tomb_liberer(ListeBonus *l){
    NoeudBonus *n = l->tete;
    while(n){ NoeudBonus *tmp = n->suivant; free(n); n = tmp; }
    l->tete = NULL; l->compte = 0;
}

/* ================================================================ eclairs niveau 3 */
static int eclair_ajouter(ListeEclair *l, int x, int y_top){
    NoeudEclair *n = malloc(sizeof(NoeudEclair));
    if(!n) return 0;
    n->x = x; n->y_top = y_top; n->frames = 25;
    n->suivant = l->tete;
    l->tete = n;
    l->compte++;
    return 1;
}

static void eclair_update(ListeEclair *l){
    NoeudEclair **p = &l->tete;
    while(*p){
        (*p)->frames--;
        if((*p)->frames <= 0){
            NoeudEclair *tmp = *p;
            *p = tmp->suivant;
            free(tmp);
            l->compte--;
        } else {
            p = &(*p)->suivant;
        }
    }
}

static void eclair_liberer(ListeEclair *l){
    NoeudEclair *n = l->tete;
    while(n){ NoeudEclair *tmp = n->suivant; free(n); n = tmp; }
    l->tete = NULL; l->compte = 0;
}

static void dessiner_eclair(BITMAP *buf, int x, int y_top, int frames){
    int flicker = (frames % 4) < 2;
    int col_halo = flicker ? makecol(255,230,0) : makecol(180,130,0);
    for(int dx = -3; dx <= 3; dx++)
        vline(buf, x+dx, y_top, SCREEN_H, col_halo);
    vline(buf, x-1, y_top, SCREEN_H, makecol(255,255,255));
    vline(buf, x,   y_top, SCREEN_H, makecol(255,255,255));
    vline(buf, x+1, y_top, SCREEN_H, makecol(255,255,255));
}

/* ================================================================ ecran de pause */
static int ecran_pause(BITMAP *buf, BITMAP *bg){
    /* buf contient deja le dernier frame rendu — on l'assombrit */
    const char *items[] = {"REPRENDRE", "RETOUR AU MENU", "QUITTER"};
    int nb_items = 3, choix = 0;
    while(key[KEY_ESC]) rest(10);

    int pw=380, ph=220, px=(SCREEN_W-pw)/2, py=(SCREEN_H-ph)/2;

    while(1){
        /* overlay sombre sur le jeu fige */
        set_trans_blender(0, 0, 0, 0);
        drawing_mode(DRAW_MODE_TRANS, NULL, 0, 0);
        rectfill(buf, 0, 0, SCREEN_W, SCREEN_H, makecol(0,0,0));
        solid_mode();

        rectfill(buf, px, py, px+pw, py+ph, makecol(20,20,40));
        rect(buf,    px, py, px+pw, py+ph, makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+15,makecol(255,220,0),-1,"PAUSE");
        hline(buf, px+10, py+32, px+pw-10, makecol(255,220,0));

        for(int i = 0; i < nb_items; i++){
            int iy = py + 70 + i*46;
            if(choix == i)
                textprintf_centre_ex(buf,font,SCREEN_W/2,iy,makecol(255,255,0),-1,"> %s <",items[i]);
            else
                textprintf_centre_ex(buf,font,SCREEN_W/2,iy,makecol(255,220,0),-1,"%s",items[i]);
        }
        hline(buf, px+10, py+ph-28, px+pw-10, makecol(200,170,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+ph-14,makecol(200,170,0),-1,
            "HAUT/BAS   ENTREE   ESC=reprendre");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

        if(key[KEY_ESC]){ while(key[KEY_ESC]) rest(10); return 0; }
        if(key[KEY_DOWN]){ choix=(choix+1)%nb_items;        rest(180); }
        if(key[KEY_UP])  { choix=(choix-1+nb_items)%nb_items; rest(180); }
        if(key[KEY_ENTER]){
            while(key[KEY_ENTER]) rest(10);
            if(choix == 0) return 0;   /* reprendre  */
            if(choix == 1) return 1;   /* menu       */
            allegro_exit(); exit(0);   /* quitter    */
        }
        rest(16);
    }
}

/* ================================================================ ecran fin de niveau */
static int ecran_fin_niveau(BITMAP *buf, BITMAP *bg, int niv, int score, const char *pseudo){
    const char *items[] = {"CONTINUER", "RETOUR AU MENU", "QUITTER"};
    int nb_items = 3, choix = 0;
    while(key[KEY_ENTER]) rest(10);

    int pw=420, ph=240, px=(SCREEN_W-pw)/2, py=(SCREEN_H-ph)/2;

    while(1){
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        rectfill(buf, px, py, px+pw, py+ph, makecol(0,0,0));
        rect(buf,    px, py, px+pw, py+ph, makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+15,makecol(255,220,0),-1,
            "NIVEAU %d TERMINE !", niv);
        hline(buf, px+10, py+32, px+pw-10, makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+52,makecol(200,200,200),-1,
            "%s   Score : %d", pseudo, score);

        for(int i = 0; i < nb_items; i++){
            int iy = py + 95 + i * 42;
            if(choix == i)
                textprintf_centre_ex(buf,font,SCREEN_W/2,iy,makecol(255,255,0),-1,"> %s <",items[i]);
            else
                textprintf_centre_ex(buf,font,SCREEN_W/2,iy,makecol(255,220,0),-1,"%s",items[i]);
        }

        hline(buf, px+10, py+ph-30, px+pw-10, makecol(200,170,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+ph-15,makecol(200,170,0),-1,
            "HAUT/BAS   ENTREE");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

        if(key[KEY_DOWN]){ choix = (choix+1) % nb_items;        rest(180); }
        if(key[KEY_UP])  { choix = (choix-1+nb_items)%nb_items; rest(180); }
        if(key[KEY_ENTER]){
            while(key[KEY_ENTER]) rest(10);
            if(choix == 0) return 1;   /* continuer */
            if(choix == 1) return 0;   /* menu      */
            allegro_exit(); exit(0);   /* quitter   */
        }
        rest(16);
    }
}

/* sprite du personnage selon direction et invincibilite */
static BITMAP *sprite_perso(Assets *a, int perso, int dir, int immortal){
    if(perso == 1) return a->choix_maggie ? a->choix_maggie : a->homer;
    if(perso == 2) return a->choix_marge  ? a->choix_marge  : a->homer;
    if(immortal)   return a->homer_immortel;
    if(dir > 0 && a->homer_droite) return a->homer_droite;
    if(dir < 0 && a->homer_gauche) return a->homer_gauche;
    return a->homer;
}

/* ================================================================ jouer niveau */
int jouer_niveau(Assets *a, int niv, int *score_total, const char *pseudo, int *bonus_used, int perso){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    BITMAP *bg  = a->bg[niv-1] ? a->bg[niv-1] : a->bg[0];

    int temps[4]    = {30, 45, 60, 75};
    int frames_left = temps[niv-1] * 60;

    const int HW = HOMER_W, HH = HOMER_H;
    int hx = SCREEN_W/2, hy = SCREEN_H - HH;
    int dir_homer = 0;

    Tir tirs[MAX_TIRS];
    for(int i = 0; i < MAX_TIRS; i++) tirs[i].active = 0;

    Bulle bulles[MAX_BULLES];
    apparition_bulles(bulles, niv);

    int boss_hp    = (niv == 4) ? BOSS_HP_MAX : 0;
    int boss_shoot = 0;

    int gameover = 0, gagne = 0, timeout = 0;
    int immortal = 1, immortal_debut = 120;

    int active_r=0, active_b=0, active_v=0;
    int timer_r=0,  timer_b=0,  timer_v=0;

    int tir_compteur = 0;
    int score_niv    = 0;

    /* armes tombantes niveaux 2-3 */
    ListeBonus bonus_tomb = {NULL, 0};

    /* ---- eclairs niveau 3 ---- */
    ListeEclair eclairs = {NULL, 0};
    int eclair_timers[MAX_BULLES];
    for(int i = 0; i < MAX_BULLES; i++) eclair_timers[i] = rand()%120 + 60;

    /* ---- variables laser boss ---- */
    int laser_timer  = 0;
    int laser_active = 0;
    int laser_x      = 0;
    int laser_frames = 0;

    compte_a_rebours(buf, a);

    int pause_quit = 0;
    while(!gameover && !gagne && !timeout){

        if(--frames_left <= 0){ timeout = 1; continue; }

        if(key[KEY_ESC]){
            while(key[KEY_ESC]) rest(10);
            pause_quit = ecran_pause(buf, bg);
            if(pause_quit) break;
            continue;
        }

        /* ---- deplacement Homer ---- */
        int moved = 0;
        if(key[KEY_LEFT]) { hx -= 8; dir_homer = -1; moved = 1; }
        if(key[KEY_RIGHT]){ hx += 8; dir_homer =  1; moved = 1; }
        if(!moved)          dir_homer = 0;
        if(hx < 0)           hx = 0;
        if(hx > SCREEN_W-HW) hx = SCREEN_W-HW;

        /* ---- bonus ---- */
        if(key[KEY_Q] && !bonus_used[0] && !active_r){ active_r=1; timer_r=DUR_BONUS; bonus_used[0]=1; }
        if(key[KEY_S] && !bonus_used[1] && !active_b){ active_b=1; timer_b=DUR_BONUS; bonus_used[1]=1; }
        if(key[KEY_D] && !bonus_used[2] && !active_v){ active_v=1; timer_v=DUR_BONUS; bonus_used[2]=1; }

        if(active_r){ timer_r--; if(timer_r<=0) active_r=0; }
        if(active_b){ timer_b--; if(timer_b<=0) active_b=0; }
        if(active_v){ timer_v--; if(timer_v<=0) active_v=0; }

        if(immortal_debut > 0){ immortal_debut--; immortal=1; }
        else                  { immortal = active_b ? 1 : 0;  }

        /* ---- tir manuel (HAUT, ESPACE ou clic gauche souris) ---- */
        int interval = active_r ? TIR_RAFALE : TIR_NORMAL;
        tir_compteur++;
        if(tir_compteur >= interval && (key[KEY_UP] || key[KEY_SPACE] || (mouse_b & 1))){
            tir_compteur = 0;
            typedef struct{ int vx,vy; } Dir;
            Dir dirs[3] = {{0,-10},{-7,-7},{7,-7}};
            int nb_dirs = active_v ? 3 : 1;
            int spawned = 0;
            for(int slot=0; slot<MAX_TIRS && spawned<nb_dirs; slot++){
                if(!tirs[slot].active){
                    tirs[slot].active=1;
                    tirs[slot].x=hx+HW/2;
                    tirs[slot].y=hy;
                    tirs[slot].vx=dirs[spawned].vx;
                    tirs[slot].vy=dirs[spawned].vy;
                    spawned++;
                }
            }
        }

        /* ---- mise a jour tirs ---- */
        for(int i=0; i<MAX_TIRS; i++){
            if(!tirs[i].active) continue;
            tirs[i].x += tirs[i].vx;
            tirs[i].y += tirs[i].vy;
            if(tirs[i].y<0 || tirs[i].x<0 || tirs[i].x>SCREEN_W) tirs[i].active=0;
        }

        /* ---- mise a jour bulles ---- */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r = rayon_bulles(bulles[i].taille);
            bulles[i].vy += 1;
            bulles[i].x  += bulles[i].vx;
            bulles[i].y  += bulles[i].vy;
            if(bulles[i].y >= SCREEN_H-r*2){ bulles[i].y=SCREEN_H-r*2; bulles[i].vy=VY_BOUNCE; }
            if(bulles[i].y < 0)            { bulles[i].y=0;             bulles[i].vy=1;          }
            if(bulles[i].x < 0)            { bulles[i].x=0;             bulles[i].vx=-bulles[i].vx; }
            if(bulles[i].x > SCREEN_W-r*2) { bulles[i].x=SCREEN_W-r*2; bulles[i].vx=-bulles[i].vx; }
        }

        /* ---- boss niveau 4 : boules de feu + laser ---- */
        if(niv == 4 && bulles[0].active){

            /* boules de feu toutes les secondes */
            boss_shoot++;
            if(boss_shoot >= 60){
                boss_shoot = 0;
                int rb=rayon_bulles(32), spawned=0;
                for(int k=1; k<MAX_BULLES && spawned<2; k++){
                    if(!bulles[k].active){
                        bulles[k]=(Bulle){bulles[0].x+rb, bulles[0].y+rb,
                                          spawned==0?-3:3, 5, 2, 1, 1};
                        spawned++;
                    }
                }
            }

            /* ---- gestion laser toutes les 10 secondes ---- */
            if(!laser_active){
                laser_timer++;
                if(laser_timer >= LASER_INTERVAL){
                    laser_timer  = 0;
                    laser_active = 1;
                    laser_frames = LASER_DUREE;

                    /* position du laser : on prefere une boule de feu, sinon le boss */
                    laser_x = bulles[0].x + rayon_bulles(32); /* defaut = boss */
                    for(int k=1; k<MAX_BULLES; k++){
                        if(bulles[k].active && bulles[k].taille == 2){
                            laser_x = bulles[k].x + rayon_bulles(2);
                            break;
                        }
                    }
                }
            } else {
                /* laser actif : decompte */
                laser_frames--;
                if(laser_frames <= 0){
                    laser_active = 0;
                    laser_frames = 0;
                }
            }
        }

        /* ---- collisions tirs / bulles ---- */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r = rayon_bulles(bulles[i].taille);
            for(int j=0; j<MAX_TIRS; j++){
                if(!tirs[j].active) continue;
                {   int dx = tirs[j].x - (bulles[i].x+r), dy = tirs[j].y - (bulles[i].y+r);
                    if(dx*dx + dy*dy > r*r) continue; }
                {
                    tirs[j].active = 0;
                    if(niv==4 && bulles[i].taille==32){
                        bulles[i].hp--; boss_hp=bulles[i].hp;
                        bulles[i].vy = VY_BOUNCE;
                        score_niv++; (*score_total)++;
                        if(bulles[i].hp <= 0) bulles[i].active=0;
                    } else {
                        score_niv++; (*score_total)++;
                        if(bulles[i].taille > 2 && niv != 4) separer_bulle(bulles,i);
                        /* drop arme tombante : niveaux 2 et 3, chance aleatoire */
                        if(niv >= 2 && niv != 4 && rand() % 100 < BONUS_CHANCE)
                            bonus_tomb_ajouter(&bonus_tomb, bulles[i].x + r, bulles[i].y + r, rand()%3 + 1);
                        bulles[i].active = 0;
                    }
                    break;
                }
            }
        }

        if(compter_bulles(bulles) == 0){ gagne=1; continue; }

        /* ---- collision joueur / bulles (cercle/cercle) ---- */
        if(!immortal){
            int hcx = hx + HW/2, hcy = hy + HH/2, hr = HW/2 - 8;
            for(int i=0; i<MAX_BULLES && !gameover; i++){
                if(!bulles[i].active) continue;
                int r = rayon_bulles(bulles[i].taille);
                int dx = hcx - (bulles[i].x+r), dy = hcy - (bulles[i].y+r);
                if(dx*dx + dy*dy < (hr+r)*(hr+r)) gameover=1;
            }
        }

        /* ---- eclairs niveau 3 : minuterie + collision ---- */
        if(niv == 3){
            for(int i = 0; i < MAX_BULLES; i++){
                if(!bulles[i].active){ eclair_timers[i] = rand()%120+60; continue; }
                if(--eclair_timers[i] <= 0){
                    eclair_timers[i] = rand()%180 + 90;
                    int r = rayon_bulles(bulles[i].taille);
                    eclair_ajouter(&eclairs, bulles[i].x + r, bulles[i].y + r*2);
                }
            }
            eclair_update(&eclairs);
            if(!immortal){
                for(NoeudEclair *e = eclairs.tete; e != NULL && !gameover; e = e->suivant){
                    if(e->x > hx && e->x < hx+HW && e->y_top < hy+HH)
                        gameover = 1;
                }
            }
        }

        /* ---- armes tombantes : chute + ramassage ---- */
        for(NoeudBonus *b = bonus_tomb.tete; b != NULL; b = b->suivant){
            if(!b->actif) continue;
            b->y += BONUS_VY;
            if(b->y > SCREEN_H){ b->actif = 0; continue; }
            /* collision AABB Homer / cercle bonus */
            if(hx+HW > b->x - BONUS_RAYON && hx < b->x + BONUS_RAYON &&
               hy+HH > b->y - BONUS_RAYON && hy < b->y + BONUS_RAYON){
                switch(b->type){
                    case BONUS_RAFALE:   active_r = 1; timer_r = DUR_BONUS; break;
                    case BONUS_BOUCLIER: active_b = 1; timer_b = DUR_BONUS; immortal = 1; break;
                    case BONUS_TRIPLE:   active_v = 1; timer_v = DUR_BONUS; break;
                }
                b->actif = 0;
            }
        }
        bonus_tomb_nettoyer(&bonus_tomb);

        /* collision joueur / laser */
        if(laser_active && !immortal){
            int laser_half = LASER_LARGEUR + 3;
            if(hx + HW > laser_x - laser_half && hx < laser_x + laser_half){
                if(a->son_laser) play_sample(a->son_laser, 220, 128, 1000, FALSE);
                gameover = 1;
            }
        }

        /* ===================================================== RENDU ===== */
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);

        /* laser dessiné AVANT Homer pour passer en dessous */
        if(niv == 4 && laser_active)
            dessiner_laser(buf, laser_x, laser_frames);

        /* eclairs niveau 3 AVANT Homer */
        if(niv == 3){
            for(NoeudEclair *e = eclairs.tete; e != NULL; e = e->suivant)
                dessiner_eclair(buf, e->x, e->y_top, e->frames);
        }

        /* sprite personnage */
        stretch_sprite(buf, sprite_perso(a, perso, dir_homer, immortal), hx, hy, HW, HH);
        textprintf_centre_ex(buf, font, hx+HW/2, hy-12, makecol(255,220,50), -1, "%s", pseudo);

        /* tirs */
        for(int i=0; i<MAX_TIRS; i++)
            if(tirs[i].active)
                stretch_sprite(buf, a->donut, tirs[i].x, tirs[i].y, 30, 30);

        /* armes tombantes */
        for(NoeudBonus *b = bonus_tomb.tete; b != NULL; b = b->suivant){
            if(!b->actif) continue;
            int col; const char *ltr;
            switch(b->type){
                case BONUS_RAFALE:   col = makecol(220,50,50);  ltr = "R"; break;
                case BONUS_BOUCLIER: col = makecol(50,150,220); ltr = "B"; break;
                default:             col = makecol(170,80,220); ltr = "T"; break;
            }
            circlefill(buf, b->x, b->y, BONUS_RAYON, col);
            circle(buf,     b->x, b->y, BONUS_RAYON, makecol(255,255,255));
            textprintf_centre_ex(buf, font, b->x, b->y-3, makecol(255,255,255), -1, "%s", ltr);
        }

        /* bulles / boss */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r = rayon_bulles(bulles[i].taille), d = r*2;
            int cx = bulles[i].x+r, cy = bulles[i].y+r;

            /* avertissement eclair niveau 3 : anneau pulsant autour de la bulle */
            if(niv == 3){
                int t = eclair_timers[i];
                if(t < 30){
                    int pulse = (t % 8 < 4) ? 7 : 2;
                    circle(buf, cx, cy, r+8+pulse, makecol(255,255,0));
                    circle(buf, cx, cy, r+5+pulse, makecol(255,180,0));
                } else if(t < 90){
                    circle(buf, cx, cy, r+5, makecol(100,100,30));
                }
            }

            BITMAP *img = NULL;
            if(niv == 4){ img = (bulles[i].taille==32) ? a->boss_img : a->feu_img; }
            else         { img = a->bulle_img; }
            if(img)
                stretch_sprite(buf, img, bulles[i].x, bulles[i].y, d, d);
            else {
                int col = (niv==4 && bulles[i].taille==32) ? makecol(255,0,0) :
                          (niv==4) ? makecol(255,150,0) : makecol(0,150,255);
                circlefill(buf, cx, cy, r, col);
            }
        }

        /* ---- HUD ---- */
        textprintf_ex(buf,font,10,10,makecol(255,255,255),-1,"Score: %d",*score_total);
        textprintf_ex(buf,font,10,22,makecol(255,255,0),-1,"Niveau: %d/%d",niv,MAX_LEVELS);
        textprintf_ex(buf,font,10,34,makecol(200,200,200),-1,"Joueur: %s",pseudo);
        int secs = frames_left/60;
        textprintf_ex(buf,font,SCREEN_W-120,10,
                      (secs<=10)?makecol(255,50,50):makecol(100,255,100),-1,"Temps: %d",secs);

        /* barre de vie boss */
        if(niv == 4){
            int bw=400, bh=20, bx=(SCREEN_W-bw)/2, by=10;
            int fw=(boss_hp*bw)/BOSS_HP_MAX;
            rectfill(buf,bx,by,bx+bw,by+bh,makecol(80,80,80));
            if(fw>0) rectfill(buf,bx,by,bx+fw,by+bh,makecol(220,0,0));
            rect(buf,bx,by,bx+bw,by+bh,makecol(255,255,255));
            textprintf_centre_ex(buf,font,SCREEN_W/2,by+bh+6,makecol(255,50,50),-1,
                                 "BOSS HP : %d / %d",boss_hp,BOSS_HP_MAX);
        }

        /* indicateur laser niveau 4 */
        if(niv == 4){
            if(laser_active){
                /* texte d'alerte clignotant en vert fluo */
                if((laser_frames/6)%2 == 0)
                    textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-80,
                                         makecol(0,255,80),-1,
                                         "!!! LASER - EVITE LA LIGNE VERTE !!!");
            } else {
                /* compte a rebours avant le prochain laser */
                int secs_laser = (LASER_INTERVAL - laser_timer) / 60 + 1;
                textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-80,
                                     makecol(120,255,120),-1,
                                     "Prochain laser dans : %ds", secs_laser);
            }
        }

        /* message invincible */
        if(immortal)
            textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-60,
                                 makecol(100,255,255),-1,"*** VOUS ETES INVINCIBLE ! ***");

        /* boutons bonus */
        bonus_boutons(buf,
            bonus_used[0], bonus_used[1], bonus_used[2],
            active_r, active_b, active_v,
            timer_r, timer_b, timer_v);

        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }

    bonus_tomb_liberer(&bonus_tomb);
    eclair_liberer(&eclairs);

    /* ===== fin de niveau ===== */
    int resultat;
    if(pause_quit){
        resultat = -1;
    } else if(gagne){
        sauvegarder_hs(niv, score_niv);
        if(a->son_niveau_gagne) play_sample(a->son_niveau_gagne, 220, 128, 1000, FALSE);
        if(niv < MAX_LEVELS){
            sauvegarder_partie(pseudo, niv+1, *score_total);
            resultat = ecran_fin_niveau(buf, bg, niv, *score_total, pseudo);
        } else {
            afficher_victoire(buf, bg, a->youwinn_bg, *score_total, pseudo);
            resultat = 2;
        }
    } else if(timeout){
        afficher_timeout(buf, a->gameover_bg, score_niv, niv, pseudo, a);
        resultat = 0;
    } else {
        afficher_gameover(buf, a->gameover_bg, score_niv, niv, pseudo, a);
        resultat = 0;
    }

    destroy_bitmap(buf);
    return resultat;
}

/* ================================================================ mode 2 joueurs */
/* P1 : fleches + HAUT/ESPACE   |   P2 : A/D/W (AZERTY) */
int jouer_niveau_2joueurs(Assets *a, int niv, int *score_total,
                          const char *pseudo1, const char *pseudo2,
                          int perso1, int perso2){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    BITMAP *bg  = a->bg[niv-1] ? a->bg[niv-1] : a->bg[0];

    int temps[4]    = {30, 45, 60, 75};
    int frames_left = temps[niv-1] * 60;
    const int HW = HOMER_W, HH = HOMER_H;
    int hy = SCREEN_H - HH;

    /* --- etat des 2 joueurs --- */
    int hx[2]      = {SCREEN_W/3 - HW/2, SCREEN_W*2/3 - HW/2};
    int dir[2]     = {0, 0};
    int tir_c[2]   = {0, 0};
    int imm[2]     = {1, 1};
    int imm_d[2]   = {120, 120};
    int alive[2]   = {1, 1};

    /* bonus partages */
    int active_r=0, active_b=0, active_v=0;
    int timer_r=0,  timer_b=0,  timer_v=0;

    Tir tirs[MAX_TIRS];
    for(int i = 0; i < MAX_TIRS; i++) tirs[i].active = 0;

    Bulle bulles[MAX_BULLES];
    apparition_bulles(bulles, niv);

    int boss_hp    = (niv == 4) ? BOSS_HP_MAX : 0;
    int boss_shoot = 0;
    int laser_timer=0, laser_active=0, laser_x=0, laser_frames=0;

    ListeBonus bonus_tomb = {NULL, 0};
    ListeEclair eclairs   = {NULL, 0};
    int eclair_timers[MAX_BULLES];
    for(int i = 0; i < MAX_BULLES; i++) eclair_timers[i] = rand()%120+60;

    int gameover=0, gagne=0, timeout=0, score_niv=0;

    compte_a_rebours(buf, a);

    int pause_quit = 0;
    while(!gameover && !gagne && !timeout){
        if(--frames_left <= 0){ timeout=1; continue; }
        if(!alive[0] && !alive[1]){ gameover=1; continue; }

        if(key[KEY_ESC]){
            while(key[KEY_ESC]) rest(10);
            pause_quit = ecran_pause(buf, bg);
            if(pause_quit) break;
            continue;
        }

        /* ---- input P1 ---- */
        if(alive[0]){
            if(key[KEY_LEFT]){ hx[0]-=8; dir[0]=-1; }
            else if(key[KEY_RIGHT]){ hx[0]+=8; dir[0]=1; }
            else dir[0]=0;
            if(hx[0]<0) hx[0]=0;
            if(hx[0]>SCREEN_W-HW) hx[0]=SCREEN_W-HW;
        }
        /* ---- input P2 (AZERTY : A=Q, D=D, W=Z) ---- */
        if(alive[1]){
            if(key[KEY_A]){ hx[1]-=8; dir[1]=-1; }
            else if(key[KEY_D]){ hx[1]+=8; dir[1]=1; }
            else dir[1]=0;
            if(hx[1]<0) hx[1]=0;
            if(hx[1]>SCREEN_W-HW) hx[1]=SCREEN_W-HW;
        }

        /* ---- bonus timers ---- */
        if(active_r){ timer_r--; if(timer_r<=0) active_r=0; }
        if(active_b){ timer_b--; if(timer_b<=0) active_b=0; }
        if(active_v){ timer_v--; if(timer_v<=0) active_v=0; }

        for(int p=0; p<2; p++){
            if(imm_d[p]>0){ imm_d[p]--; imm[p]=1; }
            else imm[p] = active_b ? 1 : 0;
        }

        /* ---- tirs ---- */
        int interval = active_r ? TIR_RAFALE : TIR_NORMAL;
        int nb_dirs  = active_v ? 3 : 1;
        typedef struct{ int vx,vy; } Dir2;
        Dir2 dirs[3] = {{0,-10},{-7,-7},{7,-7}};
        for(int p=0; p<2; p++){
            if(!alive[p]) continue;
            int fire = (p==0) ? (key[KEY_UP]||key[KEY_SPACE]) : key[KEY_W];
            tir_c[p]++;
            if(tir_c[p] >= interval && fire){
                tir_c[p]=0;
                int spawned=0;
                for(int s=0; s<MAX_TIRS && spawned<nb_dirs; s++){
                    if(!tirs[s].active){
                        tirs[s]=(Tir){hx[p]+HW/2, hy, dirs[spawned].vx, dirs[spawned].vy, 1};
                        spawned++;
                    }
                }
            }
        }

        /* ---- mise a jour tirs ---- */
        for(int i=0; i<MAX_TIRS; i++){
            if(!tirs[i].active) continue;
            tirs[i].x+=tirs[i].vx; tirs[i].y+=tirs[i].vy;
            if(tirs[i].y<0||tirs[i].x<0||tirs[i].x>SCREEN_W) tirs[i].active=0;
        }

        /* ---- mise a jour bulles ---- */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r=rayon_bulles(bulles[i].taille);
            bulles[i].vy+=1; bulles[i].x+=bulles[i].vx; bulles[i].y+=bulles[i].vy;
            if(bulles[i].y>=SCREEN_H-r*2){bulles[i].y=SCREEN_H-r*2;bulles[i].vy=VY_BOUNCE;}
            if(bulles[i].y<0){bulles[i].y=0;bulles[i].vy=1;}
            if(bulles[i].x<0){bulles[i].x=0;bulles[i].vx=-bulles[i].vx;}
            if(bulles[i].x>SCREEN_W-r*2){bulles[i].x=SCREEN_W-r*2;bulles[i].vx=-bulles[i].vx;}
        }

        /* ---- boss niveau 4 ---- */
        if(niv==4 && bulles[0].active){
            boss_shoot++;
            if(boss_shoot>=60){
                boss_shoot=0; int rb=rayon_bulles(32), spawned=0;
                for(int k=1;k<MAX_BULLES&&spawned<2;k++)
                    if(!bulles[k].active){ bulles[k]=(Bulle){bulles[0].x+rb,bulles[0].y+rb,spawned==0?-3:3,5,2,1,1}; spawned++; }
            }
            if(!laser_active){
                if(++laser_timer>=LASER_INTERVAL){
                    laser_timer=0; laser_active=1; laser_frames=LASER_DUREE;
                    laser_x=bulles[0].x+rayon_bulles(32);
                    for(int k=1;k<MAX_BULLES;k++)
                        if(bulles[k].active&&bulles[k].taille==2){laser_x=bulles[k].x+rayon_bulles(2);break;}
                }
            } else { if(--laser_frames<=0){ laser_active=0; laser_frames=0; } }
        }

        /* ---- collisions tirs/bulles ---- */
        for(int i=0;i<MAX_BULLES;i++){
            if(!bulles[i].active) continue;
            int r=rayon_bulles(bulles[i].taille);
            for(int j=0;j<MAX_TIRS;j++){
                if(!tirs[j].active) continue;
                int dx=tirs[j].x-(bulles[i].x+r), dy=tirs[j].y-(bulles[i].y+r);
                if(dx*dx+dy*dy>r*r) continue;
                tirs[j].active=0;
                if(niv==4&&bulles[i].taille==32){
                    bulles[i].hp--; boss_hp=bulles[i].hp; bulles[i].vy=VY_BOUNCE;
                    score_niv++; (*score_total)++;
                    if(bulles[i].hp<=0) bulles[i].active=0;
                } else {
                    score_niv++; (*score_total)++;
                    if(bulles[i].taille>2&&niv!=4) separer_bulle(bulles,i);
                    if(niv>=2&&niv!=4&&rand()%100<BONUS_CHANCE)
                        bonus_tomb_ajouter(&bonus_tomb,bulles[i].x+r,bulles[i].y+r,rand()%3+1);
                    bulles[i].active=0;
                }
                break;
            }
        }

        if(compter_bulles(bulles)==0){ gagne=1; continue; }

        /* ---- collision joueurs/bulles ---- */
        for(int p=0;p<2;p++){
            if(!alive[p]||imm[p]) continue;
            int hcx=hx[p]+HW/2, hcy=hy+HH/2, hr=HW/2-8;
            for(int i=0;i<MAX_BULLES&&alive[p];i++){
                if(!bulles[i].active) continue;
                int r=rayon_bulles(bulles[i].taille);
                int dx=hcx-(bulles[i].x+r), dy=hcy-(bulles[i].y+r);
                if(dx*dx+dy*dy<(hr+r)*(hr+r)) alive[p]=0;
            }
        }

        /* ---- eclairs niveau 3 ---- */
        if(niv==3){
            for(int i=0;i<MAX_BULLES;i++){
                if(!bulles[i].active){eclair_timers[i]=rand()%120+60;continue;}
                if(--eclair_timers[i]<=0){
                    eclair_timers[i]=rand()%180+90;
                    int r=rayon_bulles(bulles[i].taille);
                    eclair_ajouter(&eclairs,bulles[i].x+r,bulles[i].y+r*2);
                }
            }
            eclair_update(&eclairs);
            for(int p=0;p<2;p++){
                if(!alive[p]||imm[p]) continue;
                for(NoeudEclair *e=eclairs.tete;e!=NULL&&alive[p];e=e->suivant)
                    if(e->x>hx[p]&&e->x<hx[p]+HW&&e->y_top<hy+HH) alive[p]=0;
            }
        }

        /* ---- armes tombantes ---- */
        for(NoeudBonus *b=bonus_tomb.tete;b!=NULL;b=b->suivant){
            if(!b->actif) continue;
            b->y+=BONUS_VY;
            if(b->y>SCREEN_H){b->actif=0;continue;}
            for(int p=0;p<2&&b->actif;p++){
                if(!alive[p]) continue;
                if(hx[p]+HW>b->x-BONUS_RAYON&&hx[p]<b->x+BONUS_RAYON&&
                   hy+HH>b->y-BONUS_RAYON&&hy<b->y+BONUS_RAYON){
                    switch(b->type){
                        case BONUS_RAFALE:   active_r=1;timer_r=DUR_BONUS;break;
                        case BONUS_BOUCLIER: active_b=1;timer_b=DUR_BONUS;imm[0]=imm[1]=1;break;
                        case BONUS_TRIPLE:   active_v=1;timer_v=DUR_BONUS;break;
                    }
                    b->actif=0;
                }
            }
        }
        bonus_tomb_nettoyer(&bonus_tomb);

        /* ---- collision joueurs/laser ---- */
        if(laser_active){
            int lh=LASER_LARGEUR+3;
            for(int p=0;p<2;p++){
                if(alive[p]&&!imm[p]&&hx[p]+HW>laser_x-lh&&hx[p]<laser_x+lh){
                    if(a->son_laser) play_sample(a->son_laser, 220, 128, 1000, FALSE);
                    alive[p]=0;
                }
            }
        }

        /* ===================================================== RENDU ===== */
        clear_bitmap(buf);
        stretch_sprite(buf,bg,0,0,SCREEN_W,SCREEN_H);

        if(niv==4&&laser_active)    dessiner_laser(buf,laser_x,laser_frames);
        if(niv==3)
            for(NoeudEclair *e=eclairs.tete;e!=NULL;e=e->suivant)
                dessiner_eclair(buf,e->x,e->y_top,e->frames);

        /* sprites joueurs */
        for(int p=0;p<2;p++){
            if(!alive[p]) continue;
            int pp = (p==0) ? perso1 : perso2;
            stretch_sprite(buf, sprite_perso(a, pp, dir[p], imm[p]), hx[p], hy, HW, HH);
            int col_p = p==0 ? makecol(255,220,50) : makecol(100,220,255);
            const char *pname = p==0 ? pseudo1 : pseudo2;
            textprintf_centre_ex(buf,font,hx[p]+HW/2,hy-12,col_p,-1,"%s",pname);
        }

        /* tirs */
        for(int i=0;i<MAX_TIRS;i++)
            if(tirs[i].active)
                stretch_sprite(buf,a->donut,tirs[i].x,tirs[i].y,30,30);

        /* armes tombantes */
        for(NoeudBonus *b=bonus_tomb.tete;b!=NULL;b=b->suivant){
            if(!b->actif) continue;
            int col; const char *ltr;
            switch(b->type){
                case BONUS_RAFALE:  col=makecol(220,50,50);  ltr="R";break;
                case BONUS_BOUCLIER:col=makecol(50,150,220); ltr="B";break;
                default:            col=makecol(170,80,220); ltr="T";break;
            }
            circlefill(buf,b->x,b->y,BONUS_RAYON,col);
            circle(buf,b->x,b->y,BONUS_RAYON,makecol(255,255,255));
            textprintf_centre_ex(buf,font,b->x,b->y-3,makecol(255,255,255),-1,"%s",ltr);
        }

        /* bulles */
        for(int i=0;i<MAX_BULLES;i++){
            if(!bulles[i].active) continue;
            int r=rayon_bulles(bulles[i].taille), d=r*2;
            int cx=bulles[i].x+r, cy=bulles[i].y+r;
            if(niv==3){
                int t=eclair_timers[i];
                if(t<30){ int pulse=(t%8<4)?7:2; circle(buf,cx,cy,r+8+pulse,makecol(255,255,0)); circle(buf,cx,cy,r+5+pulse,makecol(255,180,0)); }
                else if(t<90){ circle(buf,cx,cy,r+5,makecol(100,100,30)); }
            }
            BITMAP *img=NULL;
            if(niv==4) img=(bulles[i].taille==32)?a->boss_img:a->feu_img;
            else       img=a->bulle_img;
            if(img) stretch_sprite(buf,img,bulles[i].x,bulles[i].y,d,d);
            else { int col=(niv==4&&bulles[i].taille==32)?makecol(255,0,0):(niv==4)?makecol(255,150,0):makecol(0,150,255); circlefill(buf,cx,cy,r,col); }
        }

        /* HUD */
        textprintf_ex(buf,font,10,10,makecol(255,220,50),-1,"P1 %s",pseudo1);
        textprintf_ex(buf,font,10,22,makecol(100,220,255),-1,"P2 %s",pseudo2);
        textprintf_ex(buf,font,10,34,makecol(255,255,255),-1,"Score: %d",*score_total);
        textprintf_ex(buf,font,10,46,makecol(255,220,0),-1,"Niveau: %d/%d",niv,MAX_LEVELS);
        if(!alive[0]) textprintf_ex(buf,font,10,58,makecol(255,80,80),-1,"P1 elimine !");
        if(!alive[1]) textprintf_ex(buf,font,10,70,makecol(255,80,80),-1,"P2 elimine !");
        int secs=frames_left/60;
        textprintf_ex(buf,font,SCREEN_W-120,10,(secs<=10)?makecol(255,50,50):makecol(100,255,100),-1,"Temps: %d",secs);

        if(niv==4){
            int bw=400,bh=20,bx=(SCREEN_W-bw)/2,by=10;
            int fw=(boss_hp*bw)/BOSS_HP_MAX;
            rectfill(buf,bx,by,bx+bw,by+bh,makecol(80,80,80));
            if(fw>0) rectfill(buf,bx,by,bx+fw,by+bh,makecol(220,0,0));
            rect(buf,bx,by,bx+bw,by+bh,makecol(255,255,255));
            textprintf_centre_ex(buf,font,SCREEN_W/2,by+bh+6,makecol(255,50,50),-1,"BOSS HP : %d / %d",boss_hp,BOSS_HP_MAX);
        }
        if(niv==4){
            if(laser_active&&(laser_frames/6)%2==0)
                textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-80,makecol(0,255,80),-1,"!!! LASER !!!");
            else if(!laser_active)
                textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-80,makecol(120,255,120),-1,"Prochain laser : %ds",(LASER_INTERVAL-laser_timer)/60+1);
        }
        if(imm[0]||imm[1])
            textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-60,makecol(100,255,255),-1,"*** INVINCIBLE ! ***");

        bonus_boutons(buf,0,0,0,active_r,active_b,active_v,timer_r,timer_b,timer_v);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H);
        rest(16);
    }

    bonus_tomb_liberer(&bonus_tomb);
    eclair_liberer(&eclairs);

    int resultat;
    if(pause_quit){
        resultat=-1;
    } else if(gagne){
        sauvegarder_hs(niv,score_niv);
        if(a->son_niveau_gagne) play_sample(a->son_niveau_gagne, 220, 128, 1000, FALSE);
        if(niv<MAX_LEVELS){
            sauvegarder_partie(pseudo1,niv+1,*score_total);
            resultat=ecran_fin_niveau(buf,bg,niv,*score_total,pseudo1);
        } else {
            afficher_victoire(buf,bg,a->youwinn_bg,*score_total,pseudo1);
            resultat=2;
        }
    } else if(timeout){
        afficher_timeout(buf,a->gameover_bg,score_niv,niv,pseudo1,a);
        resultat=0;
    } else {
        afficher_gameover(buf,a->gameover_bg,score_niv,niv,pseudo1,a);
        resultat=0;
    }

    destroy_bitmap(buf);
    return resultat;
}
