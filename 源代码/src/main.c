














































































#include "game.h"
#include <SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

Game    g_game;
GameGfx g_gfx;
PlayerGfx g_pgfx[2];
SDL_Renderer *g_renderer = NULL;
const Uint8 *g_keys = NULL;

static SDL_Window *g_win = NULL;
static Uint8 g_keysLocal[SDL_NUM_SCANCODES];   
static Uint8 g_keyEdge[SDL_NUM_SCANCODES];     








#define KEYBUF_SIZE 32                          
static SDL_Scancode g_keyBuf[KEYBUF_SIZE];      
static int g_keyBufCount = 0;                   
static int g_keyG = 0, g_keyH = 0;              
static int g_key1 = 0, g_key2 = 0;              
static int g_slowmo = 0;                        







static void queue_key(SDL_Scancode sc)
{
    switch (sc) {
    case SDL_SCANCODE_S:
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_X:
    case SDL_SCANCODE_SPACE:
    case SDL_SCANCODE_R:
    case SDL_SCANCODE_G:      
    case SDL_SCANCODE_H:      
    case SDL_SCANCODE_1:      
    case SDL_SCANCODE_2:      
    case SDL_SCANCODE_KP_1:   
    case SDL_SCANCODE_KP_2:   
        break;
    case SDL_SCANCODE_A:
    case SDL_SCANCODE_D:
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RIGHT:
        
        if (g_game.state != GS_SELECT && g_game.state != GS_TITLE &&
            g_game.state != GS_RULES) return;
        break;
    default:
        return;
    }
    if (g_keyBufCount >= KEYBUF_SIZE) return;   
    g_keyBuf[g_keyBufCount] = sc;               
    g_keyBufCount++;
}


static void input_clear_queue(void)
{
    g_keyBufCount = 0;
}

#define FRAME_DT  (1.0f / FPS)     


#define SWING_STEPS     8           
#define SWING_ARC_FROM  (-60.0f)    
#define SWING_ARC_TO    30.0f       
#define AXE_ARC_FROM    20.0f       
#define AXE_ARC_TO      (-60.0f)    

static float g_frac = 0;            


static float sx(float x) { return (x + STAGE_W / 2.0f) * STAGE_SCALE; }
static float sy(float y) { return (STAGE_H / 2.0f - y) * STAGE_SCALE; }











typedef struct {
    float x1, x2;    
    float top, bot;  
} Platform;

static const Platform PLATFORMS[] = {
    { -199.0f, -103.0f,   6.0f, -12.0f },   
    {   93.0f,  189.0f,   6.0f, -12.0f },   
    { -183.0f,  177.0f, -50.0f, -70.0f },   
};
#define PLATFORM_COUNT ((int)(sizeof(PLATFORMS) / sizeof(PLATFORMS[0])))


static float surface_below(float x, float y)
{
    float s = GROUND_Y;
    for (int i = 0; i < PLATFORM_COUNT; i++)
        if (x >= PLATFORMS[i].x1 && x <= PLATFORMS[i].x2 &&
            PLATFORMS[i].top <= y && PLATFORMS[i].top > s)
            s = PLATFORMS[i].top;
    return s;
}





static int key_pressed(SDL_Scancode sc)
{
    if (g_keyEdge[sc]) return 1;                
    for (int i = 0; i < g_keyBufCount; i++) {
        if (g_keyBuf[i] == sc) {
            for (int j = i; j < g_keyBufCount - 1; j++)   
                g_keyBuf[j] = g_keyBuf[j + 1];
            g_keyBufCount--;
            return 1;
        }
    }
    return 0;
}


void render_sprite(const Sprite *s, float cx, float cy, int flip, float scaleMul, Uint8 alpha)
{
    if (!s->tex) return;   
    float U = SPRITE_SCALE * scaleMul / s->res;   
    int w = (int)(s->w * U);
    int h = (int)(s->h * U);
    


    float ax = flip ? (float)(s->w - s->ax) : (float)s->ax;
    SDL_Rect dst = {
        (int)(sx(cx) - ax * U),
        (int)(sy(cy) - s->ay * U),
        w, h
    };
    SDL_SetTextureAlphaMod(s->tex, alpha);
    SDL_RenderCopyEx(g_renderer, s->tex, NULL, &dst, 0.0, NULL,
                     flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}



void render_sprite_rot(const Sprite *s, float cx, float cy, float angle)
{
    if (!s->tex) return;   
    float U = SPRITE_SCALE * 1.0f / s->res;
    int w = (int)(s->w * U);
    int h = (int)(s->h * U);
    SDL_Rect dst = {
        (int)(sx(cx) - s->ax * U),
        (int)(sy(cy) - s->ay * U),
        w, h
    };
    SDL_Point c = { (int)(s->ax * U + 0.5f), (int)(s->ay * U + 0.5f) };  
    SDL_SetTextureAlphaMod(s->tex, 255);
    SDL_RenderCopyEx(g_renderer, s->tex, NULL, &dst, (double)angle, &c, SDL_FLIP_NONE);
}


static void render_sprite_px(const Sprite *s, float px, float py, float wpx, float hpx, Uint8 alpha)
{
    if (!s->tex) return;
    SDL_Rect dst = {(int)(px - wpx / 2), (int)(py - hpx / 2), (int)wpx, (int)hpx};
    SDL_SetTextureAlphaMod(s->tex, alpha);
    SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
}


static float swing_angle_step(const Player *p, int s)
{
    if (s <= 0 || s > SWING_STEPS) return 0;   
    float from = (p->weapon == WPN_AXE) ? AXE_ARC_FROM : SWING_ARC_FROM;
    float to   = (p->weapon == WPN_AXE) ? AXE_ARC_TO   : SWING_ARC_TO;
    return from + (to - from) * (s - 1) / (float)(SWING_STEPS - 1);
}

static float swing_angle(const Player *p)
{
    if (p->swingStep <= 0) return 0;
    float a1 = swing_angle_step(p, p->swingStep);
    float a2 = swing_angle_step(p, p->swingStep + 1);
    return a1 + (a2 - a1) * g_frac;   
}

static float spear_off_step(int s)
{
    if (s <= 0 || s > SWING_STEPS) return 0;
    if (s <= 4) return 14.0f * (s - 1) / 3.0f;   
    return 14.0f * (SWING_STEPS - s) / 4.0f;     
}

static float spear_offset(const Player *p)
{
    if (p->swingStep <= 0) return 0;
    float o1 = spear_off_step(p->swingStep);
    float o2 = spear_off_step(p->swingStep + 1);
    return o1 + (o2 - o1) * g_frac;
}

static int gun_frame_step(int s)
{
    if (s <= 0) return 0;        
    if (s <= 2) return 1;        
    if (s <= 5) return 2;        
    return 3;                    
}

static int axe_frame_step(int s)
{
    if (s <= 0) return 0;        
    if (s <= 2) return 0;        
    if (s <= 4) return 1;        
    if (s <= 6) return 2;        
    return 3;                    
}


void draw_text(const char *text, float cx, float cy, float px, SDL_Color color)
{
    int len = (int)strlen(text);
    float totalW = len * 6.0f * px - px;
    float x0 = cx - totalW / 2.0f;
    float y0 = cy - 3.5f * px;
    for (int i = 0; i < len; i++) {
        char ch = text[i];
        if (ch >= 'A' && ch <= 'Z') {
            Sprite *s = &g_gfx.letters[ch - 'A'];
            SDL_Rect dst = {(int)x0, (int)y0, (int)(5 * px), (int)(7 * px)};
            SDL_SetTextureColorMod(s->tex, color.r, color.g, color.b);
            SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
        } else if (ch >= '0' && ch <= '9') {
            Sprite *s = &g_gfx.digits[ch - '0'];
            SDL_Rect dst = {(int)x0, (int)y0, (int)(5 * px), (int)(7 * px)};
            SDL_SetTextureColorMod(s->tex, color.r, color.g, color.b);
            SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
        }
        x0 += 6.0f * px;
    }
}





void draw_cn(const char *text, float cx, float cy, float px, SDL_Color color)
{
    int n = 0;
    float uw = 0.0f;                     
    for (int i = 0; text[i]; ) {
        const unsigned char *u = (const unsigned char *)&text[i];
        if (u[0] >= 0xE0 && u[0] <= 0xEF) {       
            i += 3; uw += 16.0f; n++;
        } else if ((u[0] >= '0' && u[0] <= '9') || (u[0] >= 'A' && u[0] <= 'Z') ||
                   u[0] == '.' || u[0] == '%') {
            i += 1; uw += 16.0f * 5.0f / 7.0f; n++;
        } else {
            i += 1;
        }
    }
    if (n > 0) uw += (float)(n - 1) * 1.0f;     
    float scale = px / 16.0f;
    float x0 = cx - uw * scale / 2.0f;

    for (int i = 0; text[i]; ) {
        const unsigned char *u = (const unsigned char *)&text[i];
        float w = 0.0f;
        if (u[0] >= 0xE0 && u[0] <= 0xEF) {
            Sprite *s = cn_sprite(&text[i]);
            if (s && s->tex) {
                SDL_Rect dst = {(int)x0, (int)(cy - px / 2.0f), (int)px, (int)px};
                SDL_SetTextureColorMod(s->tex, color.r, color.g, color.b);
                SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
            }
            i += 3;
            w = 16.0f;
        } else if (u[0] == '.' || u[0] == '%') {
            
            Sprite *s = (u[0] == '.') ? &g_gfx.digits[10] : &g_gfx.digits[11];
            SDL_Rect dst = {(int)x0, (int)(cy - px / 2.0f),
                            (int)(px * 5.0f / 7.0f), (int)px};
            SDL_SetTextureColorMod(s->tex, color.r, color.g, color.b);
            SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
            i += 1;
            w = 16.0f * 5.0f / 7.0f;
        } else if (u[0] >= '0' && u[0] <= '9') {
            Sprite *s = &g_gfx.digits[u[0] - '0'];
            SDL_Rect dst = {(int)x0, (int)(cy - px / 2.0f),
                            (int)(px * 5.0f / 7.0f), (int)px};
            SDL_SetTextureColorMod(s->tex, color.r, color.g, color.b);
            SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
            i += 1;
            w = 16.0f * 5.0f / 7.0f;
        } else if (u[0] >= 'A' && u[0] <= 'Z') {
            Sprite *s = &g_gfx.letters[u[0] - 'A'];
            SDL_Rect dst = {(int)x0, (int)(cy - px / 2.0f),
                            (int)(px * 5.0f / 7.0f), (int)px};
            SDL_SetTextureColorMod(s->tex, color.r, color.g, color.b);
            SDL_RenderCopy(g_renderer, s->tex, NULL, &dst);
            i += 1;
            w = 16.0f * 5.0f / 7.0f;
        } else {
            i += 1;
            continue;
        }
        x0 += (w + 1.0f) * scale;
    }
}


static void fill_circle(int cx, int cy, int r, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 ca)
{
    SDL_SetRenderDrawColor(g_renderer, cr, cg, cb, ca);
    for (int dy = -r; dy <= r; dy++) {
        int dx = (int)sqrtf((float)(r * r - dy * dy));
        SDL_RenderDrawLine(g_renderer, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}




static void fill_round_rect(int x, int y, int w, int h, int rad,
                            Uint8 cr, Uint8 cg, Uint8 cb, Uint8 ca)
{
    if (rad < 1 || w < 2 * rad || h < 2 * rad) {     
        SDL_Rect rc = { x, y, w, h };
        SDL_SetRenderDrawColor(g_renderer, cr, cg, cb, ca);
        SDL_RenderFillRect(g_renderer, &rc);
        return;
    }
    SDL_SetRenderDrawColor(g_renderer, cr, cg, cb, ca);
    SDL_Rect body = { x + rad, y, w - 2 * rad, h };  
    SDL_RenderFillRect(g_renderer, &body);
    SDL_Rect mid  = { x, y + rad, w, h - 2 * rad };  
    SDL_RenderFillRect(g_renderer, &mid);
    
    for (int i = 0; i < rad; i++) {
        int dy = rad - i;
        int dx = rad - (int)(sqrtf((float)(rad * rad - dy * dy)) + 0.5f);
        if (dx < 0) dx = 0;
        SDL_RenderDrawLine(g_renderer, x + dx, y + i, x + w - 1 - dx, y + i);
        SDL_RenderDrawLine(g_renderer, x + dx, y + h - 1 - i, x + w - 1 - dx, y + h - 1 - i);
    }
}

static void fill_tri(int x1, int y1, int x2, int y2, int x3, int y3,
                     Uint8 cr, Uint8 cg, Uint8 cb)
{
    
    int minY = y1 < y2 ? (y1 < y3 ? y1 : y3) : (y2 < y3 ? y2 : y3);
    int maxY = y1 > y2 ? (y1 > y3 ? y1 : y3) : (y2 > y3 ? y2 : y3);
    if (minY < 0) minY = 0;
    if (maxY >= SCREEN_H) maxY = SCREEN_H - 1;
    SDL_SetRenderDrawColor(g_renderer, cr, cg, cb, 255);
    for (int y = minY; y <= maxY; y++) {
        int xs[3] = {0, 0, 0}, n = 0;
        int pts[3][2] = {{x1, y1}, {x2, y2}, {x3, y3}};
        
        for (int e = 0; e < 3; e++) {
            int ax = pts[e][0], ay = pts[e][1];
            int bx = pts[(e + 1) % 3][0], by = pts[(e + 1) % 3][1];
            if ((ay <= y && by > y) || (by <= y && ay > y)) {
                float t = (float)(y - ay) / (float)(by - ay);
                xs[n++] = (int)(ax + t * (bx - ax));
            }
        }
        if (n >= 2) {
            if (xs[0] > xs[1]) { int t = xs[0]; xs[0] = xs[1]; xs[1] = t; }
            SDL_RenderDrawLine(g_renderer, xs[0], y, xs[1], y);
        }
    }
}



#define BRICK_BW        48      
#define BRICK_BH        24      
#define BRICK_MORTAR    2       
#define BRICK_HL        4       


static const Uint8 BRICK_C_MORTAR[3] = {208, 214, 222};
static const Uint8 BRICK_C_HL[3]     = {226, 232, 238};
static const Uint8 BRICK_C_SHADE[3][3] = {
    {138, 146, 158}, {128, 136, 148}, {148, 156, 166}
};

static void draw_brick_floor(int x0, int y0, int x1, int y1)
{
    SDL_Rect r = {x0, y0, x1 - x0, y1 - y0};
    
    SDL_SetRenderDrawColor(g_renderer, BRICK_C_MORTAR[0], BRICK_C_MORTAR[1], BRICK_C_MORTAR[2], 255);
    SDL_RenderFillRect(g_renderer, &r);
    
    SDL_SetRenderDrawColor(g_renderer, BRICK_C_HL[0], BRICK_C_HL[1], BRICK_C_HL[2], 255);
    for (int i = 0; i < BRICK_HL && y0 + i < y1; i++)
        SDL_RenderDrawLine(g_renderer, x0, y0 + i, x1, y0 + i);
    
    int rowPitch = BRICK_BH + BRICK_MORTAR;
    int colPitch = BRICK_BW + BRICK_MORTAR;
    int row = 0;
    for (int by = y0 + BRICK_HL; by + BRICK_MORTAR < y1; by += rowPitch, row++) {
        int off = (row % 2) ? BRICK_BW / 2 : 0;
        float depth = (float)(by - y0) / (float)(y1 - y0);
        float f = 0.88f + 0.12f * (1.0f - depth);   
        for (int c = -1; ; c++) {
            int bx = x0 + off + c * colPitch;
            if (bx > x1) break;
            int shade = ((row * 7 + c * 13) % 3 + 3) % 3;
            const Uint8 *cs = BRICK_C_SHADE[shade];
            SDL_Rect b = {bx + BRICK_MORTAR, by + BRICK_MORTAR, BRICK_BW, BRICK_BH};
            if (b.x < x0) { b.w -= x0 - b.x; b.x = x0; }
            if (b.x + b.w > x1) b.w = x1 - b.x;
            if (b.y + b.h > y1) b.h = y1 - b.y;
            if (b.w <= 0 || b.h <= 0) continue;
            SDL_SetRenderDrawColor(g_renderer,
                (Uint8)(cs[0] * f), (Uint8)(cs[1] * f), (Uint8)(cs[2] * f), 255);
            SDL_RenderFillRect(g_renderer, &b);
        }
    }
}


static void render_background(void)
{
    
    for (int y = 0; y < SCREEN_H; y++) {
        float t = y / (float)SCREEN_H;
        Uint8 r = (Uint8)(64 + 101 * t);
        Uint8 g = (Uint8)(140 + 75 * t);
        Uint8 b = (Uint8)(228 + 22 * t);
        SDL_SetRenderDrawColor(g_renderer, r, g, b, 255);
        SDL_RenderDrawLine(g_renderer, 0, y, SCREEN_W, y);
    }
    
    int gy = (int)sy(GROUND_Y);
    fill_tri(-100, gy, 300, gy - 260, 700, gy, 96, 128, 180);
    fill_tri(300, gy, 640, gy - 200, 1000, gy, 78, 108, 160);
    
    draw_brick_floor(0, gy, SCREEN_W, SCREEN_H);

    
    if (g_game.state != GS_SELECT) {
        for (int i = 0; i < PLATFORM_COUNT; i++) {
            const Platform *pl = &PLATFORMS[i];
            draw_brick_floor((int)sx(pl->x1), (int)sy(pl->top),
                             (int)sx(pl->x2), (int)sy(pl->bot));
        }
    }
}


static void render_shadow_at(float ox, float oy)
{
    float shadowY = surface_below(ox, oy) - 8.0f;  
    float dist = fabsf(oy - shadowY);
    float size = 192.0f - dist;
    if (size < 25) size = 25;
    float alpha = 255.0f - dist * 2.0f;
    if (alpha < 30) alpha = 30;
    render_sprite(&g_gfx.shadow, ox, shadowY, 0, size / 200.0f, (Uint8)alpha);
}


static void render_player(const Player *p, int pi)
{
    const PlayerGfx *g = &g_pgfx[pi];
    int flip = (p->facing < 0);

    
    if (p->hasLXH && p->lxhMid) return;

    


    int flash = (p->hurtT > HURT_INVULN - HURT_FLASH_TIME);
    const Sprite *b = (flash && g_gfx.flashBody[pi].tex) ? &g_gfx.flashBody[pi] : &g->body[p->bodyFrame];
    const Sprite *h = (flash && g_gfx.flashHead[pi].tex) ? &g_gfx.flashHead[pi] : &g->head;
    render_sprite(b, p->x, p->y, flip, 1.0f, 255);
    
    render_sprite(h, p->x, p->y, flip, 1.0f, 255);

    




    int wf = p->weapon - 1;
    if (wf == 0 || wf == 2) {
        float ang = swing_angle(p);
        int wfr = (wf == 0) ? 0 : axe_frame_step(p->swingStep);
        const Sprite *sp = flip ? &g->weaponMirror[wf][wfr] : &g->weapon[wf][wfr];
        

        render_sprite_rot(sp, p->x, p->y, flip ? -ang : ang);
    } else if (wf == 1) {
        float off = spear_offset(p);
        

        render_sprite(&g->weapon[1][1], p->x + p->facing * off, p->y,
                      flip, 1.0f, 255);
    } else {
        int gf = gun_frame_step(p->swingStep);
        

        render_sprite(&g->weapon[3][gf], p->x, p->y,
                      flip, 1.0f, 255);
    }
}




static void draw_mark_slots(float hx, float hy, float firstC, float step,
                            float mw, float mh, int dir, float pad);


static void render_hp(const Player *p, int pi, float hx, float hy)
{
    
    render_sprite(&g_pgfx[pi].hpBar, hx, hy, 0, 1.0f, 255);
    


    int hp = p->hp;
    if (hp < 0) hp = 0;
    if (hp > MAX_HP) hp = MAX_HP;
    if (hp > 0)
        render_sprite(&g_pgfx[pi].hpFill[hp], hx - 34.0f, hy + 9.0f, 0, 1.0f, 255);

    



    int kdir = (hx < 0) ? 1 : -1;
    draw_mark_slots(hx, hy, 47.0f, 15.0f, 13.0f, 16.0f, kdir, 1.5f);
    if (g_gfx.keyIcon.tex && p->keys > 0) {
        for (int k = 0; k < p->keys && k < KEY_WIN_COUNT; k++)
            render_sprite(&g_gfx.keyIcon, hx + kdir * (47.0f + k * 15.0f), hy,
                          0, 1.0f, 255);
    }
}







#define SKILL_ICON_R  40      
#define SKILL_RING_W  4       

static const char *skillNames[SEL_COUNT] = {
    "飞雷神・二段", "空间系瞬移", "神威・虚化", "替身・世界", "坐标之力", "傲慢的水龙王"
};
static void render_skill(const Player *p, float hx, float hy)
{
    const Sprite *icon = NULL;
    float cd = 0;
    if (p->hasFTG) { icon = &g_gfx.skillIcon; cd = p->ftgCd; }
    else if (p->hasLXH) { icon = &g_gfx.lxhIcon; cd = p->lxhCd; }
    else if (p->hasTobi) { icon = &g_gfx.tobiIcon; cd = p->tobiCd; }
    else if (p->hasDIO) { icon = &g_gfx.dioIcon; cd = p->dioCd; }
    else if (p->hasELN) { icon = &g_gfx.elnIcon; }
    else if (p->hasRDW) { icon = &g_gfx.rdwIcon; cd = p->rdwCd; }
    if (!icon) return;
    float iy = hy - 35.0f;                       
    int locked = (p->curseT > 0);                
    Uint8 a;
    if (p->hasELN)
        a = (p->elnMarks >= 2 && !locked) ? 255 : 80;  
    else
        a = (cd <= 0 && !locked) ? 255 : 80;     
    

    if (icon->tex)
        fill_circle((int)sx(hx), (int)sy(iy), SKILL_ICON_R + SKILL_RING_W, 0, 0, 0, 255);
    render_sprite(icon, hx, iy, 0, 1.0f, a);
    


    {
        const char *sname = NULL;
        if (p->hasFTG) sname = skillNames[0];
        else if (p->hasLXH) sname = skillNames[1];
        else if (p->hasTobi) sname = skillNames[2];
        else if (p->hasDIO) sname = skillNames[3];
        else if (p->hasELN) sname = skillNames[4];
        else if (p->hasRDW) sname = skillNames[5];
        if (sname)
            draw_cn(sname, sx(hx), sy(iy - 29.0f), 20.0f, (SDL_Color){255, 255, 255, 255});
    }
    


    if (p->hasELN) {
        int edir = (hx < 0) ? 1 : -1;                
        draw_mark_slots(hx, iy, 34.0f, 14.0f, 16.0f, 22.0f, edir, 1.5f);
        if (g_gfx.elnMark.tex)
            for (int m = 0; m < p->elnMarks && m < ELN_MARK_MAX; m++)
                render_sprite(&g_gfx.elnMark, hx + edir * (34.0f + m * 14.0f), iy,
                              0, 1.0f, 255);
    }
    if (locked) {
        
        render_sprite(&g_gfx.lockIcon, hx, iy, 0, 1.0f, 255);
        int s = (int)ceilf(p->curseT);
        if (s > 99) s = 99;
        char num[4];
        if (s >= 10) { num[0] = (char)('0' + s / 10); num[1] = (char)('0' + s % 10); num[2] = 0; }
        else { num[0] = (char)('0' + s); num[1] = 0; }
        SDL_Color c = {220, 160, 255, 255};      
        draw_text(num, sx(hx + 30.0f), sy(iy), 2.5f, c);
    } else if (cd > 0) {
        int s = (int)ceilf(cd);
        if (s > 99) s = 99;
        char num[4];                             
        if (s >= 10) { num[0] = (char)('0' + s / 10); num[1] = (char)('0' + s % 10); num[2] = 0; }
        else { num[0] = (char)('0' + s); num[1] = 0; }
        SDL_Color c = {255, 220, 90, 255};
        

        draw_text(num, sx(hx + 30.0f), sy(iy), 2.5f, c); 
    }
}









static void draw_gameover_text(void)
{
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_Rect r = {0, 0, SCREEN_W, SCREEN_H};
    SDL_RenderFillRect(g_renderer, &r);

    
    render_sprite_px(&g_gfx.winIcon, SCREEN_W / 2.0f, 320.0f,
                     (float)WIN_ICON_W, (float)WIN_ICON_H, 255);

    char msg[32];
    sprintf(msg, "PLAYER %d WINS!", g_game.winner);
    SDL_Color gold = {255, 215, 64, 255};
    draw_text(msg, SCREEN_W / 2.0f, 550.0f, 10.0f, gold);
    
    if (g_game.winBy == 1)
        draw_text("ALL 3 KEYS COLLECTED!", SCREEN_W / 2.0f, 605.0f,
                  3.5f, (SDL_Color){255, 255, 255, 255});
    
    if (g_game.winBy == 2)
        draw_text("TIME UP!", SCREEN_W / 2.0f, 605.0f,
                  4.5f, (SDL_Color){255, 255, 255, 255});
    SDL_Color white = {255, 255, 255, 255};
    draw_text("PRESS R TO RESTART", SCREEN_W / 2.0f, 652.0f, 4.0f, white);
    draw_text("ESC TO QUIT", SCREEN_W / 2.0f, 688.0f, 4.0f, white);
}

static void render_gameover(void)
{
    if (g_game.overAdv == 0) {
        

        if (g_game.irisFrame >= IRIS_SWAP_FRAME)
            draw_gameover_text();
        
        if (g_gfx.irisFxN >= IRIS_FRAMES && g_game.irisFrame < IRIS_FRAMES)
            render_sprite_px(&g_gfx.irisFx[g_game.irisFrame], SCREEN_W / 2.0f,
                             SCREEN_H / 2.0f, SCREEN_W, SCREEN_H, 255);
        return;
    }

    
    draw_gameover_text();
}














#define SEL_TILE    96     
#define SEL_GAP     24     
#define SEL_COLS    3      
#define SEL_ROWS    2      
#define SEL_REPEAT  0.15f  


static const SDL_Color selColors[SEL_COUNT] = {
    {231,  76,  60, 255},  
    { 52, 152, 219, 255},  
    { 46, 204, 113, 255},  
    {241, 196,  15, 255},  
    { 39, 150,  80, 255},  
    {230, 126,  34, 255},  
};


static const char *selNames[SEL_COUNT] = {
    "波风水门", "罗小黑", "宇智波带土", "迪奥布兰度", "艾伦耶格尔", "鲁迪乌斯"
};


static void draw_tile(int x, int y, int w, int h, SDL_Color c, Uint8 alpha)
{
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, alpha);
    SDL_Rect r = {x, y, w, h};
    SDL_RenderFillRect(g_renderer, &r);
    SDL_SetRenderDrawColor(g_renderer, (Uint8)(c.r * 0.55f), (Uint8)(c.g * 0.55f),
                           (Uint8)(c.b * 0.55f), alpha);
    for (int i = 0; i < 3; i++) {              
        SDL_RenderDrawRect(g_renderer, &r);
        r.x++; r.y++; r.w -= 2; r.h -= 2;
    }
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
}


static void draw_frame(int x, int y, int w, int h, SDL_Color c, int t)
{
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, 255);
    for (int i = 0; i < t; i++) {
        SDL_Rect r = {x - i, y - i, w + 2 * i, h + 2 * i};
        SDL_RenderDrawRect(g_renderer, &r);
    }
}






#define MARK_SLOT_R  6    
static void draw_mark_slots(float hx, float hy, float firstC, float step,
                            float mw, float mh, int dir, float pad)
{
    float left  = firstC - mw / 2.0f;                 
    float right = firstC + 2.0f * step + mw / 2.0f;   
    if (dir < 0) { float t = left; left = -right; right = -t; }   
    int px = (int)(sx(hx + left - pad));
    int py = (int)(sy(hy + mh / 2.0f + pad));         
    int w  = (int)(sx(hx + right + pad)) - px;
    int h  = (int)(sy(hy - mh / 2.0f - pad)) - py;
    fill_round_rect(px, py, w, h, MARK_SLOT_R, 0, 0, 0, 255);
}


static void fill_rect_a(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_renderer, r, g, b, a);
    SDL_Rect rc = {x, y, w, h};
    SDL_RenderFillRect(g_renderer, &rc);
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
}


