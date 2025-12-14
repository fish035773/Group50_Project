#include "Character2.h"
#include "projectile.h"
#include "projectile2.h"
#include "../shapes/Rectangle.h"
#include "../scene/gamescene.h"
#include "enemy.h"
#include "../scene/sceneManager.h"
#include "../algif5/algif.h"
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include "../element/elements_factory.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <iostream>
#define cool_l 10 * 80
#define cool_k 8 * 80
#define cool_j 5 * 80
#define text_size 24
#define text_space 30
#define text_x 910

// 建立角色的 wrapper 函式
double jump_time = 0.5;
#define add_jump_time 0.2
#define skill_add 10
int skill_6 = 50;
int skill_7 = 50;
int skill_8 = 50;
int skill_9 = 50;
int move_speed = 5;
#define hit_coins_add 10
#define kill_coins_add 50
Character2::Character2()
    :Elements(Character2_L), x(30), y(0), width(0), height(0),
      blood(100), level(0), levelup_points(0), add_blood(10),
      dir(false), is_jumping(false), jump_start_time(0.0), ground_y(0),
      cool_J(0), cool_K(0), cool_L(0),
      atk_type(0), new_proj(false), state(STOP), died(false)
{
    // Load GIF animations using algif_load_animation
    const char* states[3] = { "stop", "move", "atk" };
    for (int i = 0; i < 3; ++i) {
        std::string path = "assets/image/chara2_" + std::string(states[i]) + ".gif";
        gif_status[i] = algif_load_animation(path.c_str());
       // printf("[Character2] Loading GIF: %s\n", path.c_str());
        if (!gif_status[i]) {
            std::cerr << "Failed to load GIF: " << path << std::endl;
            break;
        }
    }

    // ===== Background =====
    Skill2[0] = al_load_bitmap("assets/image/Skill_1.png");
    Skill2[1] = al_load_bitmap("assets/image/Skill_2.png");
    Skill2[2] = al_load_bitmap("assets/image/Skill_3.png");
    Skill2[3] = al_load_bitmap("assets/image/Skill_4.png");
    
    width = gif_status[0]->width;
    height = gif_status[0]->height;
    y = HEIGHT - height - 30;
    ground_y = y;

    // Create hitbox
    hitbox = new Rectangle(x + 20, y, x + width - 30, y + height);

    // Load attack sound
    ALLEGRO_SAMPLE* sample = al_load_sample("assets/sound/atk_sound.wav");
    //printf("[Character2] Loading attack sound from assets/sound/atk_sound.wav\n");
    atk_Sound = al_create_sample_instance(sample);
    al_set_sample_instance_playmode(atk_Sound, ALLEGRO_PLAYMODE_ONCE);
    al_attach_sample_instance_to_mixer(atk_Sound, al_get_default_mixer());
    //printf("[Character2] Created Character2 at (%d, %d) with width=%d, height=%d\n", x, y, width, height);

    // ==== LOAD FONTS ====
    al_init_font_addon();
    al_init_ttf_addon();
    font = al_load_ttf_font("assets/font/Gil.ttf", text_size, 0);
    coins2 = 0;

    hp_bg = al_load_bitmap("assets/image/chara_hp_bg.png");
    hp_bar = al_load_bitmap("assets/image/chara_hp.png");
    exp_bar = al_load_bitmap("assets/image/exp_bar.png");

    if (!hp_bg) std::cerr << "Failed to load HP BG!\n";
    if (!hp_bar) std::cerr << "Failed to load HP BAR!\n";

}

Character2::~Character2()
{
    if (atk_Sound) al_destroy_sample_instance(atk_Sound);
    for (int i = 0; i < 3; ++i)
        algif_destroy_animation(gif_status[i]);
    delete hitbox;

    if (hp_bg) al_destroy_bitmap(hp_bg);
    if (hp_bar) al_destroy_bitmap(hp_bar);
}

