#ifndef BUILD_LK
#include <linux/string.h>
#endif

#ifdef BUILD_LK
#include <platform/mt_gpio.h>
#include <platform/mt_i2c.h>
#include <platform/mt_pmic.h>
#elif defined(BUILD_UBOOT)
#include <asm/arch/mt_gpio.h>
#endif

#include "lcm_drv.h"
#include "tps65132_i2c.h"

#ifndef BUILD_LK
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/init.h>
#include <linux/list.h>
#include <linux/i2c.h>
#include <linux/irq.h>
//#include <linux/jiffies.h>
#include <linux/uaccess.h>
//#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/platform_device.h>
//#include <cust_i2c.h>
#include <mach/upmu_hw.h>
#include <linux/gpio.h>

/*****************************************************************************
 * Define
 *****************************************************************************/
#define TPS_I2C_BUSNUM   0
#define TPS_ADDR 0x2C
#endif

// ---------------------------------------------------------------------------
//  Local Constants
// ---------------------------------------------------------------------------
#define LCM_DSI_CMD_MODE 0
#define FRAME_WIDTH (1080)
#define FRAME_HEIGHT (1920)

#define REGFLAG_DELAY 0xAB
#define REGFLAG_END_OF_TABLE 0xAA // END OF REGISTERS MARKER

// ---------------------------------------------------------------------------
//  Local Variables
// ---------------------------------------------------------------------------
static LCM_UTIL_FUNCS lcm_util = {0};

#define SET_RESET_PIN(v) (lcm_util.set_reset_pin((v)))
#define SET_LCD_BIAS_ENP_PIN(v) (lcm_util.set_gpio_lcd_enp_bias((v)))
#define SET_LCD_BIAS_ENN_PIN(v) (lcm_util.set_gpio_lcd_enn_bias((v)))
#define SET_LCD_IO_18_EN_PIN(v) (lcm_util.set_gpio_lcd_io_18_en((v)))
#define SET_LCDBL_EN_PIN(v) (lcm_util.set_gpio_lcdbl_en((v)))
#define MDELAY(n) (lcm_util.mdelay(n))

// ---------------------------------------------------------------------------
//  Local Functions
// ---------------------------------------------------------------------------
#define dsi_set_cmdq_V2(cmd, count, ppara, force_update) lcm_util.dsi_set_cmdq_V2(cmd, count, ppara, force_update)
#define dsi_set_cmdq(pdata, queue_size, force_update) lcm_util.dsi_set_cmdq(pdata, queue_size, force_update)
#define wrtie_cmd(cmd) lcm_util.dsi_write_cmd(cmd)
#define write_regs(addr, pdata, byte_nums) lcm_util.dsi_write_regs(addr, pdata, byte_nums)
#define read_reg(cmd) lcm_util.dsi_dcs_read_lcm_reg(cmd)
#define read_reg_v2(cmd, buffer, buffer_size) lcm_util.dsi_dcs_read_lcm_reg_v2(cmd, buffer, buffer_size)

struct LCM_setting_table {
	unsigned int cmd;
	unsigned char count;
	unsigned char para_list[64];
};

/* copy initial code from a56 */
static struct LCM_setting_table lcm_initialization_setting[] = {
	
	{0x51, 1, {0xFF}},
	{0x53, 1, {0x2C}},
	{0x55, 1, {0x00}},     //cabc off
	{0x11, 0, {}},
	{REGFLAG_DELAY, 120, {}},
	{0x29, 0, {}},
	{REGFLAG_END_OF_TABLE, 0x00, {}}
};

static struct LCM_setting_table lcm_suspend_setting[] = {
	{0x28,0,{}},
	{REGFLAG_DELAY, 50, {}},
	{0x10,0,{}},
	{REGFLAG_DELAY, 10, {}},
	{REGFLAG_END_OF_TABLE, 0x00, {}}
};

static struct LCM_setting_table lcm_bl_setting[] = {
	{0x51, 1, {0xFF}},
	{REGFLAG_END_OF_TABLE, 0x00, {}}
};

static struct LCM_setting_table lcm_cmd_setting[] = {
	{0x00, 0, {}},
	{REGFLAG_END_OF_TABLE, 0x00, {}}
};

static void push_table(struct LCM_setting_table *table, unsigned int count, unsigned char force_update) {
	unsigned int i;

	for (i = 0; i < count; i++) {
		unsigned cmd;
		cmd = table[i].cmd;

		switch (cmd) {
		case REGFLAG_DELAY :
			MDELAY(table[i].count);
			break;

		case REGFLAG_END_OF_TABLE :
			break;

		default:
			dsi_set_cmdq_V2(cmd, table[i].count, table[i].para_list, force_update);
		}
	}
}

// ---------------------------------------------------------------------------
//  LCM Driver Implementations
// ---------------------------------------------------------------------------
static void lcm_set_util_funcs(const LCM_UTIL_FUNCS *util) {
	memcpy(&lcm_util, util, sizeof(LCM_UTIL_FUNCS));
}

