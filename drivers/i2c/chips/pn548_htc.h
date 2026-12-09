/******************************************************************************
 *
 *  This is the interface file for the PN548 NFC HTC customization Functions
 *
 ******************************************************************************/

/*for htc platform specified functions*/






/*default turn off for htc platform specified functions*/
#ifndef NFC_READ_RFSKUID
#define NFC_READ_RFSKUID 0
#endif

#ifndef NFC_GET_BOOTMODE
#define NFC_GET_BOOTMODE 0
#endif

#ifndef NFC_OFF_MODE_CHARGING_ENABLE
#define NFC_OFF_MODE_CHARGING_ENABLE 0
#endif

#ifndef NFC_POWER_OFF_SEQUENCE
#define NFC_POWER_OFF_SEQUENCE 0
#endif

#ifndef NFC_PVDD_GPIO_DT
#define NFC_PVDD_GPIO_DT 0
#endif

#ifndef NFC_PVDD_LOAD_SWITCH
#define NFC_PVDD_LOAD_SWITCH 0
#endif

#ifndef NFC_READ_RFSKUID_MTK6795
#define NFC_READ_RFSKUID_MTK6795 0
#endif //NFC_READ_RFSKUID_MTK6795

#ifndef NFC_READ_RFSKUID_A53ML
#define NFC_READ_RFSKUID_A53ML 0
#endif //NFC_READ_RFSKUID_A53ML

#ifdef NFC_PLL_CLOCK_ENABLE
enum clk_buf_id {
	CLK_BUF_BB_MD		= 0,
	CLK_BUF_CONN		= 1,
	CLK_BUF_NFC		= 2,
	CLK_BUF_AUDIO		= 3,
	CLK_BUF_INVALID		= 4,
};
#endif

/* Define boot mode for NFC*/
#define NFC_BOOT_MODE_NORMAL 0
#define NFC_BOOT_MODE_FTM 1
#define NFC_BOOT_MODE_DOWNLOAD 2
#define NFC_BOOT_MODE_OFF_MODE_CHARGING 5



/******************************************************************************
 *
 *	Function pn548_htc_check_rfskuid:
 *	Return With(1)/Without(0) NFC chip if this SKU can get RFSKUID in kernal
 *	Return is_alive(original value) by default.
 *
 ******************************************************************************/
int pn548_htc_check_rfskuid(int in_is_alive);

/******************************************************************************
 *
 *  Function pn548_htc_get_bootmode:
 *  Return  NFC_BOOT_MODE_NORMAL            0
 *          NFC_BOOT_MODE_FTM               1
 *          NFC_BOOT_MODE_DOWNLOAD          2
 *          NFC_BOOT_MODE_OFF_MODE_CHARGING 5
 *  Return  NFC_BOOT_MODE_NORMAL by default
 *          if there's no bootmode infomation available
 ******************************************************************************/
int pn548_htc_get_bootmode(void);


/******************************************************************************
 *
 *  Function pn548_htc_get_bootmode:
 *  Get platform required GPIO number from device tree
 *  For Power off sequence and OFF_MODE_CHARGING
 *
 ******************************************************************************/
bool pn548_htc_parse_dt(struct device *dev);

/*******************************************************************************
*
* Function pn548_htc_turn_off_pvdd
* Factory can cat 99 to turn off NFC pvdd
*
********************************************************************************/

void pn548_htc_turn_off_pvdd(void);

/*********************************************************************************
*
* Function pn548_htc_power_off_sequence
* Correct power off sequence between scl and sda
*
*********************************************************************************/

void pn548_power_off_seq(int is_alive);

/******************************************************************************
 *
 *  Function pn548_htc_pvdd_on
 *  Turn on NFC_PVDD
 *
 ******************************************************************************/

bool pn548_htc_turn_on_pvdd(struct i2c_client *client);

#ifdef NFC_PLL_CLOCK_ENABLE
/******************************************************************************
 *
 *  Function pn544_pll_clk_ctrl
 *  Enable or Disable PLL clock
 *
 ******************************************************************************/
int pn548_pll_clk_ctrl(int onoff);
#endif

#ifdef NFC_GPIO_PINCTRL_ENABLE
bool pn548_htc_check_pvdd_gpio(void);
unsigned int pn548_htc_get_pvdd_gpio(void);
#endif