void Character2::Update()
{
    if (blood <= 0) {
        died = true;
        return;
    }

    // Level up
    if (levelup_points >= (level + 1) * 10) {
        levelup_points -= (level + 1) * 10;
        level++;
        blood += add_blood;
        coins2 += 100;
        //printf("[Character2] Leveled up to %d, blood increased to %d\n", level, blood);
    }
    if (cool_J > 0) --cool_J;
    if (cool_K > 0) --cool_K;
    if (cool_L > 0) --cool_L;

    // Jumping
    if (is_jumping) {
        double elapsed = al_get_time() - jump_start_time;
        int dx = 0;

        if (key_state[ALLEGRO_KEY_UP] && elapsed < jump_time)
            update_position(0, -5);
        else if (y < ground_y)
            update_position(0, 5);

        if (key_state[ALLEGRO_KEY_LEFT]) { dx -= move_speed; dir = false; }
        if (key_state[ALLEGRO_KEY_RIGHT]) { dx += move_speed; dir = true; }
        update_position(dx, 0);

        if (y >= ground_y) {
            y = ground_y;
            is_jumping = false;
            update_position(0, 0);
          //  printf("[Character2::update] Finished jumping, landed at y=%d\n", y);
        }

        int new_atk_type = 0;
        if (key_state[ALLEGRO_KEY_J]) {new_atk_type = 1; cool_J = cool_j;}
        else if (key_state[ALLEGRO_KEY_K]) {new_atk_type = 2; cool_K = cool_k;}
        else if (key_state[ALLEGRO_KEY_L]) {new_atk_type = 3; cool_L = cool_l;}

        if (!new_proj && new_atk_type != 0) {
            atk_type = new_atk_type;
            state = ATK;
            trigger_attack(atk_type);
            new_proj = true;
            //printf("[Character2::update] Triggered attack type=%d while jumping\n", atk_type);
        }
        return;
    }

    // State machine
    switch (state) {
        case STOP:
            if (key_state[ALLEGRO_KEY_J] && cool_J == 0) { state = ATK; atk_type = 1; new_proj = false; cool_J = cool_j;  }
            else if (key_state[ALLEGRO_KEY_K] && cool_K == 0) { state = ATK; atk_type = 2; new_proj = false; cool_K = cool_k; }
            else if (key_state[ALLEGRO_KEY_L] && cool_L == 0) { state = ATK; atk_type = 3; new_proj = false; cool_L = cool_l; }
            else if (key_state[ALLEGRO_KEY_LEFT]) { dir = false; state = MOVE; }
            else if (key_state[ALLEGRO_KEY_RIGHT] || key_state[ALLEGRO_KEY_UP] || key_state[ALLEGRO_KEY_DOWN]) { dir = true; state = MOVE; }
            break;

        case MOVE: {
            int dx = 0;
            if (key_state[ALLEGRO_KEY_LEFT]) { dx -= move_speed; dir = false; }
            if (key_state[ALLEGRO_KEY_RIGHT]) { dx += move_speed; dir = true; }
            update_position(dx, 0);

            if (key_state[ALLEGRO_KEY_UP] && !is_jumping && y == ground_y) {
                is_jumping = true;
                jump_start_time = al_get_time();
             
                return;
            }

            if (key_state[ALLEGRO_KEY_J] && cool_J == 0) { state = ATK; atk_type = 1; new_proj = false; cool_J = cool_j; }
            else if (key_state[ALLEGRO_KEY_K] && cool_K == 0) { state = ATK; atk_type = 2; new_proj = false; cool_K = cool_k;  }
            else if (key_state[ALLEGRO_KEY_L] && cool_L == 0) { state = ATK; atk_type = 3; new_proj = false; cool_L = cool_l; }

            if (gif_status[state]->done) state = STOP;
          
        } break;

        case ATK: {
            ALGIF_ANIMATION* a = gif_status[ATK];
            int total = a->frames_count;
            if (a->display_index == total - 1 && !new_proj) {
                trigger_attack(atk_type);
                new_proj = true;
            }
        
            
            if (a->display_index >= total - 1) {
                state = STOP;
                new_proj = false;
                atk_type = 0;
                a->display_index = 0;
                break;
            }
            break;
        }
    }
    //printf("[Character2::update] End update: position=(%d,%d), state=%d\n", x, y, state);

    if(coins2 >= skill_6 && key_state[ALLEGRO_KEY_6]){
        coins2 -= skill_6;
        skill_6 += skill_add;
        jump_time += add_jump_time;
        key_state[ALLEGRO_KEY_6] = false;
    }
    if(coins2 >= skill_7 && key_state[ALLEGRO_KEY_7]){
        coins2 -= skill_7;
        skill_7 += skill_add;
        skill7_damage += 1;
        printf("Character2 Skill 2 Damage: %d\n", skill7_damage);
        key_state[ALLEGRO_KEY_7] = false;
    }
    if(coins2 >= skill_8 && key_state[ALLEGRO_KEY_8]){
        coins2 -= skill_8;
        skill_8 += skill_add;
        skill_8_add_blood += 1;
        printf("Character2 Skill 3 Add Blood: %d\n", skill_8_add_blood);
        key_state[ALLEGRO_KEY_8] = false;
    }
    if(coins2 >= skill_9 && key_state[ALLEGRO_KEY_9]){
        coins2 -= skill_9;
        skill_9 += skill_add;
        move_speed += 1;
        printf("Character2 Move Speed: %d\n", move_speed);
        key_state[ALLEGRO_KEY_9] = false;
    }
    
}