static void lcm_get_params(LCM_PARAMS *params) {
	memset(params, 0, sizeof(LCM_PARAMS));

	params->type = LCM_TYPE_DSI;
	params->width = FRAME_WIDTH;
	params->height = FRAME_HEIGHT;
	params->physical_width = 68;
	params->physical_height = 121;
	params->lcm_if = LCM_INTERFACE_DSI0;

#if (LCM_DSI_CMD_MODE)
	params->dsi.mode = CMD_MODE;
#else
	params->dsi.mode = SYNC_PULSE_VDO_MODE;
#endif

	// DSI
	/* Command mode setting */
	params->dsi.LANE_NUM = LCM_FOUR_LANE;
	//The following defined the fomat for data coming from LCD engine.
	params->dsi.data_format.color_order = LCM_COLOR_ORDER_RGB;
	params->dsi.data_format.trans_seq = LCM_DSI_TRANS_SEQ_MSB_FIRST;
	params->dsi.data_format.padding = LCM_DSI_PADDING_ON_LSB;
	params->dsi.data_format.format = LCM_DSI_FORMAT_RGB888;

	// Highly depends on LCD driver capability.
	params->dsi.packet_size = 256;
	params->dsi.ssc_disable = 1;
	params->dsi.ssc_range = 4;

	//video mode timing
	params->dsi.PS = LCM_PACKED_PS_24BIT_RGB888;
	/* copy porch setting from a56 (60 fps) */
	params->dsi.vertical_sync_active = 2;
	params->dsi.vertical_backporch = 16;
	params->dsi.vertical_frontporch	= 16;
	params->dsi.vertical_active_line = FRAME_HEIGHT;
	params->dsi.horizontal_sync_active = 4;
	params->dsi.horizontal_backporch = 32;
	params->dsi.horizontal_frontporch = 32;
	params->dsi.horizontal_active_pixel = FRAME_WIDTH;
	/* MIPI 651MHz */
	params->dsi.PLL_CLOCK = 425;

	/* copy backlight setting from a56 */
	params->pwm_min = 7;
	params->pwm_default = 97;
	params->pwm_max = 255;
	params->camera_blk = 173;
}

void disp_dts_gpio_request(struct platform_device *pdev)
{
      int ret = 0;
     struct device_node *node1 = pdev->dev.of_node;
     printk("disp_dts_gpio_request \n");

     if(of_property_read_u32(node1, "te_gpio", &ret) == 0) {
	    if(gpio_request(ret, "mode_te_gpio") < 0)
		printk("gpio %d request failed\n", ret);
      }

    if(of_property_read_u32(node1, "io_18_gpio", &ret) == 0) {
           if(gpio_request(ret, "lcd_io_18_gpio") < 0)
               printk("gpio %d request failed\n", ret);
    }

    if(of_property_read_u32(node1, "bias_enp_gpio", &ret) == 0) {
           if(gpio_request(ret, "lcd_bias_enp_gpio") < 0)
               printk("gpio %d request failed\n", ret);
    }

    if(of_property_read_u32(node1, "bias_enn_gpio", &ret) == 0) {
           if(gpio_request(ret, "lcd_bias_enn_gpio") < 0)
               printk("gpio %d request failed\n", ret);
    }

    if(of_property_read_u32(node1, "id0_gpio", &ret) == 0) {
           if(gpio_request(ret, "lcd_id0_gpio") < 0)
               printk("gpio %d request failed\n", ret);
    }

    if(of_property_read_u32(node1, "id1_gpio", &ret) == 0) {
           if(gpio_request(ret, "lcd_id1_gpio") < 0)
               printk("gpio %d request failed\n", ret);
    }

    if(of_property_read_u32(node1, "rst_gpio", &ret) == 0) {
           if(gpio_request(ret, "lcm_rst_gpio") < 0)
               printk("gpio %d request failed\n", ret);
    }

}

static void lcm_power_on(void) {

        printk("lcm_power_on begin\n");
        //reset pin set high
        SET_RESET_PIN(1);

        /* LCM IO 1.8V: GPIO89 */
	  SET_LCD_IO_18_EN_PIN(1);
	  MDELAY(10);

        SET_RESET_PIN(0);
        MDELAY(4);
        SET_RESET_PIN(1);
        MDELAY(3);

	/* LCM +5.7V: GPIO85 */
	SET_LCD_BIAS_ENP_PIN(1);
	MDELAY(1);
	tps65132_write_bytes(TPS65132_VPOS_REG, 0x11);
	MDELAY(10);//10

	/* LCM -5.7V: GPIO86 */
	SET_LCD_BIAS_ENN_PIN(1);
	MDELAY(1);
	tps65132_write_bytes(TPS65132_VNEG_REG, 0x11);
	MDELAY(1);

        //CONFIG lp8557 backlight I2C
  #if 0
         lp8557_write_bytes(0x13,0x03); //boost frequency 1M
         MDELAY(1);
	lp8557_write_bytes(0x10,0x06);
         MDELAY(1);
	lp8557_write_bytes(0x04,0x44);
         MDELAY(1);
	lp8557_write_bytes(0x00,0x01);  //backlihgt on
	MDELAY(1);
#endif
	/* LCM reset: GPIO158 */
	SET_RESET_PIN(0);
	MDELAY(2);
	SET_RESET_PIN(1);
	MDELAY(15);

}

