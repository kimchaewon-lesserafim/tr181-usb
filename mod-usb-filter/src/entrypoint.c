#include "mod_usb_filter.h"

#include <amxc/amxc_macros.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#define ME "usb-filter"

int _filter_main(int reason,
                 UNUSED amxd_dm_t* dm,
                 UNUSED amxo_parser_t* parser) {
    int retval = 0;
    SAH_TRACEZ_ERROR(ME, "SMAES: filter_main reason=%d", reason);
    switch(reason) {
    case 0:
        // retval = mod_ip_ap_init(dm, parser);
        // mod_ip_ap.mod_ip_ap_dm = dm;
        break;
    case 1:
        // mod_ip_ap.mod_ip_ap_dm = NULL;
        break;
    }

    return retval;
}