void Character2::Draw()
{
   
    ALLEGRO_BITMAP* frame = algif_get_bitmap(gif_status[state], al_get_time());
    if (frame) {
        al_draw_bitmap(frame, x, y, dir ? ALLEGRO_FLIP_HORIZONTAL : 0);
    }
    int text_y = 350;
    

    if(blood > 0){
        char buf[64];
        sprintf(buf, "Character 2");
        al_draw_text(font, al_map_rgb(0, 255, 0), text_x, text_y, 0, buf);
        text_y += text_space;
        sprintf(buf, "coins: %d", coins2);
        al_draw_text(font, al_map_rgb(0, 255, 0), text_x, text_y, 0, buf);
        text_y += text_space;
        //draw skill icons
        al_draw_bitmap(Skill2[0], text_x, text_y, 0);

        sprintf(buf, "6", skill_6);
        if(coins2 >= skill_6)
            al_draw_text(font, al_map_rgb(255, 255, 0), text_x, text_y, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x, text_y, 0, buf);

        sprintf(buf, "%d", skill_6);
        if(coins2 >= skill_6)
            al_draw_text(font, al_map_rgb(0, 255, 0), text_x + 55, text_y + 60, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x + 55, text_y + 60, 0, buf);//
        // second skill
        
        al_draw_bitmap(Skill2[1], text_x + 85 + 10, text_y, 0);
        sprintf(buf, "7", skill_6);
        if(coins2 >= skill_6)
            al_draw_text(font, al_map_rgb(255, 255, 0), text_x + 85 + 10, text_y, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x + 85 + 10, text_y, 0, buf);

        sprintf(buf, "%d", skill_7);
        if(coins2 >= skill_7)
            al_draw_text(font, al_map_rgb(0, 255, 0), text_x + 85 + 10 + 55, text_y + 60, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x + 85 + 10 + 55, text_y + 60, 0, buf);
        //

        // third skill
        text_y += text_space + 90;
        al_draw_bitmap(Skill2[2], text_x, text_y, 0);
        sprintf(buf, "8", skill_8);
        if(coins2 >= skill_6)
            al_draw_text(font, al_map_rgb(255, 255, 0), text_x, text_y, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x , text_y, 0, buf);

        sprintf(buf, "%d", skill_8);
        if(coins2 >= skill_8)
            al_draw_text(font, al_map_rgb(0, 255, 0), text_x + 55, text_y + 60, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x + 55, text_y + 60, 0, buf);
        
        al_draw_bitmap(Skill2[0], text_x + 85 + 10, text_y, 0);
     
        // fourth skill
        al_draw_bitmap(Skill2[3], text_x + 85 + 10, text_y, 0);
        sprintf(buf, "9", skill_9); 
        if(coins2 >= skill_9)
            al_draw_text(font, al_map_rgb(255, 255, 0), text_x + 85 + 10, text_y, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x + 85 + 10, text_y, 0, buf);
        sprintf(buf, "%d", skill_9);
        if(coins2 >= skill_9)
            al_draw_text(font, al_map_rgb(0, 255, 0), text_x + 85 + 10 + 55, text_y + 60, 0, buf);
        else
            al_draw_text(font, al_map_rgb(200, 200, 200), text_x + 85 + 10 + 55, text_y + 60, 0, buf);
    }

    // === DRAW HP BAR ===
    float hp_percent = (float)blood / 100.0f;
    if (hp_percent < 0) hp_percent = 0;
    if (hp_percent > 1) hp_percent = 1;

    int bar_width = 461;
    int bar_height = 31;

    int ui_hp_x = 300;
    int ui_hp_y = 70;
    
    al_draw_bitmap(hp_bg, ui_hp_x, ui_hp_y, 0);
    int current_width = (int)(bar_width * hp_percent);

    if (current_width > 0) {
        al_draw_bitmap_region(
            hp_bar,
            0, 0,
            current_width,
            bar_height,
            ui_hp_x, ui_hp_y,
            0
        );
    }
    /*
    if (hitbox) {
        if (hitbox->getType() == ShapeType::RECTANGLE) {
            Rectangle* r = static_cast<Rectangle*>(hitbox);
            al_draw_rectangle(
                r->x1, r->y1,
                r->x2, r->y2,
                al_map_rgb(84, 74, 67), 2
            );
        }
    }*/
}