static void lcm_power_off(void) {

	/* LCM reset: GPIO158 */
	SET_RESET_PIN(0);
	MDELAY(2);

	/* LCM -5.5V: GPIO90 */
	SET_LCD_BIAS_ENN_PIN(0);
	MDELAY(1);

	/* LCM +5.5V: GPIO85 */
	SET_LCD_BIAS_ENP_PIN(0);
	MDELAY(4);

	/* LCM IO 1.8V: GPIO89 */
	SET_LCD_IO_18_EN_PIN(0);
}

static void lcm_init_power(void) {
	lcm_power_on();
}

static void lcm_resume_power(void) {
	lcm_power_on();
}

static void lcm_suspend_power(void) {
	lcm_power_off();
}

static void lcm_init(void) {
	pr_info("[DISP] %s: Tianma sgm3747 lcm init start\n", __FUNCTION__);
	push_table(lcm_initialization_setting, sizeof(lcm_initialization_setting) / sizeof(struct LCM_setting_table), 1);
}

static void lcm_suspend(void) {
	push_table(lcm_suspend_setting, sizeof(lcm_suspend_setting) / sizeof(struct LCM_setting_table), 1);
	pr_info("[DISP] %s: lcm_suspend is over\n", __FUNCTION__);
}

static void lcm_resume(void) {
	lcm_init();
	printk("lcm_resume is over");
}

#if (LCM_DSI_CMD_MODE)
static void lcm_update(unsigned int x, unsigned int y,
			unsigned int width, unsigned int height) {
	unsigned int x0 = x;
	unsigned int y0 = y;
	unsigned int x1 = x0 + width - 1;
	unsigned int y1 = y0 + height - 1;

	unsigned char x0_MSB = ((x0 >> 8) & 0xFF);
	unsigned char x0_LSB = (x0 & 0xFF);
	unsigned char x1_MSB = ((x1 >> 8) & 0xFF);
	unsigned char x1_LSB = (x1 & 0xFF);
	unsigned char y0_MSB = ((y0 >> 8) & 0xFF);
	unsigned char y0_LSB = (y0 & 0xFF);
	unsigned char y1_MSB = ((y1 >> 8) & 0xFF);
	unsigned char y1_LSB = (y1 & 0xFF);

	unsigned int data_array[16];

	data_array[0] = 0x00053902;
	data_array[1] = (x1_MSB << 24) | (x0_LSB << 16) | (x0_MSB << 8) | 0x2a;
	data_array[2] = (x1_LSB);
	dsi_set_cmdq(data_array, 3, 1);

	data_array[0] = 0x00053902;
	data_array[1] = (y1_MSB << 24) | (y0_LSB << 16) | (y0_MSB << 8) | 0x2b;
	data_array[2] = (y1_LSB);
	dsi_set_cmdq(data_array, 3, 1);

	data_array[0] = 0x002c3909;
	dsi_set_cmdq(data_array, 1, 0);
}
#endif

static unsigned int lcm_compare_id(void) {
	return 1;
}

static unsigned int lcm_check_id(void) {
	/* main source: Tianma*/
	unsigned int retval = (which_lcd_module_triple() == 0) ? 1 : 0;

	/* return 1 when panel is found */
	return retval;
}

static void lcm_setbacklight_cmdq(void* handle, unsigned int level) {
	lcm_bl_setting[0].para_list[0] = level;
	push_table(lcm_bl_setting, sizeof(lcm_bl_setting) / sizeof(struct LCM_setting_table), 1);

	pr_info("[DISP] %s: backlight level = %d\n", __func__, level);
}

static void lcm_set_lcm_cmd(void* handle, unsigned int *lcm_cmd,
				unsigned int *lcm_count, unsigned int *lcm_value) {
	unsigned int i;

	lcm_cmd_setting[0].cmd = lcm_cmd[0];
	lcm_cmd_setting[0].count = lcm_count[0];
	for (i = 0 ;i < lcm_count[0]; i++)
		lcm_cmd_setting[0].para_list[i] = lcm_value[i];

	push_table(lcm_cmd_setting, sizeof(lcm_cmd_setting) / sizeof(struct LCM_setting_table), 1);
}

LCM_DRIVER sgm3747_fhd_dsi_vdo_tianma_lcm_drv = {
	.name = "sgm3747_fhd_dsi_vdo_tianma",
	.set_util_funcs = lcm_set_util_funcs,
	.get_params = lcm_get_params,
	.init = lcm_init,
	.suspend = lcm_suspend,
	.resume  = lcm_resume,
	.compare_id = lcm_compare_id,
	.check_id = lcm_check_id,
	.init_power	= lcm_init_power,
	.resume_power = lcm_resume_power,
	.suspend_power = lcm_suspend_power,
	.set_backlight_cmdq  = lcm_setbacklight_cmdq,
	.set_lcm_cmd = lcm_set_lcm_cmd,
#if (LCM_DSI_CMD_MODE)
	.update = lcm_update,
#endif
};