static void sel_side_geometry(int pi, int *gridX0, int *gridY0, int *dispCX, int *dispCY)
{
    int cx = (pi == 0) ? 240 : 720;              
    *gridX0 = cx - (SEL_COLS * SEL_TILE + (SEL_COLS - 1) * SEL_GAP) / 2;
    *gridY0 = 540 - (SEL_ROWS * SEL_TILE + (SEL_ROWS - 1) * SEL_GAP) / 2;
    *dispCX = cx;
    *dispCY = 180;                               
}


static void render_select_side(int pi)
{
    int gx, gy, dcx, dcy;
    sel_side_geometry(pi, &gx, &gy, &dcx, &dcy);
    int halfW = SCREEN_W / 2;
    int x0 = pi * halfW;

    
    fill_rect_a(x0, 0, halfW, SCREEN_H / 2, (pi == 0) ? 60 : 16,
                (pi == 0) ? 10 : 26, (pi == 0) ? 10 : 60, 60);
    fill_rect_a(x0, SCREEN_H / 2, halfW, SCREEN_H / 2, 8, 10, 24, 90);

    
    draw_frame(dcx - 100, dcy - 100, 200, 200, (SDL_Color){90, 95, 110, 255}, 2);
    if (g_game.selConfirmed[pi]) {
        int c = g_game.selChoice[pi];
        
        render_sprite_px(&g_gfx.selFace[c], (float)dcx, (float)dcy, 160.0f, 160.0f, 255);
        fill_rect_a(dcx - 80, dcy + 44, 160, 30, 0, 0, 0, 150);
        draw_cn(selNames[c], (float)dcx, (float)(dcy + 58), 24.0f,
                (SDL_Color){255, 255, 255, 255});
        draw_text("READY", (float)dcx, (float)(dcy + 130), 4.0f,
                  (SDL_Color){46, 204, 113, 255});
    }

    
    for (int i = 0; i < SEL_COUNT; i++) {
        int tx = gx + (i % SEL_COLS) * (SEL_TILE + SEL_GAP);
        int ty = gy + (i / SEL_COLS) * (SEL_TILE + SEL_GAP);
        int chosen = g_game.selConfirmed[pi] && g_game.selChoice[pi] == i;
        Uint8 a = (g_game.selConfirmed[pi] && !chosen) ? 60 : 255;  
        

        SDL_Color tileC = (i == 0) ? (SDL_Color){255, 196, 60, 255}
                        : (i == 1) ? (SDL_Color){70, 70, 80, 255}
                        : (i == 2) ? (SDL_Color){150, 42, 48, 255}
                        : selColors[i];
        draw_tile(tx, ty, SEL_TILE, SEL_TILE, tileC, a);
        
        render_sprite_px(&g_gfx.selFace[i], (float)(tx + SEL_TILE / 2),
                         (float)(ty + SEL_TILE / 2), (float)(SEL_TILE - 4),
                         (float)(SEL_TILE - 4), a);
        fill_rect_a(tx + 2, ty + SEL_TILE - 28, SEL_TILE - 4, 28, 0, 0, 0, 150);
        draw_cn(selNames[i], (float)(tx + SEL_TILE / 2), (float)(ty + SEL_TILE - 14),
                16.0f, (SDL_Color){255, 255, 255, 255});
        
        if ((!g_game.selConfirmed[pi] && g_game.selCursor[pi] == i) || chosen)
            draw_frame(tx, ty, SEL_TILE, SEL_TILE, (SDL_Color){255, 215, 64, 255}, 4);
    }

    
    SDL_Color pc = (pi == 0) ? (SDL_Color){255, 120, 100, 255}
                             : (SDL_Color){110, 190, 255, 255};
    char label[16];
    sprintf(label, "玩家%d", pi + 1);
    draw_cn(label, (float)dcx, 36.0f, 24.0f, pc);

    if (g_game.selConfirmed[pi])
        draw_cn("已确认", (float)(gx + (SEL_COLS * SEL_TILE + (SEL_COLS - 1) * SEL_GAP) / 2),
                684.0f, 24.0f, (SDL_Color){46, 204, 113, 255});
    else
        draw_text(pi == 0 ? "AD SELECT  S CONFIRM" : "ARROW SELECT  DOWN CONFIRM",
                  (float)(gx + (SEL_COLS * SEL_TILE + (SEL_COLS - 1) * SEL_GAP) / 2),
                  684.0f, 3.0f, (SDL_Color){255, 255, 255, 255});
}





static void render_title(void)
{
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_Rect bg = {0, 0, SCREEN_W, SCREEN_H};
    SDL_RenderFillRect(g_renderer, &bg);

    float t = g_game.titleT;

    
    float k = t / TITLE_FADE_TIME;
    if (k < 0) k = 0; if (k > 1) k = 1;
    if (k > 0)
        render_sprite_px(&g_gfx.titleIcon, SCREEN_W / 2.0f, TITLE_ICON_CY,
                         (float)TITLE_ICON_W, (float)TITLE_ICON_H, (Uint8)(k * 255.0f));

    
    float h = (t - TITLE_FADE_TIME) / TITLE_HINT_FADE;
    if (h < 0) h = 0; if (h > 1) h = 1;
    if (h > 0) {
        static const char *titleLines[2] = {"开始游戏", "游戏规则"};   
        for (int i = 0; i < 2; i++) {
            float ly = TITLE_MENU_Y + i * TITLE_MENU_DY;
            int sel = (g_game.titleCursor == i);
            SDL_Color c = sel
                ? (SDL_Color){(Uint8)(255.0f * h), (Uint8)(215.0f * h), (Uint8)(64.0f * h), 255}
                : (SDL_Color){(Uint8)(255.0f * h), (Uint8)(255.0f * h), (Uint8)(255.0f * h), 255};
            draw_cn(titleLines[i], SCREEN_W / 2.0f, ly, 28.0f, c);
            if (sel && h >= 1.0f)   
                draw_frame((int)(SCREEN_W / 2.0f - 150), (int)(ly - 22), 300, 44,
                           (SDL_Color){255, 215, 64, 255}, 2);
        }
        
        SDL_Color tip = {(Uint8)(190.0f * h), (Uint8)(190.0f * h), (Uint8)(200.0f * h), 255};
        draw_cn("A・D切换", SCREEN_W / 2.0f - 95.0f, 656.0f, 18.0f, tip);
        draw_cn("S确认",   SCREEN_W / 2.0f + 95.0f, 656.0f, 18.0f, tip);
    }
}




#define RULE_TITLE_Y   80.0f    
#define RULE_BODY_Y    150.0f   
#define RULE_LINE_DY   34.0f    
#define RULE_HINT_Y    660.0f   
#define RULE_COL_ACT   200.0f   
#define RULE_COL_P1    470.0f   
#define RULE_COL_P2    750.0f   

static void render_rules(void)
{
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_Rect bg = {0, 0, SCREEN_W, SCREEN_H};
    SDL_RenderFillRect(g_renderer, &bg);

    const SDL_Color gold  = {255, 215, 64, 255};
    const SDL_Color white = {255, 255, 255, 255};
    const SDL_Color dim   = {190, 190, 200, 255};
    const SDL_Color p1c   = { 90, 150, 255, 255};   
    const SDL_Color p2c   = {255,  90,  90, 255};   

    int pg = g_game.rulePage;
    static const char *titles[RULE_PAGE_MAX] = {
        "基本操作", "对局与获胜", "道具与武器", "角色技能・上", "角色技能・下"
    };
    draw_cn(titles[pg], SCREEN_W / 2.0f, RULE_TITLE_Y, 36.0f, gold);

    if (pg == 0) {
        
        static const char *acts[] = {"左移・右移", "跳跃", "二段跳", "攻击・射击", "技能一", "技能二"};
        static const char *p1k[]  = {"A・D", "W", "X", "S", "G", "H"};
        static const char *p2k[]  = {"←・→", "↑", "空格", "↓", "1", "2"};
        draw_cn("动作", RULE_COL_ACT, RULE_BODY_Y - 20.0f, 20.0f, gold);
        draw_cn("玩家1・蓝", RULE_COL_P1, RULE_BODY_Y - 20.0f, 20.0f, p1c);
        draw_cn("玩家2・红", RULE_COL_P2, RULE_BODY_Y - 20.0f, 20.0f, p2c);
        for (int i = 0; i < 6; i++) {
            float yy = RULE_BODY_Y + 22.0f + i * 40.0f;
            draw_cn(acts[i], RULE_COL_ACT, yy, 22.0f, white);
            draw_cn(p1k[i],  RULE_COL_P1,  yy, 22.0f, white);
            draw_cn(p2k[i],  RULE_COL_P2,  yy, 22.0f, white);
        }
        draw_cn("R・回选人界面・ESC・退出游戏", SCREEN_W / 2.0f, 448.0f, 22.0f, dim);
        draw_cn("移动有惯性・按住加速・松手滑行", SCREEN_W / 2.0f, 482.0f, 22.0f, dim);
        draw_cn("空中二段跳可跳上更高的平台", SCREEN_W / 2.0f, 516.0f, 22.0f, dim);
    } else if (pg == 1) {
        
        static const char *lines[] = {
            "双方17点血・先归零者判负",
            "60秒倒计时・时间到血多者胜",
            "血量相同・加时30秒再战",
            "钥匙15秒刷一把・先捡满3把立即获胜",
            "血条旁的钥匙槽显示收集进度",
            "被击中会弹飞・落地有短暂保护",
            "受击后有短暂无敌・不会连续掉血",
        };
        for (int i = 0; i < 7; i++)
            draw_cn(lines[i], SCREEN_W / 2.0f, RULE_BODY_Y + i * RULE_LINE_DY, 22.0f, white);
    } else if (pg == 2) {
        
        static const char *lines[] = {
            "道具先出现影子・3至6秒后弹出",
            "血瓶・回2血・概率15%",
            "枪・远程子弹・伤害1・概率35%",
            "矛・伤害2・概率30%",
            "斧・伤害3・概率20%",
            "初始武器是剑・伤害1",
            "捡到的武器10秒后换回剑",
            "钥匙不算武器・只记数量",
        };
        for (int i = 0; i < 8; i++)
            draw_cn(lines[i], SCREEN_W / 2.0f, RULE_BODY_Y + i * RULE_LINE_DY, 22.0f, white);
    } else if (pg == 3) {
        
        static const char *lines[] = {
            "波风水门・飞雷神・二段",
            "G放苦无・H瞬移到苦无处",
            "瞬移冷却8秒・近处有敌发光3秒・命中3伤",
            "罗小黑・空间系瞬移",
            "H向前瞬移四分之一地图・冷却6秒",
            "瞬移穿过对手・擦身斩伤害1",
            "瞬移后必得武器・剑35枪25矛25斧15",
            "宇智波带土・神威・虚化",
            "G虚化3.5秒无敌・冷却12秒",
            "打虚化带土者被诅咒3.4秒・禁技能",
        };
        for (int i = 0; i < 10; i++)
            draw_cn(lines[i], SCREEN_W / 2.0f, RULE_BODY_Y + i * RULE_LINE_DY, 22.0f,
                    (i == 0 || i == 3 || i == 7) ? gold : white);
    } else {
        
        static const char *lines[] = {
            "迪奥・替身・世界",
            "G时停对手4秒・冷却14秒",
            "被动回血・每10秒加1血",
            "艾伦・坐标之力",
            "长按G蓄力・一层2.4秒・最多3层",
            "每层加速20%・蓄力时站桩",
            "H巨人拳・伤害5・消耗2层",
            "鲁迪乌斯・傲慢的水龙王",
            "G水球・2伤・减速20%",
            "H冰刺・2伤・冻结3秒",
            "共用冷却8秒・施法站桩2秒",
        };
        for (int i = 0; i < 11; i++)
            draw_cn(lines[i], SCREEN_W / 2.0f, RULE_BODY_Y + i * RULE_LINE_DY, 22.0f,
                    (i == 0 || i == 3 || i == 7) ? gold : white);
    }

    
    char pageBuf[64];
    snprintf(pageBuf, sizeof(pageBuf), "第%d页・共%d页", pg + 1, RULE_PAGE_MAX);
    draw_cn("A・D翻页", 250.0f, RULE_HINT_Y, 20.0f, dim);
    draw_cn(pageBuf,   SCREEN_W / 2.0f, RULE_HINT_Y, 20.0f, dim);
    draw_cn("S・返回", 710.0f, RULE_HINT_Y, 20.0f, dim);
}


static void render_select(void)
{
    render_background();
    
    fill_rect_a(SCREEN_W / 2 - 1, 0, 2, SCREEN_H, 255, 255, 255, 70);
    draw_cn("选择角色", SCREEN_W / 2.0f, 36.0f, 24.0f, (SDL_Color){255, 215, 64, 255});
    
    draw_frame(SCREEN_W / 2 - 85, 58, 170, 36, (SDL_Color){255, 215, 64, 255}, 2);
    draw_cn("返回登录界面・R", SCREEN_W / 2.0f, 76.0f, 20.0f, (SDL_Color){255, 215, 64, 255});
    render_select_side(0);
    render_select_side(1);
}





static void render_countdown(void)
{
    if (g_gfx.countdownFxN == CD_FX_FRAMES &&
        g_game.cdFrame > 0 && g_game.cdFrame <= CD_FX_FRAMES) {
        render_sprite(&g_gfx.countdownFx[g_game.cdFrame - 1], 0.0f, 0.0f, 0, 1.0f, 255);
    } else {
        int left = CD_FX_FRAMES - g_game.cdFrame;   
        int n = (left > 62) ? 3 : (left > 31) ? 2 : 1;
        char num[2] = {(char)('0' + n), 0};
        draw_text(num, SCREEN_W / 2.0f, SCREEN_H / 2.0f, 14.0f, (SDL_Color){255, 215, 64, 255});
    }
}



static int player_spawned(int pi)
{
    if (g_game.state != GS_SPAWN) return 1;   
    int show = (pi == 0) ? SPAWN_FX_P1_SHOW : SPAWN_FX_P2_SHOW;
    return g_game.spawnFrame >= show;
}


