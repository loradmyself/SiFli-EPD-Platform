/* SPDX-License-Identifier: Apache-2.0 */
#include "ui_boot_logo.h"

#include <stdbool.h>
#include <stdint.h>
#include <dfs_posix.h>

#include <rtthread.h>
#include <rtdevice.h>
#include "drv_lcd.h"
#include "lvgl.h"

/* 由 disk/logo/ui_logo.ezip 预置到内部文件系统；挂载点为 /flash。 */
#define UI_BOOT_LOGO_PATH "/flash/logo/ui_logo.ezip"

/* 刷屏完成后的额外停留时间，便于看清 logo；设为 0 则不停留。 */
#define UI_BOOT_LOGO_HOLD_MS 1000u

/* EPD 全刷最长等待，避免显示异常时卡在开机流程。 */
#define UI_BOOT_LOGO_REFRESH_TIMEOUT_MS 10000u

/* 与 epd_panel_boot() 一致，轮询 LCD busy 直到本次刷屏真正完成。 */
static void boot_logo_wait_refresh(void)
{
    rt_device_t lcd = rt_device_find("lcd");
    if (!lcd) return;

    rt_tick_t deadline = rt_tick_get() + rt_tick_from_millisecond(UI_BOOT_LOGO_REFRESH_TIMEOUT_MS);
    for (;;)
    {
        bool busy = false;
        if (rt_device_control(lcd, RTGRAPHIC_CTRL_GET_BUSY, &busy) != RT_EOK) return;
        if (!busy) return;
        if ((rt_int32_t)(rt_tick_get() - deadline) >= 0) return;
        rt_thread_mdelay(5);
    }
}

void ui_boot_logo_show(void)
{
    struct stat info;
    if (stat(UI_BOOT_LOGO_PATH, &info) != 0 || info.st_size == 0) return;

    lv_obj_t *previous = lv_screen_active();
    lv_obj_t *screen = lv_obj_create(NULL);
    if (!screen) return;

    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_set_style_radius(screen, 0, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    lv_obj_t *logo = lv_image_create(screen);
    if (!logo)
    {
        lv_obj_delete(screen);
        return;
    }
    lv_image_set_src(logo, UI_BOOT_LOGO_PATH);
    lv_obj_center(logo);

    /* 此时 epd_refresh 尚未接管调度，直接让 LVGL 渲染并提交这一帧。 */
    lv_screen_load(screen);
    lv_refr_now(NULL);
    boot_logo_wait_refresh();

    if (UI_BOOT_LOGO_HOLD_MS) rt_thread_mdelay(UI_BOOT_LOGO_HOLD_MS);

    /* 交还启动流程，launcher 首帧会在自己的屏幕上重新绘制。 */
    if (previous) lv_screen_load(previous);
    lv_obj_delete(screen);
}
