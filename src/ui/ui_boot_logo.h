#ifndef UI_BOOT_LOGO_H
#define UI_BOOT_LOGO_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 开机显示品牌 logo。
 *
 * 在内部文件系统挂载完成后、launcher 启动前调用。函数居中显示
 * /flash/logo/ui_logo.ezip，等待 EPD 刷屏完成并短暂停留后返回，
 * 随后由 launcher 首帧覆盖。
 *
 * logo 文件缺失或解码失败时直接返回，不影响正常启动流程。
 */
void ui_boot_logo_show(void);

#ifdef __cplusplus
}
#endif

#endif