static void render(void)
{
    
    if (g_game.state == GS_TITLE) { render_title(); return; }
    if (g_game.state == GS_RULES) { render_rules(); return; }

    

    if (g_game.state == GS_SELECT || g_game.state == GS_READY) {
        render_select();
        if (g_game.state == GS_READY) render_countdown();
        return;
    }

    render_background();

    
    render_shadow_at(g_game.item.x, g_game.item.y);
    render_shadow_at(g_game.key.x, g_game.key.y);
    if (player_spawned(0) && !(g_game.p1.hasLXH && g_game.p1.lxhMid))
        render_shadow_at(g_game.p1.x, g_game.p1.y);
    if (player_spawned(1) && !(g_game.p2.hasLXH && g_game.p2.lxhMid))
        render_shadow_at(g_game.p2.x, g_game.p2.y);

    
    if (g_game.item.delay <= 0) {
        float t = g_game.item.spawnT / ITEM_POP_TIME;   
        if (t > 1.0f) t = 1.0f;
        float sc = 0.4f + 0.6f * t;
        Uint8 a = (Uint8)(130.0f + 125.0f * t);
        

        if (g_game.item.type == ITEM_HP && g_gfx.hpHeartN == HP_HEART_FRAMES) {
            int fr = (int)(g_game.item.animT * HP_HEART_FPS) % HP_HEART_FRAMES;
            render_sprite(&g_gfx.hpHeart[fr], g_game.item.x, g_game.item.y,
                          0, sc * HP_HEART_SCALE, a);
        } else {
            render_sprite(&g_gfx.item[g_game.item.type - 1], g_game.item.x, g_game.item.y,
                          0, sc, a);
        }
    }

    


    if (g_game.key.delay <= 0) {
        float t = g_game.key.spawnT / ITEM_POP_TIME;   
        if (t > 1.0f) t = 1.0f;
        float sc = 0.4f + 0.6f * t;
        Uint8 a = (Uint8)(130.0f + 125.0f * t);
        if (g_gfx.keyGlintN == KEY_GLINT_FRAMES) {
            int fr = (int)(g_game.key.animT * KEY_GLINT_FPS) % KEY_GLINT_FRAMES;
            render_sprite(&g_gfx.keyGlint[fr], g_game.key.x, g_game.key.y,
                          0, sc * KEY_FX_SCALE, a);
        } else if (g_gfx.keyIcon.tex) {
            render_sprite(&g_gfx.keyIcon, g_game.key.x, g_game.key.y, 0, sc, a);
        }
    }

    
    render_hp(&g_game.p1, 0, -200.0f, 166.0f);
    render_hp(&g_game.p2, 1, 200.0f, 166.0f);
    
    render_skill(&g_game.p1, -200.0f, 166.0f);
    render_skill(&g_game.p2, 200.0f, 166.0f);

    
    if (g_game.state == GS_PLAYING) {
        int s = (int)ceilf(g_game.roundT);
        if (s < 0) s = 0;
        if (s > 99) s = 99;
        float cx = sx(0.0f), cy = sy(145.0f);
        const float px = 7.0f;                       
        SDL_Color col = (s <= 10) ? (SDL_Color){255, 80, 60, 255}
                                  : (SDL_Color){255, 235, 150, 255};
        if (s < 10) {
            SDL_Texture *t = g_gfx.digits[s].tex;
            SDL_SetTextureColorMod(t, col.r, col.g, col.b);
            SDL_Rect r = {(int)(cx - 2.5f * px), (int)(cy - 3.5f * px), (int)(5 * px), (int)(7 * px)};
            SDL_RenderCopy(g_renderer, t, NULL, &r);
            SDL_SetTextureColorMod(t, 255, 255, 255);
        } else {
            SDL_Texture *t1 = g_gfx.digits[s / 10].tex;
            SDL_Texture *t2 = g_gfx.digits[s % 10].tex;
            SDL_SetTextureColorMod(t1, col.r, col.g, col.b);
            SDL_SetTextureColorMod(t2, col.r, col.g, col.b);
            SDL_Rect r1 = {(int)(cx - 5.5f * px), (int)(cy - 3.5f * px), (int)(5 * px), (int)(7 * px)};
            SDL_Rect r2 = {(int)(cx + 0.5f * px), (int)(cy - 3.5f * px), (int)(5 * px), (int)(7 * px)};
            SDL_RenderCopy(g_renderer, t1, NULL, &r1);
            SDL_RenderCopy(g_renderer, t2, NULL, &r2);
            SDL_SetTextureColorMod(t1, 255, 255, 255);
            SDL_SetTextureColorMod(t2, 255, 255, 255);
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (!p->hasLXH || p->lxhT <= 0) continue;
            Uint8 a = (Uint8)(255.0f * p->lxhT / LXH_FACE_TIME);
            if (a > 255) a = 255;
            render_sprite(&g_gfx.lxhFace, p->lxhFromX + p->lxhDir * LXH_FACE_OFF,
                          p->lxhFromY + LXH_FACE_DY, 0, 1.0f, a);
            render_sprite(&g_gfx.lxhFace, p->lxhToX - p->lxhDir * LXH_FACE_OFF,
                          p->lxhToY + LXH_FACE_DY, 0, 1.0f, a);
        }
    }

    




    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->hasRDW && p->rdwCastT > 0 && g_gfx.rdwRuneN > 0) {
                float elapsed = RDW_CAST_LOCK - p->rdwCastT;
                int f = ((int)(elapsed * RDW_FX_FPS)) % g_gfx.rdwRuneN;
                render_sprite(&g_gfx.rdwRune[f], p->rdwCastX, p->rdwCastY, 0,
                              RDW_RUNE_SCALE, 255);
            }
        }
    }

    




    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (!p->hasRDW || p->rdwIceT <= 0 || g_gfx.rdwIceN <= 0) continue;
            float elapsed = RDW_ICE_TIME - p->rdwIceT;
            int f = (int)(elapsed * RDW_FX_FPS);
            if (f >= RDW_ICE_HOLD_FRAME) f = RDW_ICE_HOLD_FRAME;  
            if (f >= g_gfx.rdwIceN) f = g_gfx.rdwIceN - 1;
            

            float ax = (p->rdwIceDir >= 0) ? p->rdwIceX : p->rdwIceX + RDW_ICE_VISUAL_LEN;
            render_sprite(&g_gfx.rdwIce[f], ax, p->rdwIceY,
                          p->rdwIceDir < 0, 1.0f, 255);
        }
    }

    




    if (g_game.state == GS_SPAWN) {
        int f = g_game.spawnFrame - 1;   
        if (f >= 0 && f < SPAWN_FX_P1_FRAMES && g_gfx.spawnFxP1N == SPAWN_FX_P1_FRAMES)
            render_sprite(&g_gfx.spawnFxP1[f], g_game.p1.x, g_game.p1.y - 7.0f,
                          0, 1.0f, 255);
        if (f >= 0 && f < SPAWN_FX_P2_FRAMES && g_gfx.spawnFxP2N == SPAWN_FX_P2_FRAMES)
            render_sprite(&g_gfx.spawnFxP2[f], g_game.p2.x, g_game.p2.y - 7.0f,
                          0, SPAWN_FX_P2_SCALE, 255);
    }

    


    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->lxhSlashT <= 0 || g_gfx.lxhSlashN <= 0) continue;
            float played = LXH_SLASH_DUR - p->lxhSlashT;
            int f = (int)(played * LXH_SLASH_FPS);
            if (f < 0) f = 0;
            if (f >= g_gfx.lxhSlashN) f = g_gfx.lxhSlashN - 1;
            float gy = surface_below(p->x, p->y);   
            render_sprite(&g_gfx.lxhSlash[f], p->x, gy, p->lxhSlashDir < 0, 1.0f, 255);
        }
    }

    


    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->ftgSlashT <= 0 || g_gfx.ftgSlashN <= 0) continue;
            float played = FTG_SLASH_DUR - p->ftgSlashT;
            int f = (int)(played * FTG_SLASH_FPS);
            if (f < 0) f = 0;
            if (f >= g_gfx.ftgSlashN) f = g_gfx.ftgSlashN - 1;
            float gy = surface_below(p->x, p->y);
            render_sprite(&g_gfx.ftgSlash[f], p->x, gy, p->ftgSlashDir < 0,
                          FTG_SLASH_SCALE, 255);
        }
    }

    
    if (player_spawned(0)) render_player(&g_game.p1, 0);
    if (player_spawned(1)) render_player(&g_game.p2, 1);

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->dmgShowT <= 0) continue;
            float u = 1.0f - p->dmgShowT / DMG_SHOW_TIME;   
            float fy = p->y + 26.0f + 14.0f * u;             
            float cx = sx(p->x), cy = sy(fy);
            Uint8 a = (Uint8)(255.0f * (1.0f - u * u));      
            const float px = 5.0f;                           
            int d = p->dmgShow;
            if (d < 0) d = 0;
            
            SDL_Rect bar = {(int)(cx - 8.0f), (int)(cy - 2.0f), 6, 4};
            SDL_SetRenderDrawColor(g_renderer, 255, 90, 70, a);
            SDL_RenderFillRect(g_renderer, &bar);
            if (d < 10) {
                SDL_Texture *t = g_gfx.digits[d].tex;
                SDL_SetTextureColorMod(t, 255, 90, 70);
                SDL_SetTextureAlphaMod(t, a);
                SDL_Rect r = {(int)(cx + 2.0f), (int)(cy - 3.5f * px), (int)(5 * px), (int)(7 * px)};
                SDL_RenderCopy(g_renderer, t, NULL, &r);
                SDL_SetTextureColorMod(t, 255, 255, 255);
                SDL_SetTextureAlphaMod(t, 255);
            } else {
                SDL_Texture *t1 = g_gfx.digits[d / 10].tex;
                SDL_Texture *t2 = g_gfx.digits[d % 10].tex;
                SDL_SetTextureColorMod(t1, 255, 90, 70); SDL_SetTextureAlphaMod(t1, a);
                SDL_SetTextureColorMod(t2, 255, 90, 70); SDL_SetTextureAlphaMod(t2, a);
                SDL_Rect r1 = {(int)(cx - 3.0f), (int)(cy - 3.5f * px), (int)(5 * px), (int)(7 * px)};
                SDL_Rect r2 = {(int)(cx + 7.0f), (int)(cy - 3.5f * px), (int)(5 * px), (int)(7 * px)};
                SDL_RenderCopy(g_renderer, t1, NULL, &r1);
                SDL_RenderCopy(g_renderer, t2, NULL, &r2);
                SDL_SetTextureColorMod(t1, 255, 255, 255); SDL_SetTextureAlphaMod(t1, 255);
                SDL_SetTextureColorMod(t2, 255, 255, 255); SDL_SetTextureAlphaMod(t2, 255);
            }
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->glowT <= 0 || g_gfx.ftgGlowN < 4) continue;
            if (!player_spawned(pi)) continue;       
            float t = FTG_GLOW_TIME - p->glowT;      
            Uint8 a = (Uint8)(160.0f + 95.0f * sinf(t * 10.0f));   
            render_sprite(&g_gfx.ftgGlow[p->bodyFrame], p->x, p->y,
                          p->facing < 0, 1.0f, a);
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->hasTobi && p->tobiT > 0 && g_gfx.tobiGlitchN > 0) {
                float elapsed = TOBI_TIME - p->tobiT;
                int f = ((int)(elapsed * TOBI_GLITCH_BASE_FPS)) % g_gfx.tobiGlitchN;
                
                float fade = (elapsed < TOBI_GLITCH_FADE_IN)
                             ? elapsed / TOBI_GLITCH_FADE_IN : 1.0f;
                if (p->tobiT < TOBI_GLITCH_FADE_OUT)
                    fade = p->tobiT / TOBI_GLITCH_FADE_OUT;
                if (fade > 1.0f) fade = 1.0f;
                if (fade <= 0.0f) continue;
                render_sprite(&g_gfx.tobiGlitch[f], p->x, p->y - 7.0f, 0, 1.0f,
                              (Uint8)(255.0f * fade));
            }
            if (p->curseT > 0 && g_gfx.tobiCurseN > 0) {
                float played = TOBI_CURSE_DUR - p->curseT;
                int f = (int)(played * TOBI_GLITCH_BASE_FPS);
                if (f < 0) f = 0;
                if (f >= g_gfx.tobiCurseN) f = g_gfx.tobiCurseN - 1;
                render_sprite(&g_gfx.tobiCurse[f], p->x, p->y - 7.0f, 0, 1.0f, 255);
            }
        }
    }

    



    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            int n = (pi == 0) ? g_gfx.charmP1N : g_gfx.charmP2N;
            if (p->charmT > 0 && n > 0) {
                float elapsed = CHARM_DUR - p->charmT;
                int f = (int)(elapsed * CHARM_FPS);
                if (f < 0) f = 0;
                if (f >= n) f = n - 1;
                render_sprite((pi == 0) ? &g_gfx.charmP1[f] : &g_gfx.charmP2[f],
                              p->x, p->y - 7.0f, 0, 1.0f, 255);
            }
        }
    }

    



    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->exclaimT > 0 && g_gfx.exclaimN > 0) {
                float elapsed = EXCLAIM_DUR - p->exclaimT;
                int f = (int)(elapsed * EXCLAIM_FPS);
                if (f < 0) f = 0;
                if (f >= g_gfx.exclaimN) f = g_gfx.exclaimN - 1;
                render_sprite(&g_gfx.exclaim[f], p->x, p->y - 7.0f, 0, 1.0f, 255);
            }
        }
    }

    


    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->slowT > 0 && g_gfx.dioSlowN > 0) {
                float elapsed = DIO_TIME - p->slowT;
                int f = ((int)(elapsed * DIO_SLOW_BASE_FPS)) % g_gfx.dioSlowN;
                float fade = (elapsed < DIO_SLOW_FADE_IN)
                             ? elapsed / DIO_SLOW_FADE_IN : 1.0f;
                if (p->slowT < DIO_SLOW_FADE_OUT)
                    fade = p->slowT / DIO_SLOW_FADE_OUT;
                if (fade > 1.0f) fade = 1.0f;
                if (fade <= 0.0f) continue;
                render_sprite(&g_gfx.dioSlow[f], p->x, p->y - 7.0f, 0, 1.0f,
                              (Uint8)(255.0f * fade));
            }
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->elnChargeT > 0 && g_gfx.elnRageN > 0) {
                int f = ((int)(p->elnChargeT * ELN_RAGE_BASE_FPS)) % g_gfx.elnRageN;
                render_sprite(&g_gfx.elnRage[f], p->x, p->y - 7.0f, 0, 1.0f, 255);
            }
        }
    }

    


    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->elnBluntT > 0 && g_gfx.elnBluntN > 0) {
                float played = ELN_BLUNT_TIME - p->elnBluntT;
                int f = (int)(played * ELN_BLUNT_BASE_FPS);
                if (f < 0) f = 0;
                if (f >= g_gfx.elnBluntN) f = g_gfx.elnBluntN - 1;
                render_sprite(&g_gfx.elnBlunt[f], p->elnBluntX,
                              p->elnBluntY + 26.0f, 0, 1.5f, 255);
            }
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->elnFistT > 0 && g_gfx.elnFist.tex) {
                float u = 1.0f - p->elnFistT / ELN_FIST_TIME;   
                float fy = (p->elnFistY + 26.0f)
                         + ELN_FIST_FALL_H * (1.0f - u) * (1.0f - u);
                render_sprite(&g_gfx.elnFist, p->elnFistX, fy, 0, 1.0f, 255);
            }
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->elnBoomT > 0 && g_gfx.elnBoomN > 0) {
                float played = ELN_BOOM_TIME - p->elnBoomT;
                int f = (int)(played * ELN_BOOM_BASE_FPS);
                if (f < 0) f = 0;
                if (f >= g_gfx.elnBoomN) f = g_gfx.elnBoomN - 1;
                render_sprite(&g_gfx.elnBoom[f], p->elnBoomX, p->elnBoomY, 0, 1.0f, 255);
            }
        }
    }

    


    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (!p->hasRDW || g_gfx.rdwOrbN <= 0) continue;
            for (int i = 0; i < RDW_ORB_MAX; i++) {
                const RdwOrb *o = &p->rdwOrbs[i];
                if (!o->active) continue;
                float elapsed = RDW_ORB_TIME - o->t;
                int f = ((int)(elapsed * RDW_FX_FPS)) % g_gfx.rdwOrbN;
                render_sprite(&g_gfx.rdwOrb[f], o->x, o->y - RDW_ORB_FLOAT, 0, 1.0f, 255);
            }
        }
    }

    

    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->frozenT > 0 && g_gfx.rdwFrozenN > 0) {
                float elapsed = RDW_FROZEN_TIME - p->frozenT;
                int f = ((int)(elapsed * RDW_FX_FPS)) % g_gfx.rdwFrozenN;
                float fade = (elapsed < 0.2f) ? elapsed / 0.2f : 1.0f;
                if (fade > 1.0f) fade = 1.0f;
                if (fade <= 0.0f) continue;
                render_sprite(&g_gfx.rdwFrozen[f], p->x, p->y - 7.0f, 0, 1.0f,
                              (Uint8)(255.0f * fade));
            }
        }
    }

    

    if (g_game.p1.kunaiOn)
        render_sprite(&g_gfx.kunai, g_game.p1.kunaiX, g_game.p1.kunaiY - 2.0f, 0, 1.0f, 255);
    if (g_game.p2.kunaiOn)
        render_sprite(&g_gfx.kunai, g_game.p2.kunaiX, g_game.p2.kunaiY - 2.0f, 0, 1.0f, 255);

    


    {
        const Player *fps[2] = {&g_game.p1, &g_game.p2};
        for (int pi = 0; pi < 2; pi++) {
            const Player *p = fps[pi];
            if (p->flashT <= 0) continue;
            if (g_gfx.ftgFlashN > 0) {
                float elapsed = FTG_FLASH_DUR - p->flashT;
                int f = (int)(elapsed * FTG_FLASH_PLAY_FPS);
                if (f < 0) f = 0;
                if (f >= g_gfx.ftgFlashN) f = g_gfx.ftgFlashN - 1;
                render_sprite(&g_gfx.ftgFlash[f], p->flashX, p->flashY + 8.0f, 0,
                              FTG_FLASH_SCALE, 255);
            } else {
                float t = p->flashT / FTG_FLASH_DUR;         
                if (t > 1.0f) t = 1.0f;
                Uint8 a = (Uint8)(230 * t);
                int r = (int)(10 + (1.0f - t) * 26);         
                int fx = (int)sx(p->flashX), fy = (int)sy(p->flashY);
                fill_circle(fx, fy, r, 255, 232, 80, a);
                SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(g_renderer, 255, 236, 110, a);
                SDL_RenderDrawLine(g_renderer, fx - r * 2, fy, fx + r * 2, fy);
                SDL_RenderDrawLine(g_renderer, fx, fy - r * 2, fx, fy + r * 2);
                SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
            }
        }
    }

    
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g_game.bullets[i];
        if (!b->active) continue;
        int frame = (b->hitT > 0) ? 1 : 0;
        render_sprite(&g_pgfx[b->owner].bullet[frame], b->x, b->y,
                      b->vx < 0, 1.0f, 255);
    }

    
    if (g_game.state == GS_GAMEOVER)
        render_gameover();
}






static void apply_curse(Player *attacker, int pi)
{
    attacker->curseT = TOBI_CURSE_DUR;
    attacker->vx = 0;                        
    audio_play(SFX_HURT, pi == 0 ? 1.0f : 0.85f);
}






static void hurt(Player *victim, const Player *attacker, int dmg)
{
    if (g_game.state == GS_SLOWMO) return;   
    if (g_game.keyWinT > 0) return;          
    if (victim->hurtT > 0) return;       
    if (victim->landInvT > 0) return;    
    victim->hurtT = HURT_INVULN;
    victim->stunT = HURT_STUN;           
    victim->knocked = 1;                 
    victim->dmgShow = dmg;               
    victim->dmgShowT = DMG_SHOW_TIME;
    victim->hp -= dmg;
    victim->elnChargeT = 0;              
    victim->y += 1.0f;
    victim->vy = 5.0f;
    victim->vx = (victim->x < attacker->x) ? -5.0f : 5.0f;
    audio_play(SFX_HURT, 1.0f);

    if (victim->hp < 0) victim->hp = 0;
    if (victim->hp == 0 && g_game.state == GS_PLAYING) {
        g_game.state = GS_SLOWMO;        
        g_game.slowT = KO_SLOWMO_TIME;
        g_game.winner = (victim == &g_game.p1) ? 2 : 1;
        g_game.winBy = 0;                
        input_clear_queue();             
        
    }
}



static void lxh_weapon_roll(Player *p)
{
    int r = rand() % 100;                             
    if (r < LXH_WPN_SWORD_PCT) {                      
        p->weapon = WPN_SWORD;
    } else if (r < LXH_WPN_SWORD_PCT + LXH_WPN_GUN_PCT) {   
        p->weapon = WPN_GUN;
    } else if (r < LXH_WPN_SWORD_PCT + LXH_WPN_GUN_PCT + LXH_WPN_SPEAR_PCT) { 
        p->weapon = WPN_SPEAR;
    } else {                                          
        p->weapon = WPN_AXE;
    }
    p->weaponTime = WEAPON_TIME;                      
}


static void item_rand_pos(Item *it)
{
    int surf = rand() % (PLATFORM_COUNT + 1);   
    if (surf == 0) {
        it->x = (float)(rand() % 461 - 230);    
        it->y = GROUND_Y;
    } else {
        const Platform *pl = &PLATFORMS[surf - 1];
        
        float span = (pl->x2 - 8.0f) - (pl->x1 + 8.0f);
        it->x = pl->x1 + 8.0f + (float)(rand() % ((int)span + 1));
        it->y = pl->top;                        
    }
}



static void respawn_item(Item *it)
{
    item_rand_pos(it);
    int r = rand() % 100;
    if (r < ITEM_HP_PCT)
        it->type = ITEM_HP;                     
    else if (r < ITEM_HP_PCT + ITEM_GUN_PCT)
        it->type = ITEM_GUN;                    
    else if (r < ITEM_HP_PCT + ITEM_GUN_PCT + ITEM_SPEAR_PCT)
        it->type = ITEM_SPEAR;                  
    else
        it->type = ITEM_AXE;                    
    it->delay = (float)(ITEM_DELAY_MIN + rand() % ITEM_DELAY_SPAN);  
    it->spawnT = 0.0f;                          
    it->animT = 0.0f;                           
}


static void respawn_key(Item *it)
{
    item_rand_pos(it);
    it->type = ITEM_KEY;
    it->delay = KEY_DELAY;                      
    it->spawnT = 0.0f;                          
    it->animT = 0.0f;                           
}


static void pick_item(Item *it, Player *p, int pi)
{
    if (it->type == ITEM_HP) {
        p->hp += ITEM_HP_HEAL;               
        p->charmT = CHARM_DUR;               
    } else {
        p->weapon = it->type;                
        p->weaponTime = WEAPON_TIME;         
    }
    audio_play(SFX_PICK, pi == 0 ? 1.0f : 0.85f);
    respawn_item(it);
}





static void pick_key(Player *p, int pi)
{
    p->keys++;
    p->exclaimT = EXCLAIM_DUR;              
    audio_play(SFX_PICK, pi == 0 ? 1.0f : 0.85f);
    audio_play(SFX_ALERT, pi == 0 ? 1.0f : 0.85f);  
    if (p->keys >= KEY_WIN_COUNT && g_game.state == GS_PLAYING && g_game.keyWinT <= 0) {
        g_game.winner = pi + 1;
        g_game.winBy = 1;                    
        g_game.keyWinT = EXCLAIM_DUR;        
        input_clear_queue();                 
    }
    respawn_key(&g_game.key);
}


static int rect_overlap(float ax1, float ay1, float ax2, float ay2,
                        float bx1, float by1, float bx2, float by2)
{
    return ax1 < bx2 && ax2 > bx1 && ay1 < by2 && ay2 > by1;
}


static void spawn_bullet(Player *p, int pi)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g_game.bullets[i];
        if (!b->active) {
            b->active = 1;
            b->owner = pi;
            b->x = p->x;                    
            b->y = p->y;
            b->vx = p->facing * 7.0f;       
            b->hitT = 0;
            return;
        }
    }
}


