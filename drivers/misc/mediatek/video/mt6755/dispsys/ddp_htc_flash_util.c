#include <linux/debugfs.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/uaccess.h>
#include <primary_display.h>

#include "ddp_htc_util.h"
#include <linux/hrtimer.h>
#include <linux/leds.h>
 #include "../../../leds/mt6755/leds_sw.h"



#define DEBUG_BUF 1024
#define MIN_COUNT 9
void mt65xx_flash_leds_brightness_set(unsigned  char level,int flash_time);
extern int mt65xx_leds_brightness_set(enum mt65xx_led_type type, enum led_brightness level);
extern unsigned char get_camera_blk(void);
extern int lp8557_write_bytes(unsigned char addr, unsigned char value);
extern void mt65xx_cam_brightness_set(int level);
unsigned int mt_get_bl_brightness(void);


void lcm_screen_off(void)
{
#if defined(CONFIG_MTK_I2C_LP8557)
            lp8557_write_bytes(0x0,0x00);
#endif
}

void lcm_screen_on(void)
{
#if defined(CONFIG_MTK_I2C_LP8557)
            lp8557_write_bytes(0x0,0x01);
#endif
}

static ssize_t dsi_flash_cmd_write(
	struct file *file,
	const char __user *buff,
	size_t count,
	loff_t *ppos)
{
	char debug_buf[DEBUG_BUF];
	//struct LCM_setting_table debug_cmd;
	//u32 type, value;
	u32 brightness_value, flash_time;
	int cnt;
	//char *tmp;

	if (count >= sizeof(debug_buf))
		return -EFAULT;

	if (copy_from_user(debug_buf, buff, count))
		return -EFAULT;

	/* end of string */
	debug_buf[count] = 0;

	/* Format:
	ex: echo 39 51 ff > dsi_cmd
	read ex: echo 06 52 00 > dsi_cmd
	     [type] space [addr] space [value]
	     +--+--+-----+--+--+------+--+--+-
	bit   0  1    2   3  4     5   6  7
	ex:    39          51           ff
	*/
	/* Calc the count, min count = 9, format: type addr value */
	cnt = (count) / 3 - 2;

	/* Get the type */
	sscanf(debug_buf, "%d", &brightness_value);
	if(brightness_value > 255)
		return -EFAULT;
         if(brightness_value >= 100)
	       sscanf(debug_buf+4, "%d", &flash_time);
	else
	       sscanf(debug_buf+3, "%d", &flash_time);

         printk("brightness_value is %d, flash_time is %d\n",brightness_value,flash_time);

	mt65xx_flash_leds_brightness_set(brightness_value,flash_time);
       //  mt65xx_flash_leds_brightness_set(debug_cmd.para_list[0],debug_cmd.para_list[1]);
	//primary_display_setlcm_cmd(&debug_cmd.cmd, &debug_cmd.count, debug_cmd.para_list);

	return count;
}

static const struct file_operations dsi_cmd_fops = {
	.write = dsi_flash_cmd_write,
};

static struct work_struct flashlightTimeOut;

static int lcd_backlight_value = 0;

static struct hrtimer flashlight_OutTimer;

void mt65xx_flash_leds_brightness_restore(struct work_struct *work)
{
#if defined(CONFIG_MTK_I2C_LP8557)
       lp8557_write_bytes(0x4,0x44);
#endif
       mt65xx_leds_brightness_set(MT65XX_LED_TYPE_LCD,lcd_backlight_value);
}

void mt65xx_cam_flash_leds_brightness_restore(void)
{
       unsigned char bl_brightness;
       unsigned char bl_cam_brightness;

       bl_brightness = mt_get_bl_brightness();
       bl_cam_brightness = get_camera_blk();

       if(bl_cam_brightness < bl_brightness)
           bl_cam_brightness = bl_brightness;

      printk("cam lcm brightness restore brightness is %d \n",bl_cam_brightness);
#if defined(CONFIG_MTK_I2C_LP8557)
       lp8557_write_bytes(0x4,0x44);
#endif

       //mt65xx_leds_brightness_set(MT65XX_LED_TYPE_LCD,bl_cam_brightness);
       mt65xx_cam_brightness_set(bl_cam_brightness);

}


void  Flashlight_OutTimer_cancel(void)
{
	hrtimer_cancel( &flashlight_OutTimer );
}


void mt65xx_flash_leds_brightness_set(unsigned  char level,int flash_time)
{
	 int s;
          int ms;
	ktime_t ktime;
         int bl_brightness;

	if(flash_time>1000)
	{
		s = flash_time/1000;
		ms = flash_time - s*1000;
	}
	else
	{
		s = 0;
		ms = flash_time;
	}

        lcd_backlight_value =  get_camera_blk();
         bl_brightness = mt_get_bl_brightness();
        if(lcd_backlight_value < bl_brightness)
             lcd_backlight_value = bl_brightness;

        printk("lcd_backlight_value = %d, current_level = %d\n",lcd_backlight_value,level);
        //mt65xx_leds_brightness_set(MT65XX_LED_TYPE_LCD,255);  //PWM 100%
        mt65xx_cam_brightness_set(255);

 #if defined(CONFIG_MTK_I2C_LP8557)
        if(level == 75)
            lp8557_write_bytes(0x4,0xff);
        else if(level == 70)
            lp8557_write_bytes(0x4,0xee);
        else if(level == 65)
            lp8557_write_bytes(0x4,0xdd);
        else if(level == 60)
            lp8557_write_bytes(0x4,0xcc);
#endif

         if(flash_time != 0)
         {
		ktime = ktime_set( s, ms*1000000 );
		hrtimer_start( &flashlight_OutTimer, ktime, HRTIMER_MODE_REL );
         }
}

enum hrtimer_restart flashlightTimeOutCallback(struct hrtimer *timer)
{
    schedule_work(&flashlightTimeOut);
    return HRTIMER_NORESTART;
}


void htc_flash_debugfs_init(void)
{
	struct dentry *dent = debugfs_create_dir("htc_flash_backlight", NULL);

	if (IS_ERR(dent)) {
		pr_err(KERN_ERR "%s(%d): debugfs_create_dir fail, error %ld\n",
			__FILE__, __LINE__, PTR_ERR(dent));
		return;
	}

	if (debugfs_create_file("dsi_flash_cmd", 0644, dent, 0, &dsi_cmd_fops) == NULL) {
		pr_err(KERN_ERR "%s(%d): debugfs_create_file: index fail\n",
			__FILE__, __LINE__);
		return;
	}

         INIT_WORK(&flashlightTimeOut, mt65xx_flash_leds_brightness_restore);
	hrtimer_init( &flashlight_OutTimer, CLOCK_MONOTONIC, HRTIMER_MODE_REL );
	flashlight_OutTimer.function=flashlightTimeOutCallback;

	return;
}