void Character2::Interact(){
}

void Character2::trigger_attack(int atk)
{
    al_play_sample_instance(atk_Sound);

    switch (atk) {
        case 1: {
            int px = dir ? (x + width) : (x - 150);
            int vx = dir ? 2 : -2;

            Projectile* pro = new Projectile(Projectile_J, px, y + 30, vx, this);
            scene->addElement(pro);

            printf("[DEBUG] J projectile created at (%d,%d)\n", pro->x, pro->y);
            break;
        }
        case 2: {
            int px = dir ? (x + width) : (x - 20);

            Projectile* main = new Projectile(Projectile_K, px, y + 70, dir ? 5 : -5, this);
            Projectile* tail1 = new Projectile(Projectile_K, px, y + 15, dir ? 3 : -3, this);
            Projectile* tail2 = new Projectile(Projectile_K, px, y + 125, dir ? 3 : -3, this);

            scene->addElement(main);
            scene->addElement(tail1);
            scene->addElement(tail2);

            printf("[DEBUG] K projectile created at (%d,%d)\n", main->x, main->y);
            break;
        }
        case 3: {
            int px = dir ? (x + width) : (x - 20);
            int vx = dir ? 5 : -5;

            Projectile* pro = new Projectile(Projectile_L, px, y + 10, vx, this);
            scene->addElement(pro);

            printf("[DEBUG] L projectile created at (%d,%d)\n", pro->x, pro->y);
            break;
        }
    }
   

}

void Character2::update_position(int dx, int dy)
{
    x += dx;
    y += dy;
    hitbox->update_position(dx, dy);
}
void Character2::OnHitEnemy(int damage, bool kill)
{
    levelup_points++;
    blood += skill_8_add_blood;
    
    int maxBlood = 100 + level * add_blood;
    if (blood > maxBlood) blood = maxBlood;

    coins2 += (kill ? kill_coins_add : hit_coins_add);
    printf("[Character2::OnHitEnemy] Gained %d coins. Total coins2: %d\n", (kill ? kill_coins_add : hit_coins_add), coins2);
}