static void update_player(Player *p, Player *other, int pi)
{
    SDL_Scancode left, right, jump, jump2, atk;
    float pitch = (pi == 0) ? 1.0f : 0.85f;
    if (pi == 0) {
        left = SDL_SCANCODE_A;  right = SDL_SCANCODE_D;
        jump = SDL_SCANCODE_W;  jump2 = SDL_SCANCODE_X;
        atk  = SDL_SCANCODE_S;
    } else {
        left = SDL_SCANCODE_LEFT;  right = SDL_SCANCODE_RIGHT;
        jump = SDL_SCANCODE_UP;    jump2 = SDL_SCANCODE_SPACE;
        atk  = SDL_SCANCODE_DOWN;
    }

    





    int kunaiKey, skillKey;
    int rdwKeyA = 0, rdwKeyB = 0;      
    if (p->hasRDW) {
        rdwKeyA = (pi == 0) ? g_keyG : g_key1;
        rdwKeyB = (pi == 0) ? g_keyH : g_key2;
    }
    if (pi == 0) {
        kunaiKey = (p->hasTobi || p->hasDIO || p->hasELN || p->hasRDW) ? 0 : g_keyG;
        skillKey = (p->hasTobi || p->hasDIO) ? g_keyG
                 : (p->hasRDW) ? 0 : g_keyH;
    } else {
        kunaiKey = (p->hasTobi || p->hasDIO || p->hasELN || p->hasRDW) ? 0 : g_key1;
        skillKey = (p->hasTobi || p->hasDIO) ? g_key1
                 : (p->hasRDW) ? 0
                 : ((p->hasFTG || p->hasELN) ? g_key2 : g_key1);
    }
    if (p->curseT > 0 || p->frozenT > 0) {   
        kunaiKey = 0;
        skillKey = 0;
        rdwKeyA = 0;
        rdwKeyB = 0;
    }

    


    if (p->hasLXH) {
        if (p->lxhCd > 0) p->lxhCd -= FRAME_DT;   
        if (p->lxhT > 0)  p->lxhT  -= FRAME_DT;   
        if (p->lxhMid) {
            p->lxhHideT -= FRAME_DT;
            if (p->lxhHideT <= 0) {
                p->lxhMid = 0;
                p->x = p->lxhToX;                 
                p->y = p->lxhToY;
                p->vx = 0;
            }
            return;                               
        }
    }

    



    if (p->hasTobi) {
        if (p->tobiCd > 0) p->tobiCd -= FRAME_DT;
        if (p->tobiT > 0)  p->tobiT  -= FRAME_DT;
    }
    if (p->hasDIO) {
        if (p->dioCd > 0) p->dioCd -= FRAME_DT;   
        





        if (!g_slowmo) {
            p->dioRegenT += FRAME_DT;
            while (p->dioRegenT >= DIO_REGEN) {
                p->dioRegenT -= DIO_REGEN;
                if (p->hp < MAX_HP) p->hp += 1;
            }
        }
    }
    if (p->slowT > 0) p->slowT -= FRAME_DT;   
    if (p->curseT > 0) {
        p->curseT -= FRAME_DT;                 
    }
    if (p->hasRDW) {
        if (p->rdwCd > 0) p->rdwCd -= FRAME_DT;             
        if (p->rdwCastT > 0) p->rdwCastT -= FRAME_DT;       
        for (int i = 0; i < RDW_ORB_MAX; i++) {
            RdwOrb *o = &p->rdwOrbs[i];
            if (!o->active) continue;
            o->t -= FRAME_DT;                                
            if (o->t <= 0) o->active = 0;                    
        }
        if (p->rdwIceT > 0) p->rdwIceT -= FRAME_DT;          
    }
    if (p->rdwSlowT > 0) p->rdwSlowT -= FRAME_DT;  
    if (p->frozenT > 0)  p->frozenT  -= FRAME_DT;  
    if (p->hurtT > 0)    p->hurtT    -= FRAME_DT;  
    if (p->stunT > 0)    p->stunT    -= FRAME_DT;  
    if (p->landInvT > 0) p->landInvT -= FRAME_DT;  
    if (p->dmgShowT > 0) p->dmgShowT -= FRAME_DT;  
    if (p->lxhStunT > 0) p->lxhStunT -= FRAME_DT;  
    if (p->lxhSlashT > 0) p->lxhSlashT -= FRAME_DT; 
    if (p->ftgSlashT > 0) p->ftgSlashT -= FRAME_DT; 
    if (p->charmT > 0)   p->charmT   -= FRAME_DT;  
    if (p->exclaimT > 0) p->exclaimT -= FRAME_DT;  

    



    if (p->slowT > 0 || p->frozenT > 0 || p->lxhStunT > 0) {
        {
            float surf = (p->vy > 0) ? GROUND_Y : surface_below(p->x, p->y);
            if (p->y > surf) p->y += p->vy;
            if (p->vy > -20.0f) p->vy -= 1.0f;
            if (p->vy < 0 && p->y <= surf) {
                p->y = surf;
                p->jumpLock = 0;
                p->airJumped = 0;      
            }
        }
        p->vx = 0;                 
        p->swingStep = 0;
        p->swingNew = 0;
        p->bodyFrame = 0;
        p->bodyAnimT = 0;
        return;
    }

    



    if (p->stunT > 0) {
        if (p->hasRDW && p->rdwCastT > 0) {
            p->x = p->rdwCastX;            
            p->y = p->rdwCastPY;
            p->vx = 0;
            p->vy = 0;
        } else {
            float surf = (p->vy > 0) ? GROUND_Y : surface_below(p->x, p->y);
            if (p->y > surf) p->y += p->vy;
            if (p->vy > -20.0f) p->vy -= 1.0f;
            if (p->vy < 0 && p->y <= surf) {
                p->y = surf;               
                p->jumpLock = 0;
                p->airJumped = 0;
                p->stunT = 0;
                p->landInvT = LAND_INVULN; 
                p->knocked = 0;
            }
            p->x += p->vx;                 
            if (p->x > 231.0f) { p->x = 231.0f; p->vx = -p->vx; }
            if (p->x < -231.0f) { p->x = -231.0f; p->vx = -p->vx; }
            p->vx *= 0.9f;                 
        }
        p->swingStep = 0;
        p->swingNew = 0;
        p->bodyFrame = 0;
        p->bodyAnimT = 0;
        return;
    }

    





    {
        int chargeEdge = (pi == 0) ? g_keyG : g_key1;      
        int scHold = (pi == 0) ? SDL_SCANCODE_G : SDL_SCANCODE_1;
        int held = !g_slowmo && (g_keys[scHold] || (pi == 1 ? g_keys[SDL_SCANCODE_KP_1] : 0));  
        if (p->hasELN && p->curseT <= 0) {                 
            if (p->elnChargeT > 0) {
                if (held) {
                    p->elnChargeT += FRAME_DT;
                    if (p->elnChargeT >= ELN_CHARGE_TIME) {
                        p->elnChargeT = 0;                 
                        if (p->elnMarks < ELN_MARK_MAX) {
                            p->elnMarks++;
                            audio_play(SFX_PICK, pitch);   
                        }
                    }
                } else {
                    p->elnChargeT = 0;                     
                }
            } else if (chargeEdge && p->elnMarks < ELN_MARK_MAX) {
                p->elnChargeT = 0.001f;                    
                p->vx = 0;                                 
                p->swingStep = 0;                          
                p->swingNew = 0;
            }
        } else if (p->hasELN && p->elnChargeT > 0) {
            p->elnChargeT = 0;                             
        }
        if (p->hasELN) {
            

            if (p->elnBluntT > 0) {
                p->elnBluntT -= FRAME_DT;
                if (p->elnBluntT <= ELN_BLUNT_TIME - ELN_BLUNT_FIST_DELAY &&
                    p->elnFistT <= 0 && !p->elnFistHit && p->elnBoomT <= 0) {
                    p->elnFistT = ELN_FIST_TIME;       
                    p->elnFistHit = 0;
                }
            }
            if (p->elnFistT > 0) {
                p->elnFistT -= FRAME_DT;
                if (p->elnFistT <= 0 && !p->elnFistHit) {
                    p->elnFistHit = 1;                     
                    p->elnBoomT = ELN_BOOM_TIME;           
                    if (fabsf(other->x - p->elnFistX) <= ELN_FIST_HIT_RANGE)
                        hurt(other, p, ELN_FIST_DMG);      
                    else
                        audio_play(SFX_HIT, pitch);        
                }
            } else {
                p->elnFistHit = 0;
            }
            if (p->elnBoomT > 0) p->elnBoomT -= FRAME_DT;
        }
    }
    int charging = (p->hasELN && p->elnChargeT > 0)
                || (p->hasRDW && p->rdwCastT > 0);  

    




    if (!charging && !g_slowmo) {           
        float spd = (1.0f + ELN_MARK_SPEED * p->elnMarks)
                  * (p->rdwSlowT > 0 ? (1.0f - RDW_SLOW_PCT) : 1.0f);
        if (g_keys[left])  { p->facing = -1; p->vx -= 0.65f * spd; }
        if (g_keys[right]) { p->facing = 1;  p->vx += 0.65f * spd; }
    }
    p->vx *= 0.9f;
    p->x += p->vx;
    if (p->x > 231.0f) { p->x = 231.0f; p->vx = -p->vx; }
    if (p->x < -231.0f) { p->x = -231.0f; p->vx = -p->vx; }

    


    {
        float surf = (p->vy > 0) ? GROUND_Y : surface_below(p->x, p->y);
        if (p->y > surf) p->y += p->vy;
        if (p->vy > -20.0f) p->vy -= 1.0f;
        if (p->vy < 0 && p->y <= surf) {
            p->y = surf;
            p->jumpLock = 0;     
            p->airJumped = 0;    
            if (p->knocked) {    
                p->knocked = 0;
                p->landInvT = LAND_INVULN;
            }
        }
    }

    


    if (p->hasRDW && p->rdwCastT > 0) {
        p->x = p->rdwCastX;
        p->y = p->rdwCastPY;
        p->vx = 0;
        p->vy = 0;
    }

    
    
    if (!charging && !g_slowmo && g_keys[jump] && !p->jumpLock) {   
        p->jumpLock = 1;
        p->y += 1.0f;
        p->vy = 11.0f;
        p->vx *= 1.5f;
        audio_play(SFX_JUMP, pitch);
    }
    

    if (!charging && !g_slowmo && key_pressed(jump2)) {             
        int grounded = (p->y <= surface_below(p->x, p->y) + 0.5f);
        if (grounded || !p->airJumped) {
            p->y += 1.0f;
            p->vy = 11.0f;
            p->vx *= 1.5f;
            if (!grounded) p->airJumped = 1;   
            audio_play(SFX_JUMP, pitch);
        }
    }

    
    if (fabsf(p->vx) > 0.5f) {
        p->bodyAnimT += FRAME_DT;
        if (p->bodyAnimT >= 0.1f) {
            p->bodyAnimT -= 0.1f;
            p->bodyFrame = (p->bodyFrame + 1) % 4;
        }
    } else {
        p->bodyFrame = 0;
        p->bodyAnimT = 0;
    }

    

    if (!charging && !g_slowmo && key_pressed(atk) && p->swingStep != 1) {   
        p->swingStep = 1;
        p->swingNew = 1;                      
        p->atkHit = 0;
        if (p->weapon == WPN_GUN) {
            spawn_bullet(p, pi);              
            audio_play(SFX_SHOOT, pitch);
        } else {
            audio_play(SFX_HIT, pitch);       
        }
    }

    
    if (p->swingStep > 0 && !p->swingNew) {
        p->swingStep++;
        if (p->swingStep > SWING_STEPS) p->swingStep = 0;
    }
    p->swingNew = 0;

    

    if (p->swingStep >= 4 && p->swingStep <= 6 && !p->atkHit && p->weapon != WPN_GUN) {
        float reach = (p->weapon == WPN_SPEAR) ? 20.0f : 16.0f;
        float ax1 = p->x + (p->facing > 0 ? 0.0f : -reach);
        float ax2 = ax1 + reach;
        if (rect_overlap(ax1, p->y - 11.0f, ax2, p->y + 11.0f,
                         other->x - 8.0f, other->y - 12.0f,
                         other->x + 8.0f, other->y + 12.0f)) {
            p->atkHit = 1;
            

            if (p->hasFTG && p->glowT > 0) {
                hurt(other, p, FTG_SLASH_DMG);
                other->ftgSlashT = FTG_SLASH_DUR;
                other->ftgSlashDir = p->facing;
                p->glowT = 0.0f;
            } else if (other->hasTobi && other->tobiT > 0) {
                apply_curse(p, pi);           
            } else {
                hurt(other, p, p->weapon);    
            }
        }
    }

    
    if (p->weapon > WPN_SWORD) {
        p->weaponTime -= FRAME_DT;
        if (p->weaponTime <= 0) {
            p->weapon = WPN_SWORD;
            p->weaponTime = 0;
        }
    }

    



    if (p->hasFTG) {
        if (p->ftgCd > 0) p->ftgCd -= FRAME_DT;
        if (p->flashT > 0) p->flashT -= FRAME_DT;
        if (p->glowT > 0) p->glowT -= FRAME_DT;
        if (kunaiKey) {                  
            p->kunaiOn = 1;
            p->kunaiX = p->x;
            p->kunaiY = surface_below(p->x, p->y);   
            audio_play(SFX_PICK, pitch);
        }
        if (skillKey && p->kunaiOn && p->ftgCd <= 0) {
            p->flashT = FTG_FLASH_DUR;   
            p->flashX = p->x;
            p->flashY = p->y;
            p->x = p->kunaiX;            
            p->y = p->kunaiY;            
            p->vx = 0;
            p->vy = 0;
            p->kunaiOn = 0;              
            p->ftgCd = 8.0f;             
            audio_play(SFX_JUMP, 1.5f);
            

            p->glowT = (fabsf(other->x - p->x) <= FTG_GLOW_DIST)
                       ? FTG_GLOW_TIME : 0.0f;
        }
    }

    









    if (p->hasLXH && skillKey && p->lxhCd <= 0) {
        int dir = (p->facing >= 0) ? 1 : -1;
        float toX = p->x + dir * LXH_DIST;
        if (toX >  LXH_EDGE) toX =  LXH_EDGE;    
        if (toX < -LXH_EDGE) toX = -LXH_EDGE;
        
        float lo = (p->x < toX) ? p->x : toX;
        float hi = (p->x > toX) ? p->x : toX;
        if (rect_overlap(lo, p->y - 12.0f, hi, p->y + 12.0f,
                         other->x - 8.0f, other->y - 12.0f,
                         other->x + 8.0f, other->y + 12.0f)) {
            if (other->hasTobi && other->tobiT > 0)
                apply_curse(p, pi);               
            else {
                hurt(other, p, LXH_SLASH_DMG);    
                other->lxhStunT = LXH_SLASH_STUN; 
            }
            
            other->lxhSlashT = LXH_SLASH_DUR;
            other->lxhSlashDir = dir;
        }
        lxh_weapon_roll(p);                       
        p->lxhFromX = p->x;  p->lxhFromY = p->y;
        p->lxhToX = toX;     p->lxhToY = p->y;   
        p->lxhDir = dir;
        p->lxhT = LXH_FACE_TIME;                 
        p->lxhHideT = LXH_HIDE_TIME;             
        p->lxhMid = 1;
        p->lxhCd = LXH_CD;                       
        audio_play(SFX_JUMP, 1.5f);
    }

    



    if (p->hasTobi && skillKey && p->tobiCd <= 0) {
        p->tobiT = TOBI_TIME;
        p->tobiCd = TOBI_CD;
        audio_play(SFX_JUMP, 1.5f);
    }

    



    if (p->hasDIO && skillKey && p->dioCd <= 0) {
        other->slowT = DIO_TIME;
        p->dioCd = DIO_CD;
        audio_play(SFX_JUMP, 1.5f);
    }

    







    if (p->hasELN && skillKey && !charging && p->elnMarks >= 2) {
        float lo, hi;
        if (p->facing >= 0) { lo = p->x; hi = p->x + ELN_SEARCH_RANGE; }
        else                { lo = p->x - ELN_SEARCH_RANGE; hi = p->x; }
        if (other->x >= lo && other->x <= hi) {
            p->elnMarks -= 2;
            p->elnBluntT = ELN_BLUNT_TIME;           
            p->elnBluntX = other->x;
            p->elnBluntY = other->y;
            p->elnFistT = 0;                         
            p->elnFistX = other->x;
            p->elnFistY = other->y;                  
            p->elnFistHit = 0;
            p->elnBoomT = 0;                         
            p->elnBoomX = other->x;
            p->elnBoomY = surface_below(other->x, other->y);   
            audio_play(SFX_JUMP, 1.5f);              
        }
    }

    






    if (p->hasRDW && p->rdwCd <= 0 && (rdwKeyA || rdwKeyB)) {
        float footY = (p->y - surface_below(p->x, p->y)) < 2.0f
                      ? surface_below(p->x, p->y) : (p->y - 7.0f);  
        p->rdwCd = RDW_CD;                        
        p->rdwCastT = RDW_CAST_LOCK;              
        p->rdwCastX = p->x;
        p->rdwCastY = footY;                      
        p->rdwCastPY = p->y;                      
        if (rdwKeyA) {
            
            for (int i = 0; i < RDW_ORB_MAX; i++) {
                if (!p->rdwOrbs[i].active) {
                    float ox = p->x + p->facing * RDW_ORB_OFF;
                    if (ox > 231.0f) ox = 231.0f;   
                    if (ox < -231.0f) ox = -231.0f;
                    p->rdwOrbs[i].active = 1;
                    p->rdwOrbs[i].x = ox;
                    p->rdwOrbs[i].y = footY + RDW_ORB_FLOAT;  
                    p->rdwOrbs[i].t = RDW_ORB_TIME;
                    audio_play(SFX_SHOOT, pitch);   
                    break;
                }
            }
        } else {
            
            p->rdwIceT = RDW_ICE_TIME;
            p->rdwIceDir = p->facing;
            p->rdwIceX = (p->facing >= 0) ? p->x + RDW_ICE_START
                                          : p->x - RDW_ICE_START - RDW_ICE_LEN;
            p->rdwIceY = footY;
            audio_play(SFX_JUMP, 1.3f);            
        }
    }

    





    if (p->hasRDW) {
        for (int i = 0; i < RDW_ORB_MAX; i++) {
            RdwOrb *o = &p->rdwOrbs[i];
            if (!o->active) continue;
            if (rect_overlap(o->x - RDW_ORB_HIT_R, o->y - RDW_ORB_HIT_H,
                             o->x + RDW_ORB_HIT_R, o->y + RDW_ORB_HIT_H,
                             other->x - 8.0f, other->y - 12.0f,
                             other->x + 8.0f, other->y + 12.0f)) {
                o->active = 0;                      
                if (other->hasTobi && other->tobiT > 0)
                    apply_curse(p, pi);             
                else {
                    hurt(other, p, RDW_ORB_DMG);    
                    other->rdwSlowT = RDW_SLOW_TIME; 
                }
                audio_play(SFX_HIT, pitch);         
            }
        }
        if (p->rdwIceT > 0 && other->frozenT <= 0) {
            


            if (rect_overlap(p->rdwIceX, p->rdwIceY,
                             p->rdwIceX + RDW_ICE_HIT_LEN,
                             p->rdwIceY + RDW_ICE_H,
                             other->x - 8.0f, other->y - 12.0f,
                             other->x + 8.0f, other->y + 12.0f)) {
                if (other->hasTobi && other->tobiT > 0)
                    apply_curse(p, pi);             
                else {
                    hurt(other, p, RDW_ICE_DMG);    
                    other->frozenT = RDW_FROZEN_TIME; 
                }
                audio_play(SFX_HIT, pitch);
            }
        }
    }
}


static void update_bullets(void)
{
    Player *targets[2] = {&g_game.p1, &g_game.p2};
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g_game.bullets[i];
        if (!b->active) continue;
        if (b->hitT > 0) {                     
            b->hitT -= FRAME_DT;
            if (b->hitT <= 0) b->active = 0;
            continue;
        }
        b->x += b->vx;
        
        if (b->x > 245.0f || b->x < -245.0f) {
            b->active = 0;
            continue;
        }
        
        Player *other = targets[1 - b->owner];
        if (rect_overlap(b->x - 3, b->y - 3, b->x + 3, b->y + 3,
                         other->x - 8, other->y - 12,
                         other->x + 8, other->y + 12)) {
            b->hitT = 0.1f;
            b->vx = 0;
            
            if (other->hasTobi && other->tobiT > 0)
                apply_curse(targets[b->owner], b->owner);
            else
                hurt(other, targets[b->owner], 1); 
        }
    }
}



static void update_item(void)
{
    Item *it = &g_game.item;
    if (it->delay > 0) {
        it->delay -= FRAME_DT;                 
        return;
    }
    if (it->spawnT < ITEM_POP_TIME)
        it->spawnT += FRAME_DT;                
    
    it->animT += FRAME_DT;
    if (it->animT >= HP_HEART_DUR)
        it->animT -= HP_HEART_DUR;

    

    Player *players[2] = {&g_game.p1, &g_game.p2};
    if (!g_slowmo) {
        for (int pi = 0; pi < 2; pi++) {
            Player *p = players[pi];
            if (p->stunT > 0 || p->slowT > 0 || p->frozenT > 0 || p->lxhStunT > 0)
                continue;
            if (rect_overlap(it->x - 7, it->y - 7, it->x + 7, it->y + 7,
                             p->x - 8, p->y - 12, p->x + 8, p->y + 12)) {
                pick_item(it, p, pi);
                break;
            }
        }
    }
}



static void update_key(void)
{
    Item *it = &g_game.key;
    if (it->delay > 0) {
        it->delay -= FRAME_DT;                 
        return;
    }
    if (it->spawnT < ITEM_POP_TIME)
        it->spawnT += FRAME_DT;                
    
    it->animT += FRAME_DT;
    if (it->animT >= KEY_GLINT_DUR)
        it->animT -= KEY_GLINT_DUR;

    

    Player *players[2] = {&g_game.p1, &g_game.p2};
    if (!g_slowmo) {
        for (int pi = 0; pi < 2; pi++) {
            Player *p = players[pi];
            if (p->stunT > 0 || p->slowT > 0 || p->frozenT > 0 || p->lxhStunT > 0)
                continue;
            if (rect_overlap(it->x - 7, it->y - 7, it->x + 7, it->y + 7,
                             p->x - 8, p->y - 12, p->x + 8, p->y + 12)) {
                pick_key(p, pi);
                break;
            }
        }
    }
}



static void start_select(void);
static void start_title(void);
static void start_round(void);

static void update_select(void)
{
    for (int pi = 0; pi < 2; pi++) {
        if (g_game.selConfirmed[pi]) continue;   

        SDL_Scancode left, right, confirm;
        float pitch = (pi == 0) ? 1.0f : 0.85f;
        if (pi == 0) {
            left = SDL_SCANCODE_A;  right = SDL_SCANCODE_D;  confirm = SDL_SCANCODE_S;
        } else {
            left = SDL_SCANCODE_LEFT;  right = SDL_SCANCODE_RIGHT;  confirm = SDL_SCANCODE_DOWN;
        }

        


        int dir = 0, fresh = 0;
        if (key_pressed(left))            { dir = -1; fresh = 1; }
        else if (key_pressed(right))      { dir =  1; fresh = 1; }
        else if (g_keys[left] && !g_keys[right])  dir = -1;
        else if (g_keys[right] && !g_keys[left])  dir =  1;

        if (dir == 0) {
            g_game.selNavT[pi] = 0;              
        } else if (fresh) {
            g_game.selNavT[pi] = SEL_REPEAT;     
            g_game.selCursor[pi] = (g_game.selCursor[pi] + dir + SEL_COUNT) % SEL_COUNT;
        } else {
            g_game.selNavT[pi] -= FRAME_DT;
            if (g_game.selNavT[pi] <= 0) {
                g_game.selNavT[pi] = SEL_REPEAT;
                g_game.selCursor[pi] = (g_game.selCursor[pi] + dir + SEL_COUNT) % SEL_COUNT;
            }
        }

        
        if (key_pressed(confirm)) {
            g_game.selChoice[pi] = g_game.selCursor[pi];
            g_game.selConfirmed[pi] = 1;
            audio_play(SFX_PICK, pitch);
        }
    }
    if (g_game.selConfirmed[0] && g_game.selConfirmed[1])
        start_round();   
}





static void update_title(void)
{
    
    if (g_game.titleT < TITLE_FADE_TIME + TITLE_HINT_FADE)
        g_game.titleT += FRAME_DT;

    if (key_pressed(SDL_SCANCODE_A)) {
        if (g_game.titleCursor != 0) { g_game.titleCursor = 0; audio_play(SFX_COUNT, 1.0f); }
    } else if (key_pressed(SDL_SCANCODE_D)) {
        if (g_game.titleCursor != 1) { g_game.titleCursor = 1; audio_play(SFX_COUNT, 1.0f); }
    }

    if (key_pressed(SDL_SCANCODE_S)) {
        audio_play(SFX_PICK, 1.0f);
        if (g_game.titleCursor == 0)
            start_select();          
        else {
            g_game.state = GS_RULES; 
            g_game.rulePage = 0;     
            input_clear_queue();     
        }
    }
}


static void update(void)
{
    

    if (g_game.state != GS_SELECT && key_pressed(SDL_SCANCODE_R) &&
        !(g_game.state == GS_GAMEOVER && g_game.overAdv == 0)) {
        start_select();
        return;
    }

    if (g_game.state == GS_SELECT) {
        if (key_pressed(SDL_SCANCODE_R)) {   
            start_title();
            return;
        }
        key_pressed(SDL_SCANCODE_G);   
        key_pressed(SDL_SCANCODE_H);
        key_pressed(SDL_SCANCODE_1);
        key_pressed(SDL_SCANCODE_2);
        key_pressed(SDL_SCANCODE_KP_1);
        key_pressed(SDL_SCANCODE_KP_2);
        update_select();
        return;
    }
    if (g_game.state == GS_TITLE) {
        

        key_pressed(SDL_SCANCODE_G); key_pressed(SDL_SCANCODE_H);
        key_pressed(SDL_SCANCODE_1); key_pressed(SDL_SCANCODE_2);
        key_pressed(SDL_SCANCODE_KP_1); key_pressed(SDL_SCANCODE_KP_2);
        key_pressed(SDL_SCANCODE_X); key_pressed(SDL_SCANCODE_SPACE);
        key_pressed(SDL_SCANCODE_DOWN);
        key_pressed(SDL_SCANCODE_LEFT); key_pressed(SDL_SCANCODE_RIGHT);
        update_title();
        return;
    }
    if (g_game.state == GS_RULES) {
        

        if (key_pressed(SDL_SCANCODE_S)) {
            audio_play(SFX_PICK, 1.0f);
            start_title();
            return;
        }
        if (key_pressed(SDL_SCANCODE_A)) {
            if (g_game.rulePage > 0) { g_game.rulePage--; audio_play(SFX_COUNT, 1.0f); }
        }
        if (key_pressed(SDL_SCANCODE_D)) {
            if (g_game.rulePage < RULE_PAGE_MAX - 1) {
                g_game.rulePage++; audio_play(SFX_COUNT, 1.0f);
            }
        }
        key_pressed(SDL_SCANCODE_G); key_pressed(SDL_SCANCODE_H);
        key_pressed(SDL_SCANCODE_1); key_pressed(SDL_SCANCODE_2);
        key_pressed(SDL_SCANCODE_KP_1); key_pressed(SDL_SCANCODE_KP_2);
        key_pressed(SDL_SCANCODE_X); key_pressed(SDL_SCANCODE_SPACE);
        key_pressed(SDL_SCANCODE_DOWN);
        return;
    }
    if (g_game.state == GS_READY) {
        g_game.cdFrame++;                        
        
        if (g_game.cdFrame == CD_SFX_FRAME_3)
            audio_play(SFX_COUNT, 0.8f);          
        else if (g_game.cdFrame == CD_SFX_FRAME_2)
            audio_play(SFX_COUNT, 1.0f);          
        else if (g_game.cdFrame == CD_SFX_FRAME_1)
            audio_play(SFX_COUNT, 1.25f);         
        else if (g_game.cdFrame == CD_SFX_FRAME_GO)
            audio_play(SFX_GO, 1.0f);             
        if (g_game.cdFrame >= CD_FX_FRAMES) {    
            g_game.state = GS_SPAWN;
            g_game.spawnFrame = 0;               
            input_clear_queue();                 
        }
        return;
    }
    if (g_game.state == GS_SPAWN) {
        g_game.spawnFrame++;                     
        if (g_game.spawnFrame >= SPAWN_FX_END) { 
            g_game.state = GS_PLAYING;
            g_game.roundT = ROUND_TIME;          
            input_clear_queue();                 
        }
        return;
    }
    if (g_game.state == GS_GAMEOVER) {
        if (g_game.overAdv == 0) {
            


            if (g_game.irisFrame < IRIS_FRAMES) {
                g_game.irisFrame++;
                if (g_game.irisFrame >= IRIS_FRAMES) g_game.overAdv = 1;
            }
            if (key_pressed(SDL_SCANCODE_SPACE)) {
                g_game.overAdv = 1;
                input_clear_queue();
            }
        }
        return;   
    }
    



    if (g_game.state == GS_SLOWMO) {
        g_game.slowT -= FRAME_DT;
        if (g_game.slowT <= 0) {
            g_game.state = GS_GAMEOVER;
            g_game.overT = 0;
            g_game.overAdv = 0;
            g_game.irisFrame = 0;
            audio_play(SFX_WIN, 1.0f);
            input_clear_queue();
            return;
        }
        g_slowmo = 1;                       
        g_keyG = g_keyH = g_key1 = g_key2 = 0;
        input_clear_queue();                
        update_player(&g_game.p1, &g_game.p2, 0);
        update_player(&g_game.p2, &g_game.p1, 1);
        update_bullets();
        update_item();
        update_key();
        g_slowmo = 0;
        return;
    }
    
    if (g_game.state == GS_PLAYING) {
        

        if (g_game.keyWinT > 0) {
            g_game.keyWinT -= FRAME_DT;
            if (g_game.keyWinT <= 0) {
                g_game.state = GS_GAMEOVER;
                g_game.overT = 0;
                g_game.overAdv = 0;
                g_game.irisFrame = 0;
                audio_play(SFX_WIN, 1.0f);
                input_clear_queue();
            }
            g_slowmo = 1;                        
        } else {
            g_game.roundT -= FRAME_DT;
            if (g_game.roundT <= 0) {
                if (g_game.p1.hp == g_game.p2.hp) {
                    g_game.roundT = ROUND_OVERTIME;          
                } else {
                    g_game.winner = (g_game.p1.hp > g_game.p2.hp) ? 1 : 2;
                    g_game.state = GS_GAMEOVER;
                    g_game.overT = 0;
                    g_game.overAdv = 0;
                    g_game.irisFrame = 0;
                    g_game.winBy = 2;                        
                    audio_play(SFX_WIN, 1.0f);
                    input_clear_queue();
                }
            }
        }
    }
    


    g_keyG = (g_game.keyWinT > 0) ? 0 : key_pressed(SDL_SCANCODE_G);
    g_keyH = (g_game.keyWinT > 0) ? 0 : key_pressed(SDL_SCANCODE_H);
    g_key1 = (g_game.keyWinT > 0) ? 0 : key_pressed(SDL_SCANCODE_1) | key_pressed(SDL_SCANCODE_KP_1);
    g_key2 = (g_game.keyWinT > 0) ? 0 : key_pressed(SDL_SCANCODE_2) | key_pressed(SDL_SCANCODE_KP_2);
    update_player(&g_game.p1, &g_game.p2, 0);
    update_player(&g_game.p2, &g_game.p1, 1);
    update_bullets();
    update_item();
    update_key();
    g_slowmo = 0;
}


static void reset_game(void)
{
    memset(&g_game, 0, sizeof(g_game));
    g_game.p1.x = -220.0f;  g_game.p1.y = GROUND_Y;  g_game.p1.vy = -20.0f;
    g_game.p1.facing = 1;   g_game.p1.hp = MAX_HP;   g_game.p1.weapon = WPN_SWORD;
    g_game.p2.x = 220.0f;   g_game.p2.y = GROUND_Y;  g_game.p2.vy = -20.0f;
    g_game.p2.facing = -1;  g_game.p2.hp = MAX_HP;   g_game.p2.weapon = WPN_SWORD;
    g_game.state = GS_PLAYING;
    g_game.roundT = ROUND_TIME;   
    respawn_item(&g_game.item);
    respawn_key(&g_game.key);
}


static void start_title(void)
{
    memset(&g_game, 0, sizeof(g_game));   
    g_game.state = GS_TITLE;
    input_clear_queue();                  
}


static void start_select(void)
{
    memset(&g_game, 0, sizeof(g_game));   
    g_game.state = GS_SELECT;
    input_clear_queue();                  
    
}


