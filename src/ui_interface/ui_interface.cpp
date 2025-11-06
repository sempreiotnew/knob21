#include <lvgl.h>

static lv_obj_t *water_bg;
static lv_style_t style_water_gradient;
static lv_style_t style_wave;

/* Animation callback: move object horizontally to simulate waves */
static void wave_anim_cb(void *obj, int32_t v)
{
    lv_obj_set_x((lv_obj_t*)obj, v);
}

void ui_create_water_background(void)
{
    /* Main full-screen background */
    water_bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(water_bg, LV_HOR_RES, LV_VER_RES);
    lv_obj_clear_flag(water_bg, LV_OBJ_FLAG_SCROLLABLE);

    /* Blue technology gradient */
    lv_style_init(&style_water_gradient);
    lv_style_set_bg_color(&style_water_gradient, lv_color_hex(0x003355));
    lv_style_set_bg_grad_color(&style_water_gradient, lv_color_hex(0x00AACC));
    lv_style_set_bg_grad_dir(&style_water_gradient, LV_GRAD_DIR_VER);
    lv_style_set_bg_opa(&style_water_gradient, LV_OPA_COVER);

    lv_obj_add_style(water_bg, &style_water_gradient, 0);

    /* Wave object */
    lv_obj_t *wave = lv_obj_create(water_bg);
    lv_obj_set_size(wave, LV_HOR_RES + 80, LV_VER_RES / 4);
    lv_obj_align(wave, LV_ALIGN_BOTTOM_MID, 0, 10);
    lv_obj_clear_flag(wave, LV_OBJ_FLAG_SCROLLABLE);

    lv_style_init(&style_wave);
    lv_style_set_bg_color(&style_wave, lv_color_hex(0x44CCFF));
    lv_style_set_bg_grad_color(&style_wave, lv_color_hex(0x002244));
    lv_style_set_bg_grad_dir(&style_wave, LV_GRAD_DIR_HOR);
    lv_style_set_bg_opa(&style_wave, LV_OPA_90);
    lv_style_set_radius(&style_wave, 40);
    lv_style_set_shadow_width(&style_wave, 40);
    lv_style_set_shadow_color(&style_wave, lv_color_hex(0x44CCFF));

    lv_obj_add_style(wave, &style_wave, 0);

    /* Slide animation: left ↔ right */
    // lv_anim_t a;
    // lv_anim_init(&a);
    // lv_anim_set_var(&a, wave);
    // lv_anim_set_values(&a, -40, 40);
    // lv_anim_set_time(&a, 2500);
    // lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    // lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    // lv_anim_set_exec_cb(&a, wave_anim_cb);
    // lv_anim_start(&a);
}
