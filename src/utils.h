/** Dump Hardware Info
 *    Show the unique processor id and the reason for reset.
 *
 *    This requires:
 *    #include <zephyr/drivers/hwinfo.h>
 *    prj.conf:
 *    CONFIG_HWINFO=y
 *    Names of reset cause bits defined in same header; e.g.
 *    RESET_POR
 **/
void dump_hwinfo(void);