static void start_round(void)
{
    
    int c0 = g_game.selChoice[0];
    int c1 = g_game.selChoice[1];

    reset_game();               
    g_game.selChoice[0] = c0;   
    g_game.selChoice[1] = c1;
    






    g_game.p1.hasFTG = (c0 == 0);
    g_game.p2.hasFTG = (c1 == 0);
    g_game.p1.hasLXH = (c0 == 1);
    g_game.p2.hasLXH = (c1 == 1);
    g_game.p1.hasTobi = (c0 == 2);
    g_game.p2.hasTobi = (c1 == 2);
    g_game.p1.hasDIO = (c0 == 3);
    g_game.p2.hasDIO = (c1 == 3);
    g_game.p1.hasELN = (c0 == 4);
    g_game.p2.hasELN = (c1 == 4);
    g_game.p1.hasRDW = (c0 == 5);
    g_game.p2.hasRDW = (c1 == 5);
    

    g_game.selConfirmed[0] = 1;
    g_game.selConfirmed[1] = 1;
    g_game.state = GS_READY;
    g_game.cdFrame = 0;         
    input_clear_queue();        
}


static void step_once(void);

static void push_key(int down, SDL_Scancode sc)
{
    g_keysLocal[sc] = down ? 1 : 0;
}

static void step_once(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) { (void)e; }
    update();
    render();
    SDL_RenderPresent(g_renderer);
    

    memset(g_keyEdge, 0, SDL_NUM_SCANCODES);   
}


static int headless_test(void)
{
    int fail = 0;
    
    FILE *fp = fopen("self_test.txt", "w");
    if (!fp) fp = stdout;
    SDL_Init(SDL_INIT_AUDIO);
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, SCREEN_W, SCREEN_H, 32, SDL_PIXELFORMAT_ARGB8888);
    g_renderer = SDL_CreateSoftwareRenderer(surf);
    gfx_init();
    audio_init();
    reset_game();
    g_keys = g_keysLocal;

    
    fprintf(fp, "测试0 素材: P1身体=%s P2身体=%s P1头部=%s P2头部=%s\n",
            g_pgfx[0].body[0].tex ? "OK" : "",
            g_pgfx[1].body[0].tex ? "OK" : "",
            g_pgfx[0].head.tex ? "OK" : "",
            g_pgfx[1].head.tex ? "OK" : "");
    if (!g_pgfx[0].body[0].tex || !g_pgfx[1].body[0].tex) fail++;
    fprintf(fp, "测试0 血瓶心特效素材: %d/%d 帧\n", g_gfx.hpHeartN, HP_HEART_FRAMES);
    if (g_gfx.hpHeartN != HP_HEART_FRAMES) fail++;
    fprintf(fp, "测试0 钥匙特效素材: %d/%d 帧 记号图=%s\n",
            g_gfx.keyGlintN, KEY_GLINT_FRAMES, g_gfx.keyIcon.tex ? "OK" : "缺");
    if (g_gfx.keyGlintN != KEY_GLINT_FRAMES || !g_gfx.keyIcon.tex) fail++;
    fprintf(fp, "测试0 \"!\"特效素材: %d/%d 帧\n", g_gfx.exclaimN, EXCLAIM_FRAMES);
    if (g_gfx.exclaimN != EXCLAIM_FRAMES) fail++;
    fprintf(fp, "测试0 魅惑爱心特效素材: P1 %d/%d 帧 P2 %d/%d 帧\n",
            g_gfx.charmP1N, CHARM_FRAMES, g_gfx.charmP2N, CHARM_FRAMES);
    if (g_gfx.charmP1N != CHARM_FRAMES || g_gfx.charmP2N != CHARM_FRAMES) fail++;
    fprintf(fp, "测试0 擦身斩特效素材: %d/%d 帧\n", g_gfx.lxhSlashN, LXH_SLASH_FRAMES);
    if (g_gfx.lxhSlashN != LXH_SLASH_FRAMES) fail++;
    fprintf(fp, "测试0 闪白剪影素材: P1身=%s P1头=%s P2身=%s P2头=%s\n",
            g_gfx.flashBody[0].tex ? "OK" : "缺", g_gfx.flashHead[0].tex ? "OK" : "缺",
            g_gfx.flashBody[1].tex ? "OK" : "缺", g_gfx.flashHead[1].tex ? "OK" : "缺");
    if (!g_gfx.flashBody[0].tex || !g_gfx.flashHead[0].tex ||
        !g_gfx.flashBody[1].tex || !g_gfx.flashHead[1].tex) fail++;
    fprintf(fp, "测试0 武器PNG: P1枪=%s 矛=%s 子弹=%s P2枪=%s 矛=%s\n",
            g_pgfx[0].weapon[3][0].tex ? "OK" : "缺",
            g_pgfx[0].weapon[1][1].tex ? "OK" : "缺",
            g_pgfx[0].bullet[0].tex ? "OK" : "缺",
            g_pgfx[1].weapon[3][0].tex ? "OK" : "缺",
            g_pgfx[1].weapon[1][1].tex ? "OK" : "缺");
    if (!g_pgfx[0].weapon[3][0].tex || !g_pgfx[0].weapon[1][1].tex ||
        !g_pgfx[0].bullet[0].tex || !g_pgfx[1].weapon[3][0].tex ||
        !g_pgfx[1].weapon[1][1].tex) fail++;

    
    render();
    IMG_SavePNG(surf, "snapshot.png");

    for (int i = 0; i < 30; i++) step_once();

    
    push_key(1, SDL_SCANCODE_A);
    for (int i = 0; i < 30; i++) step_once();
    push_key(0, SDL_SCANCODE_A);
    fprintf(fp, "测试1 左移: p1.x = %.1f (期望-220)\n", g_game.p1.x);
    if (g_game.p1.x >= -220.0f) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");

    
    push_key(1, SDL_SCANCODE_W);
    for (int i = 0; i < 20; i++) step_once();
    push_key(0, SDL_SCANCODE_W);
    fprintf(fp, "测试2 跳跃: p1.y = %.1f (期望高于-106)\n", g_game.p1.y);
    if (g_game.p1.y <= GROUND_Y + 1.0f) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");

    
    g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vy = 0; g_game.p1.vx = 0;
    g_game.p1.facing = 1;
    g_game.p2.x = 210; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = 0;
    int hpBefore = g_game.p2.hp;
    g_keyEdge[SDL_SCANCODE_S] = 1;  
    char animname[64];
    for (int i = 0; i < 12; i++) {
        step_once();                
        snprintf(animname, sizeof(animname), "anim_%02d.png", i);
        IMG_SavePNG(surf, animname);
    }
    fprintf(fp, "测试3 近战伤害: p2.hp = %d (受伤前%d, 应扣血)\n", g_game.p2.hp, hpBefore);
    if (g_game.p2.hp >= hpBefore) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");

    

    {
        g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vy = 0; g_game.p1.vx = 0;
        g_game.p1.facing = 1;
        g_game.p2.x = 210; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = 0;
        int hpA = g_game.p2.hp;
        hurt(&g_game.p2, &g_game.p1, 1);        
        fprintf(fp, "  伤害数字: dmgShow=%d(期望1) dmgShowT=%.2f(期望>0.5)\n",
                g_game.p2.dmgShow, g_game.p2.dmgShowT);
        if (g_game.p2.dmgShow != 1 || g_game.p2.dmgShowT < 0.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "hit_feedback.png");   
        hurt(&g_game.p2, &g_game.p1, 1);        
        fprintf(fp, "测试3b 受击无敌: p2.hp=%d(受伤前%d, 只扣1) hurtT=%.2f(期望>0.2)\n",
                g_game.p2.hp, hpA, g_game.p2.hurtT);
        if (g_game.p2.hp != hpA - 1 || g_game.p2.hurtT < 0.2f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.hurtT = 0;                    
        hurt(&g_game.p2, &g_game.p1, 1);        
        fprintf(fp, "  无敌结束恢复: p2.hp=%d(期望%d)\n", g_game.p2.hp, hpA - 2);
        if (g_game.p2.hp != hpA - 2) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.hurtT = 0;                    
        g_game.p2.stunT = 0; g_game.p2.landInvT = 0; g_game.p2.knocked = 0;  
    }

    
    g_game.p1.weapon = WPN_GUN;
    g_game.p1.weaponTime = 5.0f;
    g_game.p2.x = 240; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = 0;
    hpBefore = g_game.p2.hp;
    g_keyEdge[SDL_SCANCODE_S] = 1;
    step_once();                                   
    render(); IMG_SavePNG(surf, "weapon_gun.png");
    step_once();                                   
    render(); IMG_SavePNG(surf, "weapon_gun_fire.png");
    step_once();                                   
    render(); IMG_SavePNG(surf, "weapon_bullet.png");
    for (int i = 0; i < 2; i++) step_once();
    step_once();                                   
    render(); IMG_SavePNG(surf, "weapon_bullet_hit.png");
    for (int i = 0; i < 15; i++) step_once();
    
    g_game.p2.weapon = WPN_GUN; g_game.p2.weaponTime = 5.0f;
    g_game.p2.x = 200; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = 0;
    g_game.p2.facing = -1;
    g_game.p1.x = 240; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
    g_keyEdge[SDL_SCANCODE_DOWN] = 1;
    step_once();
    step_once();
    render(); IMG_SavePNG(surf, "weapon_gun_left.png");
    for (int i = 0; i < MAX_BULLETS; i++) g_game.bullets[i].active = 0;  
    g_game.p2.weapon = WPN_SWORD; g_game.p2.x = 240; g_game.p1.x = 200;  
    fprintf(fp, "测试4 枪: p2.hp = %d (受伤前%d, 扣1)\n", g_game.p2.hp, hpBefore);
    if (g_game.p2.hp != hpBefore - 1) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");

    
    g_game.p1.weapon = WPN_SPEAR; g_game.p1.weaponTime = 0.1f;
    g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vy = 0; g_game.p1.vx = 0;
    g_game.p1.facing = 1;
    g_game.p2.x = -240; g_game.p2.y = GROUND_Y; g_game.p2.vy = 0; g_game.p2.vx = 0;
    render(); IMG_SavePNG(surf, "weapon_spear.png");      
    g_keyEdge[SDL_SCANCODE_S] = 1;
    step_once();                                         
    render(); IMG_SavePNG(surf, "weapon_spear_attack.png");
    for (int i = 0; i < 3; i++) step_once();             
    render(); IMG_SavePNG(surf, "weapon_spear_extend.png");
    for (int i = 0; i < 4; i++) step_once();             
    g_game.p1.facing = -1; g_game.p1.x = -200;           
    g_keyEdge[SDL_SCANCODE_S] = 1;
    step_once();
    for (int i = 0; i < 3; i++) step_once();
    render(); IMG_SavePNG(surf, "weapon_spear_left.png");
    g_game.p1.facing = 1; g_game.p1.x = 200; g_game.p1.y = GROUND_Y;  
    g_game.p2.x = 240; g_game.p2.y = GROUND_Y;           
    for (int i = 0; i < 6; i++) step_once();
    fprintf(fp, "测试5 武器时限: p1.weapon = %d (期望1=剑)\n", g_game.p1.weapon);
    if (g_game.p1.weapon != WPN_SWORD) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");

    
    g_game.item.delay = 0; g_game.item.x = 200; g_game.item.y = GROUND_Y;
    g_game.item.type = ITEM_AXE;
    g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vy = 0; g_game.p1.vx = 0;
    for (int i = 0; i < 5; i++) step_once();
    fprintf(fp, "测试6 捡道具: p1.weapon = %d (期望3斧)\n", g_game.p1.weapon);
    if (g_game.p1.weapon != WPN_AXE) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");

    
    g_game.item.delay = 0; g_game.item.x = 0; g_game.item.y = GROUND_Y;
    g_game.item.spawnT = ITEM_POP_TIME;
    g_game.item.type = ITEM_GUN;
    render(); IMG_SavePNG(surf, "item_gun.png");
    g_game.item.type = ITEM_SPEAR;
    render(); IMG_SavePNG(surf, "item_spear.png");

    
    {
        Uint32 *px = (Uint32 *)surf->pixels;
        int sprw = surf->pitch / 4;
        float axis = sx(-190.0f);                     
        int bbox[2][4];                               
        int got[2] = {0, 0};
        for (int side = 0; side < 2; side++) {
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 0);
            SDL_RenderClear(g_renderer);
            render_sprite(&g_pgfx[0].weapon[0][2], -190.0f, 140.0f, side, 1.0f, 255);
            int minX = 1 << 30, maxX = -1, minY = 1 << 30, maxY = -1;
            for (int y = 0; y < SCREEN_H; y++)
                for (int x = 0; x < SCREEN_W; x++) {
                    if (px[y * sprw + x] & 0xFF000000) {
                        if (x < minX) minX = x;
                        if (x > maxX) maxX = x;
                        if (y < minY) minY = y;
                        if (y > maxY) maxY = y;
                    }
                }
            if (maxX >= 0) {
                got[side] = 1;
                bbox[side][0] = minX; bbox[side][1] = maxX;
                bbox[side][2] = minY; bbox[side][3] = maxY;
            }
        }
        int errA = (got[0] && got[1]) ? (int)fabsf((bbox[0][0] + bbox[1][1]) - 2.0f * axis) : 999;
        int errB = (got[0] && got[1]) ? (int)fabsf((bbox[0][1] + bbox[1][0]) - 2.0f * axis) : 999;
        fprintf(fp, "测试7 挥砍对称: [%d,%d] [%d,%d] y[%d..%d] 误差%d/%d px\n",
                bbox[0][0], bbox[0][1], bbox[1][0], bbox[1][1],
                bbox[0][2], bbox[0][3], errA, errB);
        if (!got[0] || !got[1] || errA > 3 || errB > 3) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    


    {
        Uint32 *px = (Uint32 *)surf->pixels;
        int sprw = surf->pitch / 4;
        int axis = (int)sx(-190.0f);
        int bbox[2][2];   
        int got[2] = {0, 0};
        for (int side = 0; side < 2; side++) {
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 0);
            SDL_RenderClear(g_renderer);
            const Sprite *sp = (side == 0) ? &g_pgfx[0].weapon[0][0]
                                           : &g_pgfx[0].weaponMirror[0][0];
            render_sprite_rot(sp, -190.0f, 140.0f, side == 0 ? 30.0f : -30.0f);
            int minX = 1 << 30, maxX = -1;
            for (int y = 0; y < SCREEN_H; y++)
                for (int x = 0; x < SCREEN_W; x++)
                    if (px[y * sprw + x] & 0xFF000000) {
                        if (x < minX) minX = x;
                        if (x > maxX) maxX = x;
                    }
            if (maxX >= 0) {
                got[side] = 1;
                bbox[side][0] = minX;
                bbox[side][1] = maxX;
            }
        }
        int errA = (got[0] && got[1]) ? (int)fabsf((bbox[0][0] + bbox[1][1]) - 2.0f * axis) : 999;
        int errB = (got[0] && got[1]) ? (int)fabsf((bbox[0][1] + bbox[1][0]) - 2.0f * axis) : 999;
        fprintf(fp, "测试7b 镜像旋转: [%d,%d] [%d,%d] 误差%d/%d px\n",
                bbox[0][0], bbox[0][1], bbox[1][0], bbox[1][1], errA, errB);
        if (!got[0] || !got[1] || errA > 3 || errB > 3) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    
    {
        int bad = 0;
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.weapon = WPN_SWORD; g_game.p1.facing = 1;
        g_game.p1.swingStep = 0; g_game.p1.swingNew = 0; g_game.p1.atkHit = 0;
        g_game.p2.x = 240; g_game.p2.y = GROUND_Y;
        g_keyEdge[SDL_SCANCODE_S] = 1;    
        int expect[12] = {1, 2, 3, 4, 5, 6, 7, 8, 0, 0, 0, 0};
        fprintf(fp, "测试8 挥砍序列: ");
        for (int i = 0; i < 12; i++) {
            step_once();
            fprintf(fp, "%d", g_game.p1.swingStep);
            if (g_game.p1.swingStep != expect[i]) bad = 1;
        }
        fprintf(fp, " (期望123456780000)\n");
        if (bad) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");
    }

    
    {
        int bad = 0;
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.weapon = WPN_SWORD; g_game.p1.facing = 1;
        g_game.p1.swingStep = 0; g_game.p1.swingNew = 0; g_game.p1.atkHit = 0;
        g_game.p2.x = 240; g_game.p2.y = GROUND_Y;
        int expect[6] = {1, 2, 3, 1, 2, 3};   
        fprintf(fp, "测试9 连按攻击: ");
        g_keyEdge[SDL_SCANCODE_S] = 1;        
        for (int i = 0; i < 3; i++) {
            step_once();
            fprintf(fp, "%d", g_game.p1.swingStep);
            if (g_game.p1.swingStep != expect[i]) bad = 1;
        }
        g_keyEdge[SDL_SCANCODE_S] = 1;        
        for (int i = 3; i < 6; i++) {
            step_once();
            fprintf(fp, "%d", g_game.p1.swingStep);
            if (g_game.p1.swingStep != expect[i]) bad = 1;
        }
        fprintf(fp, " (期望123123)\n");
        if (bad) { fprintf(fp, "  FAIL\n"); fail++; } else fprintf(fp, "  PASS\n");
    }

    
    {
        start_select();
        render();
        IMG_SavePNG(surf, "select_0.png");
        fprintf(fp, "测试10 进入选人: state=%d(0=选人) 确认=%d/%d\n",
                g_game.state, g_game.selConfirmed[0], g_game.selConfirmed[1]);
        if (g_game.state != GS_SELECT || g_game.selConfirmed[0] || g_game.selConfirmed[1]) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
    }

    
    {
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_A] = 1; step_once();
        fprintf(fp, "测试11 选人移动: p1光标=%d (期望1)\n", g_game.selCursor[0]);
        if (g_game.selCursor[0] != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    
    {
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        fprintf(fp, "测试12 确认锁定: p1确认=%d 选择=%d\n",
                g_game.selConfirmed[0], g_game.selChoice[0]);
        if (g_game.selConfirmed[0] != 1 || g_game.selChoice[0] != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        if (g_game.selCursor[0] != 1 || g_game.selChoice[0] != 1) {
            fprintf(fp, "  锁定不可反悔 -> FAIL\n"); fail++;
        } else fprintf(fp, "  锁定不可反悔 PASS\n");
        render();                                   
        IMG_SavePNG(surf, "select_1.png");
    }

    
    {
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();
        fprintf(fp, "测试13 双方确认: p2选择=%d state=%d(1=倒计时)\n",
                g_game.selChoice[1], g_game.state);
        if (g_game.selChoice[1] != 2 || g_game.state != GS_READY) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        for (int i = 0; i < 45; i++) step_once();
        fprintf(fp, "  倒计时素材: 帧数=%d(期望%d) cdFrame=%d(期望45) state=%d(1=仍在倒计时)\n",
                g_gfx.countdownFxN, CD_FX_FRAMES, g_game.cdFrame, g_game.state);
        if (g_game.state != GS_READY || g_gfx.countdownFxN != CD_FX_FRAMES ||
            g_game.cdFrame != 45) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render();                                   
        IMG_SavePNG(surf, "countdown.png");

        
        int stepsCd = 45;
        for (int i = 0; i < 60; i++) {
            step_once();
            stepsCd++;
            if (g_game.state != GS_READY) break;
        }
        fprintf(fp, "  倒计时总耗时 %d 帧(期望%d) state=%d(%d=登场)\n",
                stepsCd, CD_FX_FRAMES, g_game.state, GS_SPAWN);
        if (g_game.state != GS_SPAWN || stepsCd != CD_FX_FRAMES) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        fprintf(fp, "  登场素材: P1帧=%d(期望%d) P2帧=%d(期望%d)\n",
                g_gfx.spawnFxP1N, SPAWN_FX_P1_FRAMES,
                g_gfx.spawnFxP2N, SPAWN_FX_P2_FRAMES);
        if (g_gfx.spawnFxP1N != SPAWN_FX_P1_FRAMES || g_gfx.spawnFxP2N != SPAWN_FX_P2_FRAMES) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        

        for (int i = 0; i < 100 && g_game.spawnFrame < 30; i++) step_once();
        render();                                   
        IMG_SavePNG(surf, "spawn_write.png");

        
        for (int i = 0; i < 100 && g_game.spawnFrame < SPAWN_FX_P1_SHOW; i++) step_once();
        fprintf(fp, "  P1写入时刻: spawnFrame=%d(期望%d) state=%d\n",
                g_game.spawnFrame, SPAWN_FX_P1_SHOW, g_game.state);
        if (g_game.spawnFrame != SPAWN_FX_P1_SHOW || g_game.state != GS_SPAWN) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render();                                   
        IMG_SavePNG(surf, "spawn_p1.png");

        
        for (int i = 0; i < 100 && g_game.spawnFrame < SPAWN_FX_P2_SHOW; i++) step_once();
        fprintf(fp, "  P2写入时刻: spawnFrame=%d(期望%d) state=%d\n",
                g_game.spawnFrame, SPAWN_FX_P2_SHOW, g_game.state);
        if (g_game.spawnFrame != SPAWN_FX_P2_SHOW || g_game.state != GS_SPAWN) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render();                                   
        IMG_SavePNG(surf, "spawn_p2.png");

        
        for (int i = 0; i < 100 && g_game.state == GS_SPAWN; i++) step_once();
        fprintf(fp, "  登场总耗时 %d 帧(期望%d) state=%d(2=战斗)\n",
                g_game.spawnFrame, SPAWN_FX_END, g_game.state);
        if (g_game.state != GS_PLAYING || g_game.spawnFrame != SPAWN_FX_END) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render();                                   
        IMG_SavePNG(surf, "fight.png");
    }

    
    {
        g_keyEdge[SDL_SCANCODE_R] = 1; step_once();
        fprintf(fp, "测试14 R回选人: state=%d(0=选人) 确认=%d/%d\n",
                g_game.state, g_game.selConfirmed[0], g_game.selConfirmed[1]);
        if (g_game.state != GS_SELECT || g_game.selConfirmed[0] || g_game.selConfirmed[1]) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
    }

    

    {
        queue_key(SDL_SCANCODE_D);
        queue_key(SDL_SCANCODE_D);
        step_once();
        step_once();
        fprintf(fp, "测试15 事件队列: p1光标=%d (期望2) 队列剩余=%d\n",
                g_game.selCursor[0], g_keyBufCount);
        if (g_game.selCursor[0] != 2 || g_keyBufCount != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        queue_key(SDL_SCANCODE_A);
        step_once();
        if (g_game.selCursor[0] != 1) { fprintf(fp, "  回退 -> FAIL\n"); fail++; }
        else fprintf(fp, "  回退 PASS\n");
    }

    

    {
        step_once();                 
        push_key(1, SDL_SCANCODE_A);
        for (int i = 0; i < 6; i++) step_once();
        push_key(0, SDL_SCANCODE_A);
        fprintf(fp, "测试16 按住连移: p1光标=%d (期望5 从1按住连移)\n",
                g_game.selCursor[0]);
        if (g_game.selCursor[0] != 5) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    
    {
        queue_key(SDL_SCANCODE_S);
        step_once();
        fprintf(fp, "测试17 选艾伦: p1确认=%d 选择=%d\n",
                g_game.selConfirmed[0], g_game.selChoice[0]);
        if (g_game.selConfirmed[0] != 1 || g_game.selChoice[0] != 5) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        queue_key(SDL_SCANCODE_DOWN);
        step_once();
        if (g_game.state != GS_READY) { fprintf(fp, "  双方确认 -> FAIL\n"); fail++; }
        else fprintf(fp, "  双方确认 -> PASS\n");
    }

    


    {
        int bad = 0;
        reset_game();                 
        input_clear_queue();
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 240; g_game.p2.y = GROUND_Y;
        for (int i = 0; i < 40; i++) {    
            queue_key(SDL_SCANCODE_A);
            queue_key(SDL_SCANCODE_D);
            queue_key(SDL_SCANCODE_W);
            queue_key(SDL_SCANCODE_UP);
        }
        queue_key(SDL_SCANCODE_S);        
        step_once();
        fprintf(fp, "测试18 按键洪峰: 队列160键后攻击 swingStep=%d (期望1)\n",
                g_game.p1.swingStep);
        if (g_game.p1.swingStep != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    


    {
        start_select();
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试19 选水门: state=%d hasFTG=%d/%d\n",
                g_game.state, g_game.p1.hasFTG, g_game.p2.hasFTG);
        if (g_game.state != GS_PLAYING || g_game.p1.hasFTG != 1 || g_game.p2.hasFTG != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        g_game.p1.x = 100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = -150; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        render(); IMG_SavePNG(surf, "minato_kunai.png");
        fprintf(fp, "  G放苦无: kunaiOn=%d kunaiX=%.1f\n", g_game.p1.kunaiOn, g_game.p1.kunaiX);
        if (g_game.p1.kunaiOn != 1 || fabsf(g_game.p1.kunaiX - 100.0f) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        g_game.p1.x = -100;                                  
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        render(); IMG_SavePNG(surf, "minato_flash.png");
        fprintf(fp, "  H瞬移: p1.x=%.1f(期望100) kunaiOn=%d(期望0) cd=%.1f(期望8)\n",
                g_game.p1.x, g_game.p1.kunaiOn, g_game.p1.ftgCd);
        if (fabsf(g_game.p1.x - 100.0f) > 1.0f || g_game.p1.kunaiOn != 0 ||
            g_game.p1.ftgCd < 7.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        fprintf(fp, "  闪光素材: 帧数=%d(期望%d) flashT=%.2f(约%.2f)\n",
                g_gfx.ftgFlashN, FTG_FLASH_FRAMES, g_game.p1.flashT, FTG_FLASH_DUR);
        if (g_gfx.ftgFlashN != FTG_FLASH_FRAMES ||
            g_game.p1.flashT <= FTG_FLASH_DUR - 0.3f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 15; i++) step_once();            
        render(); IMG_SavePNG(surf, "minato_flash2.png");
        fprintf(fp, "  闪光播放: flashT=%.2f (应在0~%.2f)\n", g_game.p1.flashT, FTG_FLASH_DUR);
        if (g_game.p1.flashT <= 0 || g_game.p1.flashT >= FTG_FLASH_DUR + 0.05f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        g_game.p1.x = 50;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  冷却中瞬移: p1.x=%.1f(期望50) kunaiOn=%d(期望1)\n",
                g_game.p1.x, g_game.p1.kunaiOn);
        if (fabsf(g_game.p1.x - 50.0f) > 1.0f || g_game.p1.kunaiOn != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        fprintf(fp, "  P2按小键盘1: p2.kunaiOn=%d(期望0)\n", g_game.p2.kunaiOn);
        if (g_game.p2.kunaiOn != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        for (int i = 0; i < 240; i++) step_once();           
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  冷却结束后瞬移: p1.x=%.1f(期望50) kunaiOn=%d(期望0) cd=%.1f(期望8)\n",
                g_game.p1.x, g_game.p1.kunaiOn, g_game.p1.ftgCd);
        if (fabsf(g_game.p1.x - 50.0f) > 1.0f || g_game.p1.kunaiOn != 0 ||
            g_game.p1.ftgCd < 7.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    




    {
        start_select();
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试19b 水门强化: state=%d 发光轮廓帧=%d/4 斩击帧=%d/%d\n",
                g_game.state, g_gfx.ftgGlowN, g_gfx.ftgSlashN, FTG_SLASH_FRAMES);
        if (g_game.state != GS_PLAYING || g_gfx.ftgGlowN < 4 ||
            g_gfx.ftgSlashN != FTG_SLASH_FRAMES) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = -150; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        g_game.p1.x = -100;                                  
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  距离外瞬移: glowT=%.1f(期望0)\n", g_game.p1.glowT);
        if (g_game.p1.glowT > 0.01f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p2.x = 140;
        g_game.p1.ftgCd = 0;                                 
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        g_game.p1.x = -100;                                  
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        render(); IMG_SavePNG(surf, "minato_glow.png");
        fprintf(fp, "  距离内瞬移: p1.x=%.1f(期望100) glowT=%.2f(期望约3.0)\n",
                g_game.p1.x, g_game.p1.glowT);
        if (fabsf(g_game.p1.x - 100.0f) > 1.0f || g_game.p1.glowT < 2.9f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 212; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p1.facing = 1;
        int hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_S] = 1;
        for (int i = 0; i < 8; i++) {
            step_once();                                    
            if (g_game.p2.ftgSlashT > 0) {                  
                render(); IMG_SavePNG(surf, "minato_slash.png");
                break;
            }
        }
        fprintf(fp, "  发光强化斩: p2.hp=%d(受伤前%d, 扣3) p1.glowT=%.2f(期望0) p2.ftgSlashT=%.2f(期望>0)\n",
                g_game.p2.hp, hpB, g_game.p1.glowT, g_game.p2.ftgSlashT);
        if (g_game.p2.hp != hpB - 3 || g_game.p1.glowT > 0.01f ||
            g_game.p2.ftgSlashT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p2.x = 212; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f; 
        g_game.p2.hurtT = 0;                     
        g_game.p2.stunT = 0; g_game.p2.landInvT = 0; g_game.p2.knocked = 0;  
        hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_S] = 1;
        for (int i = 0; i < 8; i++) step_once();
        fprintf(fp, "  发光外命中: p2.hp=%d(受伤前%d, 扣1剑伤害)\n", g_game.p2.hp, hpB);
        if (g_game.p2.hp != hpB - 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        

        g_game.p1.glowT = 3.0f;                              
        g_game.p2.tobiT = 3.5f;                              
        g_game.p2.x = 212; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.hurtT = 0; g_game.p2.stunT = 0; g_game.p2.landInvT = 0; g_game.p2.knocked = 0;
        hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_S] = 1;
        for (int i = 0; i < 8; i++) step_once();
        fprintf(fp, "  虚化带土吃强化斩: p2.hp=%d(受伤前%d, 扣3) p1.curseT=%.2f(期望0) p1.glowT=%.2f(期望0) p2.tobiT=%.2f(期望>0仍在虚化)\n",
                g_game.p2.hp, hpB, g_game.p1.curseT, g_game.p1.glowT, g_game.p2.tobiT);
        if (g_game.p2.hp != hpB - 3 || g_game.p1.curseT > 0.01f ||
            g_game.p1.glowT > 0.01f || g_game.p2.tobiT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p2.x = 212; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_S] = 1;
        for (int i = 0; i < 8; i++) step_once();
        fprintf(fp, "  普通攻击虚化带土: p2.hp=%d(期望%d不变) p1.curseT=%.2f(期望>0)\n",
                g_game.p2.hp, hpB, g_game.p1.curseT);
        if (g_game.p2.hp != hpB || g_game.p1.curseT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    


    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试20 水门玩家2: hasFTG=%d/%d\n", g_game.p1.hasFTG, g_game.p2.hasFTG);
        if (g_game.state != GS_PLAYING || g_game.p1.hasFTG != 0 || g_game.p2.hasFTG != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        g_game.p1.x = 150; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = -100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        g_game.p2.x = 120;                                   
        g_keyEdge[SDL_SCANCODE_KP_2] = 1; step_once();       
        fprintf(fp, "  P2瞬移: p2.x=%.1f(期望-100) kunaiOn=%d(期望0) p1.kunaiOn=%d(期望0)\n",
                g_game.p2.x, g_game.p2.kunaiOn, g_game.p1.kunaiOn);
        if (fabsf(g_game.p2.x + 100.0f) > 1.0f || g_game.p2.kunaiOn != 0 ||
            g_game.p1.kunaiOn != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        g_game.p2.ftgCd = 0;                                 
        g_keyEdge[SDL_SCANCODE_1] = 1; step_once();          
        fprintf(fp, "  主键盘1放苦无: kunaiOn=%d(期望1) kunaiX=%.1f(期望-100)\n",
                g_game.p2.kunaiOn, g_game.p2.kunaiX);
        if (g_game.p2.kunaiOn != 1 || fabsf(g_game.p2.kunaiX + 100.0f) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p2.x = 120;
        g_keyEdge[SDL_SCANCODE_2] = 1; step_once();          
        fprintf(fp, "  主键盘2瞬移: p2.x=%.1f(期望-100) kunaiOn=%d(期望0)\n",
                g_game.p2.x, g_game.p2.kunaiOn);
        if (fabsf(g_game.p2.x + 100.0f) > 1.0f || g_game.p2.kunaiOn != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
    }

    
    {
        int bad = 0;
        reset_game();
        input_clear_queue();
        
        g_game.p1.x = 0; g_game.p1.y = 150; g_game.p1.vx = 0; g_game.p1.vy = 0;
        for (int i = 0; i < 60; i++) step_once();
        fprintf(fp, "测试21a 平台落地: p1.y = %.1f (期望-50 中间平台)\n", g_game.p1.y);
        if (fabsf(g_game.p1.y - (-50.0f)) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; bad = 1; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 0; g_game.p1.y = -70; g_game.p1.vx = 0; g_game.p1.vy = 11;
        g_game.p1.jumpLock = 1;
        step_once();
        fprintf(fp, "  从下方穿过平台: p1.y = %.1f (应高于-50)\n", g_game.p1.y);
        if (g_game.p1.y <= -70.0f || fabsf(g_game.p1.y - (-50.0f)) < 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++; bad = 1;
        } else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 170; g_game.p1.y = -50; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_game.p1.jumpLock = 0;
        push_key(1, SDL_SCANCODE_D);
        for (int i = 0; i < 30; i++) step_once();
        push_key(0, SDL_SCANCODE_D);
        fprintf(fp, "  走下落回地面: p1.y = %.1f (期望-106 地面)\n", g_game.p1.y);
        if (fabsf(g_game.p1.y - GROUND_Y) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; bad = 1; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.hasFTG = 1;
        g_game.p1.x = 0; g_game.p1.y = -50; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  平台上放苦无: kunaiOn=%d kunaiY=%.1f (期望-50 平台顶)\n",
                g_game.p1.kunaiOn, g_game.p1.kunaiY);
        if (g_game.p1.kunaiOn != 1 || fabsf(g_game.p1.kunaiY - (-50.0f)) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++; bad = 1;
        } else fprintf(fp, "  PASS\n");
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  瞬移到平台: p1.x=%.1f(期望0) p1.y=%.1f(期望-50)\n", g_game.p1.x, g_game.p1.y);
        if (fabsf(g_game.p1.x) > 1.0f || fabsf(g_game.p1.y - (-50.0f)) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++; bad = 1;
        } else fprintf(fp, "  PASS\n");

        
        reset_game(); input_clear_queue();
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();            
        for (int i = 0; i < 30; i++) step_once();              
        fprintf(fp, "  地面二段跳上平台: p1.y = %.1f (期望-50)\n", g_game.p1.y);
        if (fabsf(g_game.p1.y - (-50.0f)) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; bad = 1; }
        else fprintf(fp, "  PASS\n");

        g_game.p1.x = -150; g_game.p1.y = -50; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();            
        for (int i = 0; i < 30; i++) step_once();
        fprintf(fp, "  平台二段跳上小平台: p1.y = %.1f (期望6)\n", g_game.p1.y);
        if (fabsf(g_game.p1.y - 6.0f) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; bad = 1; }
        else fprintf(fp, "  PASS\n");

        g_game.p1.x = -150; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();            
        for (int i = 0; i < 9; i++) step_once();               
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();            
        for (int i = 0; i < 40; i++) step_once();
        fprintf(fp, "  地面二段跳跨层: p1.y = %.1f (期望6)\n", g_game.p1.y);
        if (fabsf(g_game.p1.y - 6.0f) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; bad = 1; }
        else fprintf(fp, "  PASS\n");
        (void)bad;
    }

    

    {
        reset_game(); input_clear_queue();
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();          
        for (int i = 0; i < 6; i++) step_once();             
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();          
        fprintf(fp, "  空中一段X生效: vy=%.1f (期望约11)\n", g_game.p1.vy);
        if (g_game.p1.vy < 10.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 4; i++) step_once();             
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();          
        fprintf(fp, "  空中第二次X无效: vy=%.1f (期望<=10.5 未重置为11)\n", g_game.p1.vy);
        if (g_game.p1.vy > 10.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 60; i++) step_once();            
        g_keyEdge[SDL_SCANCODE_X] = 1; step_once();          
        fprintf(fp, "  落地后可再跳: vy=%.1f (期望约11)\n", g_game.p1.vy);
        if (g_game.p1.vy < 10.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    

    {
        int surfCount[PLATFORM_COUNT + 1] = {0};
        int typeCount[5] = {0};                       
        int bad = 0, covered = 0, typesSeen = 0;
        for (int i = 0; i < 300; i++) {
            respawn_item(&g_game.item);
            if (g_game.item.delay < 3.0f || g_game.item.delay > 6.0f) bad++;
            if (g_game.item.type < ITEM_HP || g_game.item.type > ITEM_GUN) bad++;
            typeCount[g_game.item.type]++;
            int s = 0;                                   
            if (g_game.item.y == GROUND_Y) {
                if (g_game.item.x < -230.0f || g_game.item.x > 230.0f) bad++;
            } else {
                s = -1;                                  
                for (int j = 0; j < PLATFORM_COUNT; j++) {
                    if (g_game.item.x >= PLATFORMS[j].x1 && g_game.item.x <= PLATFORMS[j].x2 &&
                        g_game.item.y == PLATFORMS[j].top) { s = j + 1; break; }
                }
                if (s == -1) bad++;                      
            }
            if (s >= 0) surfCount[s]++;
        }
        for (int i = 0; i <= PLATFORM_COUNT; i++)
            if (surfCount[i] > 0) covered++;
        for (int t = 1; t <= 4; t++)
            if (typeCount[t] > 0) typesSeen++;
        fprintf(fp, "测试22 道具随机: 地面%d 中台%d 左上%d 右上%d, 覆盖面%d/4, 类型%d/4(血%d矛%d斧%d枪%d), 违规%d\n",
                surfCount[0], surfCount[1], surfCount[2], surfCount[3], covered,
                typesSeen, typeCount[1], typeCount[2], typeCount[3], typeCount[4], bad);
        if (bad > 0 || covered < PLATFORM_COUNT + 1 || typesSeen < 4) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    



    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        render(); IMG_SavePNG(surf, "select_xiaohei.png");   
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试23 罗小黑瞬移: state=%d hasLXH=%d/%d (图标=%s 黑面=%s)\n",
                g_game.state, g_game.p1.hasLXH, g_game.p2.hasLXH,
                g_gfx.lxhIcon.tex ? "OK" : "", g_gfx.lxhFace.tex ? "OK" : "");
        if (g_game.state != GS_PLAYING || g_game.p1.hasLXH != 1 || g_game.p2.hasLXH != 0 ||
            !g_gfx.lxhIcon.tex || !g_gfx.lxhFace.tex) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = -200; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  H瞬移: lxhMid=%d(期望1) 黑面T=%.2f(期望0.2) cd=%.1f(期望6) 方向=%d\n",
                g_game.p1.lxhMid, g_game.p1.lxhT, g_game.p1.lxhCd, g_game.p1.lxhDir);
        if (g_game.p1.lxhMid != 1 || g_game.p1.lxhT < 0.19f || g_game.p1.lxhCd < 5.9f ||
            g_game.p1.lxhDir != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "xiaohei_blink1.png");   

        
        step_once();
        fprintf(fp, "  途中: x=%.1f(期望100) mid=%d(期望1)\n", g_game.p1.x, g_game.p1.lxhMid);
        if (fabsf(g_game.p1.x - 100.0f) > 1.0f || g_game.p1.lxhMid != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        step_once();
        step_once();
        fprintf(fp, "  0.1秒后: x=%.1f(期望220=100+120) mid=%d(期望0)\n",
                g_game.p1.x, g_game.p1.lxhMid);
        if (fabsf(g_game.p1.x - 220.0f) > 1.0f || g_game.p1.lxhMid != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "xiaohei_blink2.png");   

        
        for (int i = 0; i < 4; i++) step_once();
        fprintf(fp, "  0.2秒后: lxhT=%.2f (期望<=0)\n", g_game.p1.lxhT);
        if (g_game.p1.lxhT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.lxhCd = 0;
        g_game.p1.x = 0; g_game.p1.y = 50; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_game.p1.facing = 1;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        for (int i = 0; i < 3; i++) step_once();
        fprintf(fp, "  空中瞬移: x=%.1f(期望120) y=%.1f(期望50)\n", g_game.p1.x, g_game.p1.y);
        if (fabsf(g_game.p1.x - 120.0f) > 1.0f || fabsf(g_game.p1.y - 50.0f) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_game.p1.lxhCd = 0;
        g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        for (int i = 0; i < 3; i++) step_once();
        fprintf(fp, "  右贴板边: x=%.1f (期望231)\n", g_game.p1.x);
        if (fabsf(g_game.p1.x - 231.0f) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.lxhCd = 0;
        g_game.p1.x = -200; g_game.p1.facing = -1;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        for (int i = 0; i < 3; i++) step_once();
        fprintf(fp, "  左贴板边: x=%.1f (期望-231)\n", g_game.p1.x);
        if (fabsf(g_game.p1.x + 231.0f) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  冷却中瞬移: p1.x=%.1f(期望0) mid=%d(期望0) p2.x=%.1f(期望-200)\n",
                g_game.p1.x, g_game.p1.lxhMid, g_game.p2.x);
        if (fabsf(g_game.p1.x) > 1.0f || g_game.p1.lxhMid != 0 ||
            fabsf(g_game.p2.x + 200.0f) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.lxhCd = 0.1f;
        for (int i = 0; i < 4; i++) step_once();
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  冷却结束: mid=%d(期望1)\n", g_game.p1.lxhMid);
        if (g_game.p1.lxhMid != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 3; i++) step_once();             

        
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "  P2选罗小黑: hasLXH=%d/%d\n", g_game.p1.hasLXH, g_game.p2.hasLXH);
        if (g_game.state != GS_PLAYING || g_game.p1.hasLXH != 0 || g_game.p2.hasLXH != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p1.x = -200; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.facing = 1;
        g_keyEdge[SDL_SCANCODE_KP_2] = 1; step_once();       
        fprintf(fp, "  P2按2: mid=%d(期望0)\n", g_game.p2.lxhMid);
        if (g_game.p2.lxhMid != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        for (int i = 0; i < 3; i++) step_once();
        fprintf(fp, "  P2小键盘1: p2.x=%.1f(期望220=100+120) p1.x=%.1f(期望-200)\n",
                g_game.p2.x, g_game.p1.x);
        if (fabsf(g_game.p2.x - 220.0f) > 1.0f || fabsf(g_game.p1.x + 200.0f) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p2.lxhCd = 0;                                 
        g_keyEdge[SDL_SCANCODE_1] = 1; step_once();
        fprintf(fp, "  P2主键盘1: mid=%d(期望1)\n", g_game.p2.lxhMid);
        if (g_game.p2.lxhMid != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 3; i++) step_once();             
    }

    
    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        g_game.p1.x = 100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 150; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        int hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  擦身斩: p2.hp=%d(受伤前%d, 扣1) p2.lxhStunT=%.2f(期望>0.25) mid=%d(期望1) 特效T=%.2f(期望>0.25)\n",
                g_game.p2.hp, hpB, g_game.p2.lxhStunT, g_game.p1.lxhMid, g_game.p2.lxhSlashT);
        if (g_game.p2.hp != hpB - 1 || g_game.p2.lxhStunT < 0.25f || g_game.p1.lxhMid != 1 ||
            g_game.p2.lxhSlashT < 0.25f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 2; i++) step_once();              
        render(); IMG_SavePNG(surf, "lxh_slash_fx.png");      

        
        float xS = g_game.p2.x;
        push_key(1, SDL_SCANCODE_RIGHT);
        for (int i = 0; i < 5; i++) step_once();
        push_key(0, SDL_SCANCODE_RIGHT);
        fprintf(fp, "  擦身斩定身: p2.x=%.1f(原%.1f, 应不动)\n", g_game.p2.x, xS);
        if (fabsf(g_game.p2.x - xS) > 0.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 8; i++) step_once();            
        fprintf(fp, "  擦身斩恢复: lxhStunT=%.2f(期望<=0)\n", g_game.p2.lxhStunT);
        if (g_game.p2.lxhStunT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        xS = g_game.p2.x;
        push_key(1, SDL_SCANCODE_RIGHT);
        for (int i = 0; i < 5; i++) step_once();
        push_key(0, SDL_SCANCODE_RIGHT);
        fprintf(fp, "  恢复后可动: p2.x=%.1f(大于%.1f)\n", g_game.p2.x, xS);
        if (g_game.p2.x <= xS) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    
    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        g_game.p1.x = 100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 150; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        int hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  擦身斩虚化带土: p2.hp=%d(期望%d不变) p1.curseT=%.2f(期望>0)\n",
                g_game.p2.hp, hpB, g_game.p1.curseT);
        if (g_game.p2.hp != hpB || g_game.p1.curseT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 3; i++) step_once();             
    }

    

    {
        int sword = 0, gun = 0, spear = 0, axe = 0, bad = 0;
        srand(7);                                             
        for (int i = 0; i < 100; i++) {
            g_game.p1.weapon = WPN_SPEAR;                     
            g_game.p1.weaponTime = 3.0f;                      
            lxh_weapon_roll(&g_game.p1);
            if (g_game.p1.weapon == WPN_SWORD)      sword++;
            else if (g_game.p1.weapon == WPN_GUN)   gun++;
            else if (g_game.p1.weapon == WPN_SPEAR) spear++;
            else if (g_game.p1.weapon == WPN_AXE)   axe++;
            else bad++;                                       
            if (g_game.p1.weaponTime < 9.9f) bad++;           
        }
        fprintf(fp, "  掷武器分布: 剑%d 枪%d 矛%d 斧%d 违规%d (四种都应>0，约35/25/25/15%%)\n",
                sword, gun, spear, axe, bad);
        if (sword <= 0 || gun <= 0 || spear <= 0 || axe <= 0 || bad > 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
    }

    



    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        render(); IMG_SavePNG(surf, "select_obito.png");     
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试24 带土神威: state=%d hasTobi=%d/%d (图标=%s glitch=%d/%d curse=%d/%d)\n",
                g_game.state, g_game.p1.hasTobi, g_game.p2.hasTobi,
                g_gfx.tobiIcon.tex ? "OK" : "",
                g_gfx.tobiGlitchN, TOBI_GLITCH_FRAMES, g_gfx.tobiCurseN, TOBI_CURSE_FRAMES);
        if (g_game.state != GS_PLAYING || g_game.p1.hasTobi != 1 || g_game.p2.hasTobi != 0 ||
            !g_gfx.tobiIcon.tex || g_gfx.tobiGlitchN != TOBI_GLITCH_FRAMES ||
            g_gfx.tobiCurseN != TOBI_CURSE_FRAMES) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 40; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  H无效: tobiT=%.2f(期望0)\n", g_game.p1.tobiT);
        if (g_game.p1.tobiT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  G虚化: tobiT=%.1f(期望3.5) cd=%.1f(期望12)\n", g_game.p1.tobiT, g_game.p1.tobiCd);
        if (g_game.p1.tobiT < 3.4f || g_game.p1.tobiCd < 11.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "tobi_glitch_fade0.png");  
        for (int i = 0; i < 12; i++) step_once();            
        render(); IMG_SavePNG(surf, "tobi_glitch.png");       

        
        g_game.p2.x = 14;                                     
        g_game.p2.facing = -1;
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();        
        for (int i = 0; i < 6; i++) step_once();              
        fprintf(fp, "  近战反诅咒: p1.hp=%d(期望17) p2.curseT=%.2f(期望>0)\n",
                g_game.p1.hp, g_game.p2.curseT);
        if (g_game.p1.hp != 17 || g_game.p2.curseT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 30; i++) step_once();             
        render(); IMG_SavePNG(surf, "tobi_curse.png");         

        

        float xBefore = g_game.p2.x;
        push_key(1, SDL_SCANCODE_LEFT);
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_LEFT);
        fprintf(fp, "  诅咒可移动: p2.x=%.1f(小于%.1f)\n", g_game.p2.x, xBefore);
        if (g_game.p2.x >= xBefore) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        g_game.p2.facing = 1;                                 
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();        
        fprintf(fp, "  诅咒可攻击: swingStep=%d(期望1)\n", g_game.p2.swingStep);
        if (g_game.p2.swingStep != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        

        g_game.p2.swingStep = 0; g_game.p2.swingNew = 0; g_game.p2.atkHit = 0;

        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();        
        fprintf(fp, "  诅咒禁技能: lxhMid=%d(期望0)\n", g_game.p2.lxhMid);
        if (g_game.p2.lxhMid != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "tobi_curse_lock.png");   

        for (int i = 0; i < 100; i++) step_once();            
        fprintf(fp, "  诅咒结束: curseT=%.2f(期望<=0)\n", g_game.p2.curseT);
        if (g_game.p2.curseT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        

        g_game.p1.x = 200.0f; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();        
        fprintf(fp, "  诅咒解除可技能: lxhMid=%d(期望1)\n", g_game.p2.lxhMid);
        if (g_game.p2.lxhMid != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 3; i++) step_once();              

        
        g_game.p1.tobiT = 0;                                  
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  冷却中虚化: tobiT=%.2f(期望0)\n", g_game.p1.tobiT);
        if (g_game.p1.tobiT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.tobiCd = 0.1f;
        for (int i = 0; i < 4; i++) step_once();
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  冷却结束: tobiT=%.1f(期望3.5)\n", g_game.p1.tobiT);
        if (g_game.p1.tobiT < 3.4f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.tobiT = 3.0f;                               
        g_game.p2.weapon = WPN_GUN;
        g_game.p2.weaponTime = 5.0f;
        g_game.p2.x = -200; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.facing = 1;
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();        
        for (int i = 0; i < 25; i++) step_once();             
        fprintf(fp, "  子弹反诅咒: p1.hp=%d(期望17) p2.curseT=%.2f(期望>0)\n",
                g_game.p1.hp, g_game.p2.curseT);
        if (g_game.p1.hp != 17 || g_game.p2.curseT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "  P2选带土: hasTobi=%d/%d\n", g_game.p1.hasTobi, g_game.p2.hasTobi);
        if (g_game.state != GS_PLAYING || g_game.p1.hasTobi != 0 || g_game.p2.hasTobi != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        fprintf(fp, "  P2小键盘1: tobiT=%.1f(期望3.5)\n", g_game.p2.tobiT);
        if (g_game.p2.tobiT < 3.4f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.tobiCd = 0; g_game.p2.tobiT = 0;
        g_keyEdge[SDL_SCANCODE_1] = 1; step_once();          
        fprintf(fp, "  P2主键盘1: tobiT=%.1f(期望3.5)\n", g_game.p2.tobiT);
        if (g_game.p2.tobiT < 3.4f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    




    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        render(); IMG_SavePNG(surf, "select_dio.png");       
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试25 迪奥时停: state=%d hasDIO=%d/%d (图标=%s slowed=%d/%d)\n",
                g_game.state, g_game.p1.hasDIO, g_game.p2.hasDIO,
                g_gfx.dioIcon.tex ? "OK" : "", g_gfx.dioSlowN, DIO_SLOW_FRAMES);
        if (g_game.state != GS_PLAYING || g_game.p1.hasDIO != 1 || g_game.p2.hasDIO != 0 ||
            !g_gfx.dioIcon.tex || g_gfx.dioSlowN != DIO_SLOW_FRAMES) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 40; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.facing = -1;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        fprintf(fp, "  H无效: p2.slowT=%.2f(期望0)\n", g_game.p2.slowT);
        if (g_game.p2.slowT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  G时停: p2.slowT=%.1f(期望4) dioCd=%.1f(期望14)\n",
                g_game.p2.slowT, g_game.p1.dioCd);
        if (g_game.p2.slowT < 3.9f || g_game.p1.dioCd < 13.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "dio_slow0.png");         

        
        float xBefore = g_game.p2.x;
        push_key(1, SDL_SCANCODE_LEFT);
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_LEFT);
        fprintf(fp, "  时停定身: p2.x=%.1f(原%.1f)\n", g_game.p2.x, xBefore);
        if (fabsf(g_game.p2.x - xBefore) > 0.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();        
        fprintf(fp, "  时停禁攻击: p2.swingStep=%d(期望0)\n", g_game.p2.swingStep);
        if (g_game.p2.swingStep != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_SPACE] = 1; step_once();       
        fprintf(fp, "  时停禁跳跃: p2.y=%.1f(期望%.1f)\n", g_game.p2.y, (float)GROUND_Y);
        if (fabsf(g_game.p2.y - GROUND_Y) > 1.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        float dxBefore = g_game.p1.x;
        push_key(1, SDL_SCANCODE_D);
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_D);
        fprintf(fp, "  施放者可动: p1.x=%.1f(大于%.1f)\n", g_game.p1.x, dxBefore);
        if (g_game.p1.x <= dxBefore) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 30; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        int hpBefore = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        for (int i = 0; i < 12; i++) step_once();            
        fprintf(fp, "  时停照常掉血: p2.hp=%d(受伤前%d, 扣1)\n", g_game.p2.hp, hpBefore);
        if (g_game.p2.hp >= hpBefore) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "dio_slow1.png");         

        
        for (int i = 0; i < 180; i++) step_once();           
        fprintf(fp, "  时停结束: p2.slowT=%.2f(期望<=0)\n", g_game.p2.slowT);
        if (g_game.p2.slowT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        xBefore = g_game.p2.x;
        push_key(1, SDL_SCANCODE_LEFT);
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_LEFT);
        fprintf(fp, "  解除后可动: p2.x=%.1f(小于%.1f)\n", g_game.p2.x, xBefore);
        if (g_game.p2.x >= xBefore) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  冷却中时停: p2.slowT=%.2f(期望0)\n", g_game.p2.slowT);
        if (g_game.p2.slowT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.dioCd = 0.1f;
        for (int i = 0; i < 4; i++) step_once();
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        fprintf(fp, "  冷却结束: p2.slowT=%.1f(期望4)\n", g_game.p2.slowT);
        if (g_game.p2.slowT < 3.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.slowT = 0;                                  

        
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "  P2选迪奥: hasDIO=%d/%d\n", g_game.p1.hasDIO, g_game.p2.hasDIO);
        if (g_game.state != GS_PLAYING || g_game.p1.hasDIO != 0 || g_game.p2.hasDIO != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p1.x = -200; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        fprintf(fp, "  P2小键盘1: p1.slowT=%.1f(期望4)\n", g_game.p1.slowT);
        if (g_game.p1.slowT < 3.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.slowT = 0; g_game.p2.dioCd = 0;
        g_keyEdge[SDL_SCANCODE_1] = 1; step_once();          
        fprintf(fp, "  P2主键盘1: p1.slowT=%.1f(期望4)\n", g_game.p1.slowT);
        if (g_game.p1.slowT < 3.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    




    {
        start_select();
        for (int i = 0; i < 4; i++) { g_keyEdge[SDL_SCANCODE_D] = 1; step_once(); }  
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        render(); IMG_SavePNG(surf, "select_eren.png");      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试26 艾伦巨人: state=%d hasELN=%d/%d (图标=%s 记号=%s 拳头=%s rage=%d/%d boom=%d/%d blunt=%d/%d)\n",
                g_game.state, g_game.p1.hasELN, g_game.p2.hasELN,
                g_gfx.elnIcon.tex ? "OK" : "", g_gfx.elnMark.tex ? "OK" : "",
                g_gfx.elnFist.tex ? "OK" : "",
                g_gfx.elnRageN, ELN_RAGE_FRAMES, g_gfx.elnBoomN, ELN_BOOM_FRAMES,
                g_gfx.elnBluntN, ELN_BLUNT_FRAMES);
        if (g_game.state != GS_PLAYING || g_game.p1.hasELN != 1 || g_game.p2.hasELN != 0 ||
            !g_gfx.elnIcon.tex || !g_gfx.elnMark.tex || !g_gfx.elnFist.tex ||
            g_gfx.elnRageN != ELN_RAGE_FRAMES || g_gfx.elnBoomN != ELN_BOOM_FRAMES ||
            g_gfx.elnBluntN != ELN_BLUNT_FRAMES) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 200; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_G] = 1;
        push_key(1, SDL_SCANCODE_G);
        step_once();                                           
        fprintf(fp, "  长按蓄力: chargeT=%.2f(期望>0)\n", g_game.p1.elnChargeT);
        if (g_game.p1.elnChargeT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        float xBefore = g_game.p1.x;
        push_key(1, SDL_SCANCODE_A);                           
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_A);
        render(); IMG_SavePNG(surf, "eren_charge.png");         
        fprintf(fp, "  蓄力站桩: p1.x=%.1f(原%.1f)\n", g_game.p1.x, xBefore);
        if (fabsf(g_game.p1.x - xBefore) > 0.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();            
        fprintf(fp, "  蓄力禁攻击: swingStep=%d(期望0)\n", g_game.p1.swingStep);
        if (g_game.p1.swingStep != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 66; i++) step_once();              
        fprintf(fp, "  蓄满一层: marks=%d(期望1) chargeT=%.2f(期望<=0)\n",
                g_game.p1.elnMarks, g_game.p1.elnChargeT);
        if (g_game.p1.elnMarks != 1 || g_game.p1.elnChargeT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 30; i++) step_once();              
        fprintf(fp, "  蓄满不再涨: marks=%d(期望1)\n", g_game.p1.elnMarks);
        if (g_game.p1.elnMarks != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        push_key(0, SDL_SCANCODE_G);

        
        g_keyEdge[SDL_SCANCODE_G] = 1;
        push_key(1, SDL_SCANCODE_G);
        step_once();
        for (int i = 0; i < 30; i++) step_once();              
        push_key(0, SDL_SCANCODE_G);
        step_once();
        fprintf(fp, "  松手作废: chargeT=%.2f(期望0) marks=%d(期望1)\n",
                g_game.p1.elnChargeT, g_game.p1.elnMarks);
        if (g_game.p1.elnChargeT > 0 || g_game.p1.elnMarks != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_G] = 1;
        push_key(1, SDL_SCANCODE_G);
        step_once();
        for (int i = 0; i < 76; i++) step_once();              
        push_key(0, SDL_SCANCODE_G);
        g_keyEdge[SDL_SCANCODE_G] = 1;
        push_key(1, SDL_SCANCODE_G);
        step_once();
        for (int i = 0; i < 76; i++) step_once();              
        push_key(0, SDL_SCANCODE_G);
        fprintf(fp, "  蓄满3个: marks=%d(期望3)\n", g_game.p1.elnMarks);
        if (g_game.p1.elnMarks != 3) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "eren_marks.png");          
        g_keyEdge[SDL_SCANCODE_G] = 1;
        push_key(1, SDL_SCANCODE_G);
        step_once();
        fprintf(fp, "  满3后再蓄: chargeT=%.2f(期望0)\n", g_game.p1.elnChargeT);
        if (g_game.p1.elnChargeT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        push_key(0, SDL_SCANCODE_G);

        
        g_game.p1.elnMarks = 0; g_game.p1.vx = 0;
        push_key(1, SDL_SCANCODE_D);
        step_once();
        float v0 = g_game.p1.vx;
        push_key(0, SDL_SCANCODE_D);
        g_game.p1.vx = 0; g_game.p1.elnMarks = 3;
        push_key(1, SDL_SCANCODE_D);
        step_once();
        float v3 = g_game.p1.vx;
        push_key(0, SDL_SCANCODE_D);
        g_game.p1.vx = 0; g_game.p1.elnMarks = 2;
        fprintf(fp, "  移速buff: v0=%.2f v3=%.2f(期望约1.6倍)\n", v0, v3);
        if (v3 < v0 * 1.3f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.elnChargeT = 1.0f;
        hurt(&g_game.p1, &g_game.p2, 1);
        fprintf(fp, "  被打断清零: chargeT=%.2f(期望0)\n", g_game.p1.elnChargeT);
        if (g_game.p1.elnChargeT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.stunT = 0; g_game.p1.landInvT = 0; g_game.p1.knocked = 0;  

        

        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1; g_game.p1.elnMarks = 2;
        g_game.p2.x = 0; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        int hpBefore = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  放巨人拳: marks=%d(期望0) bluntT=%.2f(期望>0预告) fistT=%.2f(期望0延迟)\n",
                g_game.p1.elnMarks, g_game.p1.elnBluntT, g_game.p1.elnFistT);
        if (g_game.p1.elnMarks != 0 || g_game.p1.elnBluntT <= 0 || g_game.p1.elnFistT > 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "eren_blunt.png");           
        for (int i = 0; i < 10; i++) step_once();               
        fprintf(fp, "  预告后出拳: fistT=%.2f(期望>0)\n", g_game.p1.elnFistT);
        if (g_game.p1.elnFistT <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "eren_fist.png");           
        for (int i = 0; i < 18; i++) step_once();              
        fprintf(fp, "  拳头命中: p2.hp=%d(受伤前%d, 扣5) p2.y=%.1f(期望>地面+8被击飞) boomT=%.1f(期望>0)\n",
                g_game.p2.hp, hpBefore, g_game.p2.y, g_game.p1.elnBoomT);
        if (g_game.p2.hp != hpBefore - 5 || g_game.p2.y <= GROUND_Y + 8.0f ||
            g_game.p1.elnBoomT <= 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "eren_boom.png");           

        
        g_game.p1.x = -100; g_game.p1.elnMarks = 2;
        g_game.p2.x = 40; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        hpBefore = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();            
        g_game.p2.x = 100;                                     
        for (int i = 0; i < 28; i++) step_once();
        fprintf(fp, "  躲开拳头: p2.hp=%d(原%d) marks=%d(期望0)\n",
                g_game.p2.hp, hpBefore, g_game.p1.elnMarks);
        if (g_game.p2.hp != hpBefore || g_game.p1.elnMarks != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.elnMarks = 2;
        g_game.p2.x = -150;                                    
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  身后不出拳: marks=%d(期望2)\n", g_game.p1.elnMarks);
        if (g_game.p1.elnMarks != 2) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.elnChargeT = 1.0f;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();
        fprintf(fp, "  蓄力中禁放拳: marks=%d(期望2) fistT=%.2f(期望0)\n",
                g_game.p1.elnMarks, g_game.p1.elnFistT);
        if (g_game.p1.elnMarks != 2 || g_game.p1.elnFistT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.elnChargeT = 0;
        g_game.p1.curseT = 3.0f;
        g_keyEdge[SDL_SCANCODE_G] = 1;
        push_key(1, SDL_SCANCODE_G);
        step_once();
        push_key(0, SDL_SCANCODE_G);
        fprintf(fp, "  被诅咒禁蓄力: chargeT=%.2f(期望0)\n", g_game.p1.elnChargeT);
        if (g_game.p1.elnChargeT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.curseT = 0;
        g_game.p1.elnChargeT = 1.0f;
        g_game.p1.slowT = 2.0f;                                
        for (int i = 0; i < 30; i++) step_once();
        fprintf(fp, "  被时停蓄力冻结: chargeT=%.2f(期望1.0)\n", g_game.p1.elnChargeT);
        if (fabsf(g_game.p1.elnChargeT - 1.0f) > 0.01f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p1.slowT = 0; g_game.p1.elnChargeT = 0;

        
        start_select();
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();           
        for (int i = 0; i < 4; i++) { g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once(); }  
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();        
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "  P2选艾伦: hasELN=%d/%d\n", g_game.p1.hasELN, g_game.p2.hasELN);
        if (g_game.state != GS_PLAYING || g_game.p1.hasELN != 0 || g_game.p2.hasELN != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.facing = -1;                                 
        g_keyEdge[SDL_SCANCODE_KP_1] = 1;
        push_key(1, SDL_SCANCODE_KP_1);
        step_once();
        for (int i = 0; i < 76; i++) step_once();
        push_key(0, SDL_SCANCODE_KP_1);
        fprintf(fp, "  P2长按小键盘1: marks=%d(期望1)\n", g_game.p2.elnMarks);
        if (g_game.p2.elnMarks != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.elnMarks = 2;
        hpBefore = g_game.p1.hp;
        g_keyEdge[SDL_SCANCODE_KP_2] = 1; step_once();        
        for (int i = 0; i < 28; i++) step_once();
        fprintf(fp, "  P2小键盘2放拳: p1.hp=%d(受伤前%d, 扣5) marks=%d(期望0)\n",
                g_game.p1.hp, hpBefore, g_game.p2.elnMarks);
        if (g_game.p1.hp != hpBefore - 5 || g_game.p2.elnMarks != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    




    {
        start_select();
        for (int i = 0; i < 5; i++) { g_keyEdge[SDL_SCANCODE_D] = 1; step_once(); }  
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        render(); IMG_SavePNG(surf, "select_rudy.png");      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试27 鲁迪乌斯: state=%d hasRDW=%d/%d (图标=%s orb=%d/%d ice=%d/%d frozen=%d/%d rune=%d/%d)\n",
                g_game.state, g_game.p1.hasRDW, g_game.p2.hasRDW,
                g_gfx.rdwIcon.tex ? "OK" : "",
                g_gfx.rdwOrbN, RDW_ORB_FRAMES, g_gfx.rdwIceN, RDW_ICE_FRAMES,
                g_gfx.rdwFrozenN, RDW_FROZEN_FRAMES, g_gfx.rdwRuneN, RDW_RUNE_FRAMES);
        if (g_game.state != GS_PLAYING || g_game.p1.hasRDW != 1 || g_game.p2.hasRDW != 0 ||
            !g_gfx.rdwIcon.tex || g_gfx.rdwOrbN != RDW_ORB_FRAMES ||
            g_gfx.rdwIceN != RDW_ICE_FRAMES || g_gfx.rdwFrozenN != RDW_FROZEN_FRAMES ||
            g_gfx.rdwRuneN != RDW_RUNE_FRAMES) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();
        render(); IMG_SavePNG(surf, "rudy_orb.png");          
        int orbIdx = (g_game.p1.rdwOrbs[0].active) ? 0 : 1;
        fprintf(fp, "  G放水球: active=%d x=%.1f(期望-20) y=%.1f(期望%.0f) cd=%.1f(期望8) castT=%.1f(期望>0)\n",
                g_game.p1.rdwOrbs[orbIdx].active, g_game.p1.rdwOrbs[orbIdx].x,
                g_game.p1.rdwOrbs[orbIdx].y, GROUND_Y + RDW_ORB_FLOAT,
                g_game.p1.rdwCd, g_game.p1.rdwCastT);
        if (!g_game.p1.rdwOrbs[orbIdx].active ||
            fabsf(g_game.p1.rdwOrbs[orbIdx].x - (-20.0f)) > 1.0f ||
            fabsf(g_game.p1.rdwOrbs[orbIdx].y - (GROUND_Y + RDW_ORB_FLOAT)) > 1.0f ||
            g_game.p1.rdwCd <= 7.9f || g_game.p1.rdwCastT <= 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        
        float xB = g_game.p1.x;
        push_key(1, SDL_SCANCODE_D);
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_D);
        fprintf(fp, "  硬直站桩: p1.x=%.1f(原%.1f)\n", g_game.p1.x, xB);
        if (fabsf(g_game.p1.x - xB) > 0.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p2.x = -105; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.facing = 1;
        g_game.p2.weapon = WPN_SPEAR; g_game.p2.weaponTime = 5.0f;
        int hpC = g_game.p1.hp;
        float xC = g_game.p1.x, yC = g_game.p1.y;
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();
        for (int i = 0; i < 8; i++) step_once();
        fprintf(fp, "  硬直钉在法阵: p1.hp=%d(受伤前%d, 扣2) x=%.1f(原%.1f) y=%.1f(原%.1f)\n",
                g_game.p1.hp, hpC, g_game.p1.x, xC, g_game.p1.y, yC);
        if (g_game.p1.hp >= hpC || fabsf(g_game.p1.x - xC) > 0.5f ||
            fabsf(g_game.p1.y - yC) > 0.5f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        for (int i = 0; i < 60; i++) step_once();            
        g_game.p2.x = -20; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        int hpB = g_game.p2.hp;
        step_once();
        fprintf(fp, "  水球炸开: p2.hp=%d(受伤前%d, 扣2) slowT=%.1f(期望5) 球active=%d(期望0)\n",
                g_game.p2.hp, hpB, g_game.p2.rdwSlowT, g_game.p1.rdwOrbs[orbIdx].active);
        if (g_game.p2.hp != hpB - 2 || g_game.p2.rdwSlowT <= 4.5f ||
            g_game.p1.rdwOrbs[orbIdx].active) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        
        g_game.p2.x = -150; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.stunT = 0; g_game.p2.landInvT = 0; g_game.p2.knocked = 0;  
        push_key(1, SDL_SCANCODE_RIGHT);
        step_once();
        float vSlow = g_game.p2.vx;
        push_key(0, SDL_SCANCODE_RIGHT);
        g_game.p2.vx = 0; g_game.p2.rdwSlowT = 0;
        push_key(1, SDL_SCANCODE_RIGHT);
        step_once();
        float vNorm = g_game.p2.vx;
        push_key(0, SDL_SCANCODE_RIGHT);
        g_game.p2.vx = 0;
        fprintf(fp, "  减速20%%: vSlow=%.2f vNorm=%.2f\n", vSlow, vNorm);
        if (vSlow >= vNorm * 0.95f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        

        g_game.p1.rdwCd = 0;                                 
        g_game.p1.rdwCastT = 0;
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        g_game.p1.rdwCd = 0;                                 
        g_game.p1.rdwCastT = 0;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        int cnt = 0;
        for (int i = 0; i < RDW_ORB_MAX; i++) if (g_game.p1.rdwOrbs[i].active) cnt++;
        fprintf(fp, "  多球共存: 场上球=%d(期望2)\n", cnt);
        if (cnt != 2) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < RDW_ORB_MAX; i++)                
            if (g_game.p1.rdwOrbs[i].active) g_game.p1.rdwOrbs[i].t = 0.03f;
        hpB = g_game.p2.hp;                                  
        for (int i = 0; i < 3; i++) step_once();
        cnt = 0;
        for (int i = 0; i < RDW_ORB_MAX; i++) if (g_game.p1.rdwOrbs[i].active) cnt++;
        fprintf(fp, "  到点自动炸: 场上球=%d(期望0) p2.hp=%d(原%d, 无伤害)\n", cnt, g_game.p2.hp, hpB);
        if (cnt != 0 || g_game.p2.hp != hpB) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.rdwCd = 0; g_game.p1.rdwCastT = 0;
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = -20; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.frozenT = 0;
        hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        render(); IMG_SavePNG(surf, "rudy_ice.png");          
        fprintf(fp, "  H放冰刺: iceT=%.1f(期望5) iceX=%.1f(期望-90) cd=%.1f(期望8)\n",
                g_game.p1.rdwIceT, g_game.p1.rdwIceX, g_game.p1.rdwCd);
        if (g_game.p1.rdwIceT <= 4.5f || fabsf(g_game.p1.rdwIceX - (-90.0f)) > 1.0f ||
            g_game.p1.rdwCd <= 7.9f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        step_once();                                          
        fprintf(fp, "  冰刺冻结: p2.hp=%d(受伤前%d, 扣2) frozenT=%.1f(期望3)\n",
                g_game.p2.hp, hpB, g_game.p2.frozenT);
        if (g_game.p2.hp != hpB - 2 || g_game.p2.frozenT <= 2.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "rudy_frozen.png");        
        
        g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        float xF = g_game.p2.x;
        push_key(1, SDL_SCANCODE_RIGHT);
        g_keyEdge[SDL_SCANCODE_DOWN] = 1;
        for (int i = 0; i < 10; i++) step_once();
        push_key(0, SDL_SCANCODE_RIGHT);
        fprintf(fp, "  冻结定身: p2.x=%.1f(原%.1f) swingStep=%d(期望0)\n",
                g_game.p2.x, xF, g_game.p2.swingStep);
        if (fabsf(g_game.p2.x - xF) > 0.5f || g_game.p2.swingStep != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        
        g_game.p1.x = -40; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1; g_game.p1.rdwCastT = 0;
        g_game.p1.weapon = WPN_SPEAR; g_game.p1.weaponTime = 5.0f;
        g_game.p2.x = -20; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        hpB = g_game.p2.hp;
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        for (int i = 0; i < 8; i++) step_once();
        fprintf(fp, "  冻结可被打: p2.hp=%d(受伤前%d, 应扣矛2)\n", g_game.p2.hp, hpB);
        if (g_game.p2.hp >= hpB) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.rdwIceT = 3.0f;                    
        g_game.p2.x = -105; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.frozenT = 0;
        hpB = g_game.p2.hp;
        step_once();
        fprintf(fp, "  区外不冻: p2.hp=%d(原%d) frozenT=%.1f(期望<=0)\n",
                g_game.p2.hp, hpB, g_game.p2.frozenT);
        if (g_game.p2.hp != hpB || g_game.p2.frozenT > 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "rudy_ice_hold.png");    

        
        g_game.p1.rdwCd = 0; g_game.p1.rdwCastT = 0;
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = -140; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.frozenT = 0;
        g_keyEdge[SDL_SCANCODE_H] = 1; step_once();          
        hpB = g_game.p2.hp;
        push_key(1, SDL_SCANCODE_RIGHT);
        for (int i = 0; i < 20; i++) step_once();             
        push_key(0, SDL_SCANCODE_RIGHT);
        fprintf(fp, "  走动进入冻: p2.x=%.1f frozenT=%.1f(期望>0) hp=%d(原%d, 扣2)\n",
                g_game.p2.x, g_game.p2.frozenT, g_game.p2.hp, hpB);
        if (g_game.p2.frozenT <= 0 || g_game.p2.hp != hpB - 2) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.rdwCastT = 0;
        g_game.p1.x = -100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 150; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.frozenT = 0;
        int orbN0 = 0;
        for (int i = 0; i < RDW_ORB_MAX; i++) if (g_game.p1.rdwOrbs[i].active) orbN0++;
        g_keyEdge[SDL_SCANCODE_G] = 1; step_once();          
        int orbN1 = 0;
        for (int i = 0; i < RDW_ORB_MAX; i++) if (g_game.p1.rdwOrbs[i].active) orbN1++;
        fprintf(fp, "  冷却中G无效: 球数 %d->%d(期望不变) cd=%.1f(期望>0)\n", orbN0, orbN1, g_game.p1.rdwCd);
        if (orbN0 != orbN1 || g_game.p1.rdwCd <= 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        start_select();
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        for (int i = 0; i < 5; i++) { g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once(); }  
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();        
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "  P2选鲁迪乌斯: hasRDW=%d/%d\n", g_game.p1.hasRDW, g_game.p2.hasRDW);
        if (g_game.state != GS_PLAYING || g_game.p1.hasRDW != 0 || g_game.p2.hasRDW != 1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p1.x = -150; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.facing = -1;                                
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();        
        int i2 = (g_game.p2.rdwOrbs[0].active) ? 0 : 1;
        fprintf(fp, "  P2小键盘1水球: active=%d x=%.1f(期望20)\n",
                g_game.p2.rdwOrbs[i2].active, g_game.p2.rdwOrbs[i2].x);
        if (!g_game.p2.rdwOrbs[i2].active || fabsf(g_game.p2.rdwOrbs[i2].x - 20.0f) > 1.0f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.p2.rdwCd = 0; g_game.p2.rdwCastT = 0;
        g_keyEdge[SDL_SCANCODE_KP_2] = 1; step_once();        
        fprintf(fp, "  P2小键盘2冰刺: iceT=%.1f(期望>0) iceX=%.1f(期望10) iceDir=%d(期望-1)\n",
                g_game.p2.rdwIceT, g_game.p2.rdwIceX, g_game.p2.rdwIceDir);
        if (g_game.p2.rdwIceT <= 4.5f || fabsf(g_game.p2.rdwIceX - 10.0f) > 1.0f ||
            g_game.p2.rdwIceDir != -1) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 40; i++) step_once();             
        render(); IMG_SavePNG(surf, "rudy_ice_flip.png");     
    }

    
    {
        g_game.item.type = ITEM_HP; g_game.item.delay = 0;
        g_game.item.spawnT = ITEM_POP_TIME;                   
        g_game.item.animT = 0;
        g_game.item.x = 200; g_game.item.y = GROUND_Y;
        g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
        int hpB = g_game.p1.hp;
        step_once();                                          
        fprintf(fp, "测试28 血瓶心特效: 回血 %d->%d(期望+2) 重生type=%d(期望1~4) 延迟=%.1f(期望3~6)\n",
                hpB, g_game.p1.hp, g_game.item.type, g_game.item.delay);
        if (g_game.p1.hp != hpB + 2 || g_game.item.type < ITEM_HP ||
            g_game.item.type > ITEM_GUN ||
            g_game.item.delay < 3.0f || g_game.item.delay > 6.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        
        fprintf(fp, "  魅惑爱心: charmT=%.2f (期望>2.0)\n", g_game.p1.charmT);
        if (g_game.p1.charmT <= 2.0f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        float at0 = g_game.item.animT;                        
        
        g_game.item.delay = 0; g_game.item.spawnT = ITEM_POP_TIME;
        g_game.item.type = ITEM_HP;
        g_game.item.x = -150; g_game.item.y = GROUND_Y;
        g_game.p1.x = 200; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_game.p2.x = 100; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = 0;
        for (int i = 0; i < 10; i++) step_once();
        fprintf(fp, "  心动画推进: %.3f -> %.3f (期望递增)\n", at0, g_game.item.animT);
        if (g_game.item.animT <= at0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        
        g_game.p2.rdwIceT = 0;
        for (int i = 0; i < RDW_ORB_MAX; i++) g_game.p2.rdwOrbs[i].active = 0;
        g_game.p1.rdwCastT = 0;
        g_game.p2.rdwCastT = 0;
        render(); IMG_SavePNG(surf, "heart_pickup.png");      
        
        g_game.p1.charmT = 1.0f;
        render(); IMG_SavePNG(surf, "heart_charm.png");
    }

    

    {
        g_game.state = GS_PLAYING;                 
        
        int kpos_ok = 0;
        if (g_game.key.y == GROUND_Y) {
            kpos_ok = (g_game.key.x >= -230.0f && g_game.key.x <= 230.0f);
        } else {
            for (int j = 0; j < PLATFORM_COUNT; j++)
                if (g_game.key.x >= PLATFORMS[j].x1 && g_game.key.x <= PLATFORMS[j].x2 &&
                    g_game.key.y == PLATFORMS[j].top) kpos_ok = 1;
        }
        fprintf(fp, "测试29 钥匙位: type=%d(期望5) x=%.1f y=%.1f 位置=%s delay=%.1f(期望0~15倒计时中)\n",
                g_game.key.type, g_game.key.x, g_game.key.y, kpos_ok ? "合法" : "非法",
                g_game.key.delay);
        if (g_game.key.type != ITEM_KEY || !kpos_ok ||
            g_game.key.delay < 0 || g_game.key.delay > KEY_DELAY + 0.1f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.key.delay = 0; g_game.key.spawnT = ITEM_POP_TIME;
        g_game.key.animT = 0.5f;
        g_game.key.x = 100; g_game.key.y = GROUND_Y;
        g_game.p1.x = -150; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = 0;
        g_game.p2.x = 210; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = 0;
        render(); IMG_SavePNG(surf, "key_glint.png");

        
        g_game.p1.keys = 0; g_game.p2.keys = 0;
        g_game.p1.weapon = WPN_SWORD; g_game.p1.weaponTime = 0;
        int hpB2 = g_game.p1.hp;
        g_game.key.delay = 0; g_game.key.spawnT = ITEM_POP_TIME;
        g_game.key.x = 150; g_game.key.y = GROUND_Y;
        g_game.p1.x = 150; g_game.p1.y = GROUND_Y;
        step_once();                               
        fprintf(fp, "  拾取: keys=%d(期望1) weapon=%d(期望1剑不变) hp=%d(期望%d不变) 重生delay=%.1f(期望15) exclaimT=%.2f(期望>0)\n",
                g_game.p1.keys, g_game.p1.weapon, g_game.p1.hp, hpB2, g_game.key.delay,
                g_game.p1.exclaimT);
        if (g_game.p1.keys != 1 || g_game.p1.weapon != WPN_SWORD ||
            g_game.p1.hp != hpB2 || fabsf(g_game.key.delay - KEY_DELAY) > 0.1f ||
            g_game.p1.exclaimT <= 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_game.p1.exclaimT = EXCLAIM_DUR - 0.2f;
        g_game.p1.x = 100; g_game.p2.x = 210;
        render(); IMG_SavePNG(surf, "key_exclaim.png");

        
        g_game.p1.keys = 2;
        render(); IMG_SavePNG(surf, "hud_keys.png");

        
        g_game.key.delay = 0; g_game.key.spawnT = ITEM_POP_TIME;
        g_game.key.x = 150; g_game.key.y = GROUND_Y;
        g_game.p1.x = 150; g_game.p1.y = GROUND_Y;
        step_once();
        fprintf(fp, "  三把获胜: state=%d(期望%d战斗) winner=%d(期望1) winBy=%d(期望1) keyWinT=%.2f(期望>0)\n",
                (int)g_game.state, (int)GS_PLAYING, g_game.winner, g_game.winBy, g_game.keyWinT);
        if (g_game.state != GS_PLAYING || g_game.winner != 1 || g_game.winBy != 1 ||
            g_game.keyWinT <= 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        for (int i = 0; i < EXCLAIM_FRAMES + 3; i++) step_once();
        fprintf(fp, "  特效播完转场: state=%d(期望%d) overAdv=%d(期望0) irisFrame=%d(期望>0已开始转场)\n",
                (int)g_game.state, (int)GS_GAMEOVER, g_game.overAdv, g_game.irisFrame);
        if (g_game.state != GS_GAMEOVER || g_game.overAdv != 0 || g_game.irisFrame <= 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_game.overAdv = 0; g_game.irisFrame = 0;
        g_game.irisFrame = 20;
        render(); IMG_SavePNG(surf, "iris_close.png");
        g_game.irisFrame = 40;
        render(); IMG_SavePNG(surf, "iris_open.png");

        
        g_game.irisFrame = 0;
        for (int i = 0; i < IRIS_FRAMES + 3; i++) step_once();
        fprintf(fp, "  iris播完接黑屏: overAdv=%d(期望1) irisFrame=%d(期望%d)\n",
                g_game.overAdv, g_game.irisFrame, IRIS_FRAMES);
        if (g_game.overAdv != 1 || g_game.irisFrame != IRIS_FRAMES) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "gameover_black.png");  

        
        g_game.overAdv = 0; g_game.irisFrame = 5;
        g_keyEdge[SDL_SCANCODE_SPACE] = 1;
        step_once();
        fprintf(fp, "  空格跳过转场: overAdv=%d(期望1) state=%d(期望%d)\n",
                g_game.overAdv, (int)g_game.state, (int)GS_GAMEOVER);
        if (g_game.overAdv != 1 || g_game.state != GS_GAMEOVER) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
    }

    

    {
        int ok = 1;
        for (int pi = 0; pi < 2; pi++) {
            if (!g_pgfx[pi].hpBar.tex) ok = 0;
            for (int f = 0; f < MAX_HP + 1; f++)
                if (!g_pgfx[pi].hpFill[f].tex) ok = 0;
        }
        fprintf(fp, "测试30 原版血条素材: 外框+填充条0~%d 全部加载=%s\n", MAX_HP, ok ? "是" : "否");
        if (!ok) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.state = GS_PLAYING;
        g_game.p1.hp = 8; g_game.p2.hp = 17;
        g_game.p1.keys = 0; g_game.p2.keys = 0;
        render(); IMG_SavePNG(surf, "hp_bar_original.png");
        
        g_game.p1.hp = 0; g_game.p2.hp = 2;
        render(); IMG_SavePNG(surf, "hp_bar_low.png");
    }

    


    {
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();      
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        fprintf(fp, "测试31 迪奥被动回血: state=%d hasDIO=%d/%d\n",
                g_game.state, g_game.p1.hasDIO, g_game.p2.hasDIO);
        if (g_game.state != GS_PLAYING || g_game.p1.hasDIO != 1 || g_game.p2.hasDIO != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        g_game.item.delay = 9999.0f; g_game.key.delay = 9999.0f;   

        
        g_game.p1.hp = 10; g_game.p2.hp = 10;
        g_game.p1.dioRegenT = 0;
        for (int i = 0; i < 301; i++) step_once();           
        fprintf(fp, "  10秒回1血: p1.hp=%d(期望11) p2.hp=%d(期望10不变)\n",
                g_game.p1.hp, g_game.p2.hp);
        if (g_game.p1.hp != 11 || g_game.p2.hp != 10) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.hp = 10; g_game.p1.dioRegenT = 0;
        for (int i = 0; i < 150; i++) step_once();           
        fprintf(fp, "  5秒不加: p1.hp=%d(期望10)\n", g_game.p1.hp);
        if (g_game.p1.hp != 10) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 200; i++) step_once();           
        fprintf(fp, "  跨10秒+1: p1.hp=%d(期望11)\n", g_game.p1.hp);
        if (g_game.p1.hp != 11) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p1.hp = 17; g_game.p1.dioRegenT = 0;
        for (int i = 0; i < 305; i++) step_once();           
        fprintf(fp, "  满血不加: p1.hp=%d(期望17)\n", g_game.p1.hp);
        if (g_game.p1.hp != 17) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        start_select();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();          
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_RIGHT] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        for (int i = 0; i < 200; i++) { step_once(); if (g_game.state == GS_PLAYING) break; }
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 40; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p1.hp = 10; g_game.p2.hp = 10;
        g_game.p1.dioRegenT = 0; g_game.p2.dioRegenT = 0;
        g_game.item.delay = 9999.0f; g_game.key.delay = 9999.0f;
        g_keyEdge[SDL_SCANCODE_KP_1] = 1; step_once();       
        fprintf(fp, "  P2时停P1: p1.slowT=%.1f(期望≈4)\n", g_game.p1.slowT);
        if (g_game.p1.slowT < 3.9f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 301; i++) step_once();           
        fprintf(fp, "  时停中照常回血: p1.hp=%d(期望11) p2.hp=%d(期望11) slowT=%.1f(期望<=0)\n",
                g_game.p1.hp, g_game.p2.hp, g_game.p1.slowT);
        if (g_game.p1.hp != 11 || g_game.p2.hp != 11 || g_game.p1.slowT > 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
    }

    
    {
        reset_game(); input_clear_queue();
        
        g_game.roundT = 0.02f;               
        g_game.p1.hp = 10; g_game.p2.hp = 10;
        step_once();
        fprintf(fp, "测试32 血同加时: roundT=%.1f(期望≈30) state=%d(期望2仍在战斗)\n",
                g_game.roundT, (int)g_game.state);
        if (g_game.roundT < 29.5f || g_game.state != GS_PLAYING) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        
        g_game.roundT = 0.02f;
        g_game.p1.hp = 12; g_game.p2.hp = 10;
        step_once();
        fprintf(fp, "  P1血多胜: state=%d(期望%d) winner=%d(期望1) winBy=%d(期望2)\n",
                (int)g_game.state, (int)GS_GAMEOVER, g_game.winner, g_game.winBy);
        if (g_game.state != GS_GAMEOVER || g_game.winner != 1 || g_game.winBy != 2) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        
        reset_game(); input_clear_queue();
        g_game.roundT = 0.02f;
        g_game.p1.hp = 8; g_game.p2.hp = 10;
        step_once();
        fprintf(fp, "  P2血多胜: state=%d(期望%d) winner=%d(期望2) winBy=%d(期望2)\n",
                (int)g_game.state, (int)GS_GAMEOVER, g_game.winner, g_game.winBy);
        if (g_game.state != GS_GAMEOVER || g_game.winner != 2 || g_game.winBy != 2) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        for (int i = 0; i < 20; i++) step_once();        
        render(); IMG_SavePNG(surf, "time_up.png");      
    }

    


    {
        reset_game(); input_clear_queue();
        g_game.p1.x = 100; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p2.x = 110; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.hp = 1; g_game.p2.hurtT = 0;
        hurt(&g_game.p2, &g_game.p1, 1);                 
        fprintf(fp, "测试33 KO慢放: state=%d(期望%d) winner=%d(期望1) winBy=%d(期望0) slowT=%.2f(期望>0) p2.hp=%d(期望0)\n",
                (int)g_game.state, (int)GS_SLOWMO, g_game.winner, g_game.winBy,
                g_game.slowT, g_game.p2.hp);
        if (g_game.state != GS_SLOWMO || g_game.winner != 1 || g_game.winBy != 0 ||
            g_game.slowT <= 0 || g_game.p2.hp != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        fprintf(fp, "  慢放冻结输入: p1.swingStep=%d(期望0) p2.swingStep=%d(期望0)\n",
                g_game.p1.swingStep, g_game.p2.swingStep);
        if (g_game.p1.swingStep != 0 || g_game.p2.swingStep != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        int hpA = g_game.p1.hp;
        hurt(&g_game.p1, &g_game.p2, 1);
        fprintf(fp, "  慢放屏蔽伤害: p1.hp=%d(期望%d不变)\n", g_game.p1.hp, hpA);
        if (g_game.p1.hp != hpA) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.slowT = 0.001f;
        step_once();
        fprintf(fp, "  慢放接结束: state=%d(期望%d) winBy=%d(期望0) overAdv=%d(期望0)\n",
                (int)g_game.state, (int)GS_GAMEOVER, g_game.winBy, g_game.overAdv);
        if (g_game.state != GS_GAMEOVER || g_game.winBy != 0 || g_game.overAdv != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");
        step_once();                                     
        fprintf(fp, "  iris衔接: irisFrame=%d(期望1)\n", g_game.irisFrame);
        if (g_game.irisFrame != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "ko_slowmo.png");    

        

        reset_game(); input_clear_queue();
        g_game.p2.hasDIO = 1;
        g_game.p2.hp = 1; g_game.p2.hurtT = 0;
        g_game.p2.dioRegenT = DIO_REGEN - 0.01f;         
        hurt(&g_game.p2, &g_game.p1, 1);                 
        for (int i = 0; i < 10; i++) step_once();        
        fprintf(fp, "  慢放冻结回血: p2.hp=%d(期望0) dioRegenT=%.3f(期望%.3f不变) state=%d(期望%d)\n",
                g_game.p2.hp, g_game.p2.dioRegenT, DIO_REGEN - 0.01f,
                (int)g_game.state, (int)GS_SLOWMO);
        if (g_game.p2.hp != 0 ||
            fabsf(g_game.p2.dioRegenT - (DIO_REGEN - 0.01f)) > 0.001f ||
            g_game.state != GS_SLOWMO) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
    }

    


    {
        start_title();
        render(); IMG_SavePNG(surf, "title_0.png");   
        fprintf(fp, "测试34 登录界面: state=%d(期望%d) 光标=%d(期望0) 图标素材=%s\n",
                (int)g_game.state, (int)GS_TITLE, g_game.titleCursor,
                g_gfx.titleIcon.tex ? "OK" : "缺");
        if (g_game.state != GS_TITLE || g_game.titleCursor != 0 || !g_gfx.titleIcon.tex) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        for (int i = 0; i < (int)(TITLE_FADE_TIME * 30 / 2); i++) step_once();
        render(); IMG_SavePNG(surf, "title_fade.png");

        
        for (int i = 0; i < (int)((TITLE_FADE_TIME / 2 + TITLE_HINT_FADE) * 30) + 2; i++) step_once();
        render(); IMG_SavePNG(surf, "title_menu.png");
        fprintf(fp, "  淡入计时: titleT=%.2f(期望≈%.2f)\n",
                g_game.titleT, TITLE_FADE_TIME + TITLE_HINT_FADE);
        if (g_game.titleT < TITLE_FADE_TIME + TITLE_HINT_FADE - 0.05f) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_keyEdge[SDL_SCANCODE_A] = 1; step_once();
        g_keyEdge[SDL_SCANCODE_D] = 1; step_once();
        fprintf(fp, "  光标切换: 按D后=%d(期望1)\n", g_game.titleCursor);
        if (g_game.titleCursor != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        fprintf(fp, "  进入规则: state=%d(期望%d)\n", (int)g_game.state, (int)GS_RULES);
        if (g_game.state != GS_RULES) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "rules.png");
        fprintf(fp, "  进入首页: rulePage=%d(期望0)\n", g_game.rulePage);
        if (g_game.rulePage != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        



        queue_key(SDL_SCANCODE_D); step_once();
        fprintf(fp, "  规则翻页: 按D后 rulePage=%d(期望1)\n", g_game.rulePage);
        if (g_game.rulePage != 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "rules_p2.png");
        queue_key(SDL_SCANCODE_D); step_once();
        render(); IMG_SavePNG(surf, "rules_p3.png");
        queue_key(SDL_SCANCODE_D); step_once();
        render(); IMG_SavePNG(surf, "rules_p4.png");
        queue_key(SDL_SCANCODE_D); step_once();
        fprintf(fp, "  翻到末页: rulePage=%d(期望%d)\n", g_game.rulePage, RULE_PAGE_MAX - 1);
        if (g_game.rulePage != RULE_PAGE_MAX - 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        render(); IMG_SavePNG(surf, "rules_p5.png");
        queue_key(SDL_SCANCODE_D); step_once();
        fprintf(fp, "  末页边界: rulePage=%d(期望%d 不变)\n", g_game.rulePage, RULE_PAGE_MAX - 1);
        if (g_game.rulePage != RULE_PAGE_MAX - 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        queue_key(SDL_SCANCODE_A); step_once();
        fprintf(fp, "  按A翻回: rulePage=%d(期望%d)\n", g_game.rulePage, RULE_PAGE_MAX - 2);
        if (g_game.rulePage != RULE_PAGE_MAX - 2) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        fprintf(fp, "  返回登录: state=%d(期望%d) 光标=%d(期望0)\n",
                (int)g_game.state, (int)GS_TITLE, g_game.titleCursor);
        if (g_game.state != GS_TITLE || g_game.titleCursor != 0) {
            fprintf(fp, "  FAIL\n"); fail++;
        } else fprintf(fp, "  PASS\n");

        
        g_keyEdge[SDL_SCANCODE_S] = 1; step_once();
        fprintf(fp, "  开始游戏: state=%d(期望%d 选人)\n", (int)g_game.state, (int)GS_SELECT);
        if (g_game.state != GS_SELECT) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        start_title();
        g_keyEdge[SDL_SCANCODE_R] = 1; step_once();
        fprintf(fp, "  登录按R: state=%d(期望%d 选人)\n", (int)g_game.state, (int)GS_SELECT);
        if (g_game.state != GS_SELECT) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        start_select();
        g_keyEdge[SDL_SCANCODE_R] = 1; step_once();
        fprintf(fp, "  选人按R: state=%d(期望%d 登录)\n", (int)g_game.state, (int)GS_TITLE);
        if (g_game.state != GS_TITLE) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        
        start_select();
        render(); IMG_SavePNG(surf, "select_back_btn.png");
    }

    


    {
        reset_game(); input_clear_queue();
        
        g_game.p1.x = 0; g_game.p1.y = GROUND_Y; g_game.p1.vx = 0; g_game.p1.vy = -20.0f;
        g_game.p1.facing = 1;
        g_game.p2.x = 30; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        int hpB = g_game.p2.hp;
        hurt(&g_game.p2, &g_game.p1, 1);                     
        g_game.p2.vx = 0;                                    
        float xS = g_game.p2.x;
        fprintf(fp, "测试35 受击硬直: p2.hp=%d(受伤前%d, 扣1) stunT=%.2f(期望>0.2)\n",
                g_game.p2.hp, hpB, g_game.p2.stunT);
        if (g_game.p2.hp != hpB - 1 || g_game.p2.stunT < 0.2f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_keyEdge[SDL_SCANCODE_DOWN] = 1; step_once();       
        fprintf(fp, "  硬直禁攻击: swingStep=%d(期望0)\n", g_game.p2.swingStep);
        if (g_game.p2.swingStep != 0) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        push_key(1, SDL_SCANCODE_RIGHT);
        for (int i = 0; i < 5; i++) step_once();             
        push_key(0, SDL_SCANCODE_RIGHT);
        fprintf(fp, "  硬直定身: p2.x=%.1f(原%.1f, 应不动)\n", g_game.p2.x, xS);
        if (fabsf(g_game.p2.x - xS) > 0.5f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");

        
        g_game.p2.x = 30; g_game.p2.y = GROUND_Y; g_game.p2.vx = 0; g_game.p2.vy = -20.0f;
        g_game.p2.hurtT = 0; g_game.p2.stunT = 0;
        hurt(&g_game.p2, &g_game.p1, 1);                     
        for (int i = 0; i < 14; i++) step_once();            
        fprintf(fp, "  落地保护中: landInvT=%.2f(期望>0.2)\n", g_game.p2.landInvT);
        if (g_game.p2.landInvT < 0.2f) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        hpB = g_game.p2.hp;
        hurt(&g_game.p2, &g_game.p1, 1);                     
        fprintf(fp, "  保护内免伤: p2.hp=%d(原%d, 应不变)\n", g_game.p2.hp, hpB);
        if (g_game.p2.hp != hpB) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.landInvT = 0; g_game.p2.hurtT = 0; g_game.p2.stunT = 0; g_game.p2.knocked = 0;
        hurt(&g_game.p2, &g_game.p1, 1);                     
        fprintf(fp, "  保护结束恢复: p2.hp=%d(期望%d)\n", g_game.p2.hp, hpB - 1);
        if (g_game.p2.hp != hpB - 1) { fprintf(fp, "  FAIL\n"); fail++; }
        else fprintf(fp, "  PASS\n");
        g_game.p2.stunT = 0; g_game.p2.landInvT = 0; g_game.p2.knocked = 0;  
    }

    fprintf(fp, fail == 0 ? "== 全部自测通过 ==\n" : "== 有 %d 项自测失败 ==\n", fail);
    if (fp != stdout) fclose(fp);
    gfx_free();
    audio_free();
    SDL_DestroyRenderer(g_renderer);
    SDL_FreeSurface(surf);
    SDL_Quit();
    return fail == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    srand((unsigned)time(NULL));

    
    if (argc > 1 && strcmp(argv[1], "--headless") == 0)
        return headless_test();

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("SDL 初始化失败: %s", SDL_GetError());
        return 1;
    }
    g_win = SDL_CreateWindow("SWORD AND COMIC",
                             SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             SCREEN_W, SCREEN_H, 0);
    if (!g_win) {
        SDL_Log("窗口创建失败: %s", SDL_GetError());
        return 1;
    }
    g_renderer = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED);
    if (!g_renderer) {
        SDL_Log("渲染器创建失败: %s", SDL_GetError());
        return 1;
    }
    
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_StopTextInput();   

    if (gfx_init() != 0) return 1;
    audio_init();          
    start_title();         

    
    g_keys = SDL_GetKeyboardState(NULL);
    Uint32 last = SDL_GetTicks();
    float acc = 0;
    int quit = 0;

    while (!quit) {
        Uint32 now = SDL_GetTicks();
        

        float timeScale = (g_game.state == GS_SLOWMO) ? KO_SLOWMO_SCALE : 1.0f;
        acc += (now - last) / 1000.0f * timeScale;
        last = now;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = 1;
            

            else if (e.type == SDL_KEYDOWN && !e.key.repeat)
                queue_key(e.key.keysym.scancode);
        }

        
        if (g_keys[SDL_SCANCODE_ESCAPE]) quit = 1;

        
        int steps = 0;
        while (acc >= FRAME_DT && steps < 4) {
            update();
            acc -= FRAME_DT;
            steps++;
        }
        memset(g_keyEdge, 0, SDL_NUM_SCANCODES);   

        

        g_frac = acc / FRAME_DT;
        if (g_frac > 1.0f) g_frac = 1.0f;
        if (g_frac < 0.0f) g_frac = 0.0f;

        render();
        SDL_RenderPresent(g_renderer);
    }

    gfx_free();
    audio_free();
    SDL_DestroyRenderer(g_renderer);
    SDL_DestroyWindow(g_win);
    SDL_Quit();
    return 0;
}
